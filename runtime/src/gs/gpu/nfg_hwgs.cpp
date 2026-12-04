#include "nfg_hwgs.hpp"

#include "ps2/os.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <vector>

#if defined(PS2_GPU) && !defined(__EMSCRIPTEN__)
extern const char kNfgHwgsShader[];
#endif

namespace ps2::gs::gpu::nfg_hwgs {

namespace {

constexpr std::uint32_t kPrimWords = 28u;
constexpr std::uint32_t kKindMask = 0xFFu;

std::atomic<bool> g_active{false};
std::mutex g_stats_mutex;
Stats g_stats{};

inline float u2f(std::uint32_t u) noexcept {
    float f = 0.0f;
    std::memcpy(&f, &u, sizeof(f));
    return f;
}

inline void unpack_rgba(std::uint32_t word, float &r, float &g, float &b, float &a) noexcept {
    r = static_cast<float>(word & 0xFFu) / 255.0f;
    g = static_cast<float>((word >> 8) & 0xFFu) / 255.0f;
    b = static_cast<float>((word >> 16) & 0xFFu) / 255.0f;
    a = static_cast<float>((word >> 24) & 0xFFu) / 128.0f;
}

const char *reason_name(FallbackReason r) noexcept {
    switch (r) {
    case FallbackReason::None: return "none";
    case FallbackReason::Date: return "date";
    case FallbackReason::FbMask: return "fbmsk";
    case FallbackReason::Blend: return "blend";
    case FallbackReason::Format: return "format";
    case FallbackReason::PrimType: return "prim_type";
    case FallbackReason::SelfReadColor: return "self_read_color";
    case FallbackReason::ScanMask: return "scanmsk";
    case FallbackReason::AlphaFailZbOnly: return "afail_zb_only";
    }
    return "unknown";
}

bool blend_supported(std::uint32_t alpha_word) noexcept {
    const std::uint32_t a = alpha_word & 3u;
    const std::uint32_t b = (alpha_word >> 2) & 3u;
    const std::uint32_t c = (alpha_word >> 4) & 3u;
    const std::uint32_t d = (alpha_word >> 6) & 3u;
    if (c == 1u) return false;
    if (a == 0u && b == 1u && d == 1u) return true;
    if (a == 0u && b == 2u && d == 1u) return true;
    if (a == 2u && b == 0u && d == 1u) return true;
    if (a == 1u && b == 0u && d == 2u) return true;
    if (a == 2u && b == 1u && d == 1u) return true;
    if (a == 0u && b == 2u && d == 2u) return true;
    return false;
}

#if defined(PS2_GPU) && !defined(__EMSCRIPTEN__)

constexpr std::size_t kUboStride = 256u;

struct HwgsParams {
    float vp_scale[4];      // x = 2*scale/target_w_px, y = 2*scale/target_h_px, z = f32(scale_sq), w = fix_alpha
    std::uint32_t cfg0[4];  // x = pass_mode, y = atst, z = aref, w = flags0 (bit0=tme,1=fst,2=tcc,3=linear)
    std::uint32_t cfg1[4];  // x = tfx, y = fge, z = fog_rgb, w = clut_slot
    std::uint32_t tex0[4];  // x = tbp, y = tbw, z = tpsm, w = (tw & 0xFFFF) | (th << 16)
    std::uint32_t clamp0[4];// x = wms, y = wmt, z = minu|(maxu<<16), w = minv|(maxv<<16)
};
static_assert(sizeof(HwgsParams) == 80, "HwgsParams must be 80 bytes (5 vec4s)");

struct TargetEntry {
    std::uint32_t fbp = 0;
    std::uint32_t w_px = 0;
    std::uint32_t h_px = 0;
    WGPUTexture color_tex = nullptr;
    WGPUTextureView color_view = nullptr;
    WGPUTexture msaa_tex = nullptr;
    WGPUTextureView msaa_view = nullptr;
    WGPUTexture depth_tex = nullptr;
    WGPUTextureView depth_view = nullptr;
    bool initialized = false;
    std::uint64_t last_used = 0;
};

struct PendingDraw {
    std::uint32_t fbp = 0;
    std::uint32_t target_w_px = 640;
    std::uint32_t target_h_px = 448;
    std::uint32_t scissor[4] = {0, 0, 640, 448};
    std::uint32_t first_vertex = 0;
    std::uint32_t vertex_count = 0;
    std::uint32_t pipe_idx = 0;
    HwgsParams params{};
};

struct GpuState {
    WGPUDevice device = nullptr;
    WGPUQueue queue = nullptr;
    WGPUBuffer vram = nullptr;
    WGPUBuffer tables = nullptr;
    WGPUBuffer clut = nullptr;
    WGPUShaderModule shader = nullptr;
    WGPUBindGroupLayout bgl = nullptr;
    WGPUPipelineLayout pl = nullptr;
    std::vector<WGPURenderPipeline> pipelines;

    WGPUBuffer vbo = nullptr;
    std::uint64_t vbo_cap = 0;
    WGPUBuffer ubo = nullptr;
    std::uint64_t ubo_cap = 0;
    WGPUBindGroup bg = nullptr;
    WGPUBuffer bg_ubo = nullptr;

    std::vector<TargetEntry> targets;
    std::uint64_t use_seq = 0;
    std::uint32_t scale = 1;
    std::uint32_t msaa = 1;

    std::mutex queue_mutex;
    std::vector<HwgsVertex> staged_verts;
    std::vector<PendingDraw> staged_draws;
} g_gpu;

WGPUStringView sv(const char *s) noexcept {
    return WGPUStringView{s, std::strlen(s)};
}

void release_target(TargetEntry &t) {
    if (t.color_view) wgpuTextureViewRelease(t.color_view);
    if (t.color_tex) wgpuTextureRelease(t.color_tex);
    if (t.msaa_view) wgpuTextureViewRelease(t.msaa_view);
    if (t.msaa_tex) wgpuTextureRelease(t.msaa_tex);
    if (t.depth_view) wgpuTextureViewRelease(t.depth_view);
    if (t.depth_tex) wgpuTextureRelease(t.depth_tex);
    t = {};
}

TargetEntry *get_or_create_target(std::uint32_t fbp, std::uint32_t w_px, std::uint32_t h_px) {
    w_px = std::clamp(w_px, 64u, 4096u);
    h_px = std::clamp(h_px, 64u, 4096u);
    for (auto &t : g_gpu.targets) {
        if (t.fbp == fbp && t.w_px == w_px && t.h_px == h_px) {
            t.last_used = ++g_gpu.use_seq;
            return &t;
        }
    }
    if (g_gpu.targets.size() >= 8u) {
        auto oldest = std::min_element(g_gpu.targets.begin(), g_gpu.targets.end(),
                                       [](const TargetEntry &a, const TargetEntry &b) { return a.last_used < b.last_used; });
        release_target(*oldest);
        g_gpu.targets.erase(oldest);
    }

    auto make_tex = [&](WGPUTextureFormat fmt, WGPUTextureUsage usage, std::uint32_t samples) -> WGPUTexture {
        WGPUTextureDescriptor td = WGPU_TEXTURE_DESCRIPTOR_INIT;
        td.size = {w_px, h_px, 1u};
        td.mipLevelCount = 1;
        td.sampleCount = samples;
        td.dimension = WGPUTextureDimension_2D;
        td.format = fmt;
        td.usage = usage;
        return wgpuDeviceCreateTexture(g_gpu.device, &td);
    };

    TargetEntry nt{};
    nt.fbp = fbp;
    nt.w_px = w_px;
    nt.h_px = h_px;
    nt.color_tex = make_tex(WGPUTextureFormat_RGBA8Unorm, WGPUTextureUsage_RenderAttachment | WGPUTextureUsage_TextureBinding | WGPUTextureUsage_CopySrc, 1u);
    nt.depth_tex = make_tex(WGPUTextureFormat_Depth32Float, WGPUTextureUsage_RenderAttachment, g_gpu.msaa);
    if (!nt.color_tex || !nt.depth_tex) {
        release_target(nt);
        return nullptr;
    }
    nt.color_view = wgpuTextureCreateView(nt.color_tex, nullptr);
    nt.depth_view = wgpuTextureCreateView(nt.depth_tex, nullptr);
    if (g_gpu.msaa > 1u) {
        nt.msaa_tex = make_tex(WGPUTextureFormat_RGBA8Unorm, WGPUTextureUsage_RenderAttachment, g_gpu.msaa);
        if (!nt.msaa_tex) {
            release_target(nt);
            return nullptr;
        }
        nt.msaa_view = wgpuTextureCreateView(nt.msaa_tex, nullptr);
    }
    if (!nt.color_view || !nt.depth_view || (g_gpu.msaa > 1u && !nt.msaa_view)) {
        release_target(nt);
        return nullptr;
    }
    nt.last_used = ++g_gpu.use_seq;
    g_gpu.targets.push_back(nt);
    return &g_gpu.targets.back();
}

bool ensure_buffer(WGPUBuffer &buf, std::uint64_t &cap, std::uint64_t needed, WGPUBufferUsage usage, const char *label) {
    if (buf && cap >= needed) return true;
    std::uint64_t next = std::max<std::uint64_t>(cap ? cap : 65536u, needed);
    next = (next + 4095u) & ~4095ull;
    if (buf) {
        wgpuBufferRelease(buf);
        buf = nullptr;
    }
    WGPUBufferDescriptor bd = WGPU_BUFFER_DESCRIPTOR_INIT;
    bd.label = sv(label);
    bd.size = next;
    bd.usage = usage | WGPUBufferUsage_CopyDst;
    buf = wgpuDeviceCreateBuffer(g_gpu.device, &bd);
    cap = buf ? next : 0u;
    return buf != nullptr;
}

bool ensure_bind_group() {
    if (g_gpu.bg && g_gpu.bg_ubo == g_gpu.ubo) return true;
    if (g_gpu.bg) {
        wgpuBindGroupRelease(g_gpu.bg);
        g_gpu.bg = nullptr;
    }
    if (!g_gpu.vram || !g_gpu.clut || !g_gpu.ubo || !g_gpu.tables || !g_gpu.bgl) return false;
    WGPUBindGroupEntry be[4]{};
    for (int i = 0; i < 4; ++i) {
        be[i] = WGPU_BIND_GROUP_ENTRY_INIT;
        be[i].binding = static_cast<std::uint32_t>(i);
    }
    be[0].buffer = g_gpu.vram;   be[0].size = WGPU_WHOLE_SIZE;
    be[1].buffer = g_gpu.clut;   be[1].size = WGPU_WHOLE_SIZE;
    be[2].buffer = g_gpu.ubo;    be[2].offset = 0; be[2].size = sizeof(HwgsParams);
    be[3].buffer = g_gpu.tables; be[3].size = WGPU_WHOLE_SIZE;

    WGPUBindGroupDescriptor bgd = WGPU_BIND_GROUP_DESCRIPTOR_INIT;
    bgd.layout = g_gpu.bgl;
    bgd.entryCount = 4;
    bgd.entries = be;
    g_gpu.bg = wgpuDeviceCreateBindGroup(g_gpu.device, &bgd);
    g_gpu.bg_ubo = g_gpu.bg ? g_gpu.ubo : nullptr;
    return g_gpu.bg != nullptr;
}

std::uint32_t select_pipeline_idx(const std::uint32_t *setup, bool depth_write) noexcept {
    const std::uint32_t flags = setup[0];
    if ((flags & 8u) == 0u) return depth_write ? 0u : 2u;  // opaque vs color-only fallback
    const std::uint32_t alpha_word = (setup[7] >> 12) & 0xFFu;
    const std::uint32_t a = alpha_word & 3u;
    const std::uint32_t b = (alpha_word >> 2) & 3u;
    const std::uint32_t d = (alpha_word >> 6) & 3u;
    if (a == 0u && b == 2u && d == 1u) return 3u;  // additive (Cs - 0)*C + Cd
    return depth_write ? 1u : 2u;                  // standard alpha (Z-write or color-only)
}

WGPURenderPipeline create_pipeline(WGPUDevice device,
                                   WGPUPipelineLayout pl,
                                   WGPUShaderModule mod,
                                   bool blend_enable,
                                   WGPUBlendFactor src_factor,
                                   WGPUBlendFactor dst_factor,
                                   WGPUBlendOperation op,
                                   bool depth_write,
                                   std::uint32_t msaa) {
    WGPUVertexAttribute attrs[4]{};
    attrs[0].format = WGPUVertexFormat_Float32x3; attrs[0].offset = 0;  attrs[0].shaderLocation = 0;
    attrs[1].format = WGPUVertexFormat_Float32x3; attrs[1].offset = 12; attrs[1].shaderLocation = 1;
    attrs[2].format = WGPUVertexFormat_Float32x4; attrs[2].offset = 24; attrs[2].shaderLocation = 2;
    attrs[3].format = WGPUVertexFormat_Float32;   attrs[3].offset = 40; attrs[3].shaderLocation = 3;

    WGPUVertexBufferLayout vbl = WGPU_VERTEX_BUFFER_LAYOUT_INIT;
    vbl.stepMode = WGPUVertexStepMode_Vertex;
    vbl.arrayStride = sizeof(HwgsVertex);
    vbl.attributeCount = 4;
    vbl.attributes = attrs;

    WGPUBlendState bs = WGPU_BLEND_STATE_INIT;
    bs.color.operation = op;
    bs.color.srcFactor = src_factor;
    bs.color.dstFactor = dst_factor;
    bs.alpha.operation = WGPUBlendOperation_Add;
    bs.alpha.srcFactor = WGPUBlendFactor_One;
    bs.alpha.dstFactor = WGPUBlendFactor_Zero;

    WGPUColorTargetState ct = WGPU_COLOR_TARGET_STATE_INIT;
    ct.format = WGPUTextureFormat_RGBA8Unorm;
    ct.blend = blend_enable ? &bs : nullptr;
    ct.writeMask = WGPUColorWriteMask_All;

    WGPUDepthStencilState ds = WGPU_DEPTH_STENCIL_STATE_INIT;
    ds.format = WGPUTextureFormat_Depth32Float;
    ds.depthWriteEnabled = depth_write ? WGPUOptionalBool_True : WGPUOptionalBool_False;
    ds.depthCompare = WGPUCompareFunction_GreaterEqual;

    WGPUFragmentState fs = WGPU_FRAGMENT_STATE_INIT;
    fs.module = mod;
    fs.entryPoint = sv("fs_main");
    fs.targetCount = 1;
    fs.targets = &ct;

    WGPURenderPipelineDescriptor pd = WGPU_RENDER_PIPELINE_DESCRIPTOR_INIT;
    pd.label = sv("nfg_hwgs_pipe");
    pd.layout = pl;
    pd.vertex.module = mod;
    pd.vertex.entryPoint = sv("vs_main");
    pd.vertex.bufferCount = 1;
    pd.vertex.buffers = &vbl;
    pd.primitive.topology = WGPUPrimitiveTopology_TriangleList;
    pd.primitive.cullMode = WGPUCullMode_None;
    pd.primitive.frontFace = WGPUFrontFace_CCW;
    pd.depthStencil = &ds;
    pd.multisample.count = msaa;
    pd.multisample.mask = 0xFFFFFFFFu;
    pd.fragment = &fs;

    return wgpuDeviceCreateRenderPipeline(device, &pd);
}
#endif

}  // namespace

bool enabled() {
    static const bool on = []() {
        const std::string val = os::env("NFG_HWGS");
        return !val.empty() && val != "0" && val != "off" && val != "false";
    }();
    return on;
}

bool active() noexcept {
    return g_active.load(std::memory_order_acquire);
}

std::uint32_t requested_msaa() {
    const std::string val = os::env("NFG_HWGS_MSAA");
    const int n = std::atoi(val.c_str());
    return (n == 4) ? 4u : 1u;
}

bool is_high_bit_tex_psm(std::uint32_t tpsm) noexcept {
    return tpsm == 0x1Bu || tpsm == 0x24u || tpsm == 0x2Cu;
}

Classification classify_setup(const std::uint32_t *setup, std::uint32_t prim_kind, bool overlaps_color_fb) noexcept {
    if (!setup) return {Route::PainterFallback, FallbackReason::Format};
    if (prim_kind > 1u) return {Route::PainterFallback, FallbackReason::PrimType};

    const std::uint32_t flags = setup[0];
    const std::uint32_t fpsm = setup[3];
    const std::uint32_t fbmsk = setup[4];
    const std::uint32_t w7 = setup[7];

    if (fpsm != 0x00u && fpsm != 0x01u) return {Route::PainterFallback, FallbackReason::Format};
    if (fbmsk != 0u) return {Route::PainterFallback, FallbackReason::FbMask};
    if ((flags & 128u) != 0u) return {Route::PainterFallback, FallbackReason::Date};
    if (((w7 >> 28) & 3u) != 0u) return {Route::PainterFallback, FallbackReason::ScanMask};

    const bool textured = (flags & 2u) != 0u;
    if (textured && overlaps_color_fb) {
        const std::uint32_t tpsm = setup[14];
        if (!(fpsm == 0x01u && is_high_bit_tex_psm(tpsm))) {
            return {Route::PainterFallback, FallbackReason::SelfReadColor};
        }
    }

    const bool abe = (flags & 8u) != 0u;
    if (abe) {
        const bool colclamp = (flags & 2048u) != 0u;
        if (!colclamp) return {Route::PainterFallback, FallbackReason::Blend};
        const std::uint32_t alpha_word = (w7 >> 12) & 0xFFu;
        if (!blend_supported(alpha_word)) return {Route::PainterFallback, FallbackReason::Blend};
    }

    const bool ate = (flags & 64u) != 0u;
    if (!ate) return {Route::HwSinglePass, FallbackReason::None};

    const std::uint32_t atst = w7 & 7u;
    const std::uint32_t afail = (w7 >> 4) & 3u;
    if (afail == 2u) return {Route::PainterFallback, FallbackReason::AlphaFailZbOnly};
    if (atst == 0u) return {Route::HwColorOnly, FallbackReason::None};
    if (atst == 1u) return {Route::HwSinglePass, FallbackReason::None};
    if (afail == 3u || afail == 1u) return {Route::HwTwoPassRgbOnly, FallbackReason::None};
    return {Route::HwSinglePass, FallbackReason::None};
}

std::size_t unpack_batch_vertices(const std::uint32_t *prims,
                                  std::uint32_t prim_count,
                                  const std::uint32_t *setups,
                                  std::uint32_t setup_words,
                                  std::vector<HwgsVertex> &out) {
    if (!prims || !setups || prim_count == 0u || setup_words < 24u) return 0u;
    const std::size_t start_size = out.size();
    out.reserve(start_size + static_cast<std::size_t>(prim_count) * 3u);

    for (std::uint32_t pi = 0; pi < prim_count; ++pi) {
        const std::uint32_t *rec = prims + static_cast<std::size_t>(pi) * kPrimWords;
        const std::uint32_t kind = rec[1] & kKindMask;
        const std::uint32_t *st = setups + static_cast<std::size_t>(rec[0]) * setup_words;
        const std::uint32_t zmax = st[23];
        const double inv_zmax = zmax ? (1.0 / static_cast<double>(zmax)) : (1.0 / 4294967295.0);

        if (kind == 0u) {
            const float dz1 = u2f(rec[25]);
            const float dz2 = u2f(rec[26]);
            const double z0_d = static_cast<double>(rec[24]);
            const float zs[3] = {
                static_cast<float>(z0_d * inv_zmax),
                static_cast<float>((z0_d + static_cast<double>(dz1)) * inv_zmax),
                static_cast<float>((z0_d + static_cast<double>(dz2)) * inv_zmax),
            };
            for (int c = 0; c < 3; ++c) {
                HwgsVertex v{};
                v.x = u2f(rec[4 + c * 2]);
                v.y = u2f(rec[5 + c * 2]);
                v.z = zs[c];
                v.s = u2f(rec[15 + c * 3]);
                v.t = u2f(rec[16 + c * 3]);
                v.q = u2f(rec[17 + c * 3]);
                unpack_rgba(rec[12 + c], v.r, v.g, v.b, v.a);
                v.fog = static_cast<float>((rec[11] >> (8 * c)) & 0xFFu) / 255.0f;
                out.push_back(v);
            }
        } else if (kind == 1u) {
            const float x0 = u2f(rec[4]);
            const float y0 = u2f(rec[5]);
            const float x1 = x0 + u2f(rec[6]);
            const float y1 = y0 + u2f(rec[7]);
            const float u0 = u2f(rec[15]), v0 = u2f(rec[16]), q0 = u2f(rec[17]);
            const float u1 = u2f(rec[18]), v1 = u2f(rec[19]), q1 = u2f(rec[20]);
            const float z = static_cast<float>(static_cast<double>(rec[24]) * inv_zmax);
            const float fog = static_cast<float>((rec[11] >> 8) & 0xFFu) / 255.0f;
            float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;
            unpack_rgba(rec[13], r, g, b, a);
            const auto push = [&](float px, float py, float pu, float pv, float pq) {
                HwgsVertex v{};
                v.x = px; v.y = py; v.z = z;
                v.s = pu; v.t = pv; v.q = pq;
                v.r = r; v.g = g; v.b = b; v.a = a;
                v.fog = fog;
                out.push_back(v);
            };
            push(x0, y0, u0, v0, q0);
            push(x1, y0, u1, v0, q1);
            push(x0, y1, u0, v1, q0);
            push(x1, y0, u1, v0, q1);
            push(x1, y1, u1, v1, q1);
            push(x0, y1, u0, v1, q0);
        }
    }
    return out.size() - start_size;
}

void record_batch(const Classification &cls, std::uint32_t prim_count) noexcept {
    std::lock_guard<std::mutex> lk(g_stats_mutex);
    ++g_stats.batches_total;
    g_stats.shapes_total += prim_count;
    switch (cls.route) {
    case Route::HwSinglePass:
        ++g_stats.batches_hw;
        g_stats.shapes_hw_single += prim_count;
        break;
    case Route::HwTwoPassRgbOnly:
        ++g_stats.batches_hw;
        g_stats.shapes_hw_twopass += prim_count;
        break;
    case Route::HwColorOnly:
        ++g_stats.batches_hw;
        g_stats.shapes_hw_color_only += prim_count;
        break;
    case Route::PainterFallback:
        ++g_stats.batches_fallback;
        g_stats.shapes_fallback += prim_count;
        const std::size_t idx = static_cast<std::size_t>(cls.reason);
        if (idx < std::size(g_stats.fallback_by_reason)) {
            g_stats.fallback_by_reason[idx] += prim_count;
        }
        break;
    }
}

Stats stats() noexcept {
    std::lock_guard<std::mutex> lk(g_stats_mutex);
    return g_stats;
}

void reset_stats() noexcept {
    std::lock_guard<std::mutex> lk(g_stats_mutex);
    g_stats = {};
}

void report() {
    const Stats s = stats();
    const std::uint64_t hw_shapes = s.shapes_hw_single + s.shapes_hw_twopass + s.shapes_hw_color_only;
    const double pct = s.shapes_total ? (100.0 * static_cast<double>(hw_shapes) / static_cast<double>(s.shapes_total)) : 0.0;
    std::fprintf(stderr,
                 "[nfg-hwgs] batches=%llu (hw=%llu, fallback=%llu) | shapes=%llu | hw_eligible=%llu (%.2f%%: single=%llu, twopass_rgbonly=%llu, color_only=%llu) | fallback=%llu | passes=%llu draws=%llu verts=%llu\n",
                 static_cast<unsigned long long>(s.batches_total),
                 static_cast<unsigned long long>(s.batches_hw),
                 static_cast<unsigned long long>(s.batches_fallback),
                 static_cast<unsigned long long>(s.shapes_total),
                 static_cast<unsigned long long>(hw_shapes),
                 pct,
                 static_cast<unsigned long long>(s.shapes_hw_single),
                 static_cast<unsigned long long>(s.shapes_hw_twopass),
                 static_cast<unsigned long long>(s.shapes_hw_color_only),
                 static_cast<unsigned long long>(s.shapes_fallback),
                 static_cast<unsigned long long>(s.hw_render_passes),
                 static_cast<unsigned long long>(s.hw_draw_calls),
                 static_cast<unsigned long long>(s.vertices_packed));
    if (s.shapes_fallback > 0) {
        std::fprintf(stderr, "[nfg-hwgs] fallback breakdown:");
        for (std::size_t i = 1; i < std::size(s.fallback_by_reason); ++i) {
            if (s.fallback_by_reason[i] > 0) {
                std::fprintf(stderr, " %s=%llu", reason_name(static_cast<FallbackReason>(i)),
                             static_cast<unsigned long long>(s.fallback_by_reason[i]));
            }
        }
        std::fprintf(stderr, "\n");
    }
}

#if defined(PS2_GPU) && !defined(__EMSCRIPTEN__)
bool init(const Context &ctx) {
    shutdown();
    reset_stats();
    if (!ctx.device) return false;

    const std::uint32_t msaa = (ctx.msaa == 4u) ? 4u : 1u;
    WGPUShaderSourceWGSL wgsl = WGPU_SHADER_SOURCE_WGSL_INIT;
    wgsl.code = sv(kNfgHwgsShader);
    WGPUShaderModuleDescriptor smd = WGPU_SHADER_MODULE_DESCRIPTOR_INIT;
    smd.label = sv("nfg_hwgs_wgsl");
    smd.nextInChain = &wgsl.chain;
    WGPUShaderModule sm = wgpuDeviceCreateShaderModule(ctx.device, &smd);
    if (!sm) {
        std::fprintf(stderr, "[nfg-hwgs] failed to compile WGSL shader module\n");
        return false;
    }

    WGPUBindGroupLayoutEntry entries[4]{};
    for (int i = 0; i < 4; ++i) {
        entries[i] = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
        entries[i].binding = static_cast<std::uint32_t>(i);
    }
    entries[0].visibility = WGPUShaderStage_Fragment;
    entries[0].buffer.type = WGPUBufferBindingType_ReadOnlyStorage;
    entries[1].visibility = WGPUShaderStage_Fragment;
    entries[1].buffer.type = WGPUBufferBindingType_ReadOnlyStorage;
    entries[2].visibility = static_cast<WGPUShaderStage>(WGPUShaderStage_Vertex | WGPUShaderStage_Fragment);
    entries[2].buffer.type = WGPUBufferBindingType_Uniform;
    entries[2].buffer.hasDynamicOffset = true;
    entries[2].buffer.minBindingSize = sizeof(HwgsParams);
    entries[3].visibility = WGPUShaderStage_Fragment;
    entries[3].buffer.type = WGPUBufferBindingType_ReadOnlyStorage;

    WGPUBindGroupLayoutDescriptor bgld = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
    bgld.entryCount = 4;
    bgld.entries = entries;
    WGPUBindGroupLayout bgl = wgpuDeviceCreateBindGroupLayout(ctx.device, &bgld);
    if (!bgl) {
        wgpuShaderModuleRelease(sm);
        return false;
    }

    WGPUPipelineLayoutDescriptor pld = WGPU_PIPELINE_LAYOUT_DESCRIPTOR_INIT;
    pld.bindGroupLayoutCount = 1;
    pld.bindGroupLayouts = &bgl;
    WGPUPipelineLayout pl = wgpuDeviceCreatePipelineLayout(ctx.device, &pld);
    if (!pl) {
        wgpuBindGroupLayoutRelease(bgl);
        wgpuShaderModuleRelease(sm);
        return false;
    }

    std::vector<WGPURenderPipeline> pipes;
    const struct {
        bool blend;
        WGPUBlendFactor src;
        WGPUBlendFactor dst;
        WGPUBlendOperation op;
        bool zwrite;
    } kConfigs[4] = {
        {false, WGPUBlendFactor_One,      WGPUBlendFactor_Zero,             WGPUBlendOperation_Add, true},
        {true,  WGPUBlendFactor_SrcAlpha, WGPUBlendFactor_OneMinusSrcAlpha, WGPUBlendOperation_Add, true},
        {true,  WGPUBlendFactor_SrcAlpha, WGPUBlendFactor_OneMinusSrcAlpha, WGPUBlendOperation_Add, false},
        {true,  WGPUBlendFactor_SrcAlpha, WGPUBlendFactor_One,              WGPUBlendOperation_Add, false},
    };
    for (const auto &cfg : kConfigs) {
        WGPURenderPipeline p = create_pipeline(ctx.device, pl, sm, cfg.blend, cfg.src, cfg.dst, cfg.op, cfg.zwrite, msaa);
        if (!p) {
            for (WGPURenderPipeline old : pipes) wgpuRenderPipelineRelease(old);
            wgpuPipelineLayoutRelease(pl);
            wgpuBindGroupLayoutRelease(bgl);
            wgpuShaderModuleRelease(sm);
            std::fprintf(stderr, "[nfg-hwgs] render pipeline creation failed (msaa=%ux)\n", msaa);
            return false;
        }
        pipes.push_back(p);
    }

    g_gpu.device = ctx.device;
    g_gpu.queue = ctx.queue;
    g_gpu.vram = ctx.vram;
    g_gpu.tables = ctx.tables;
    g_gpu.clut = ctx.clut;
    g_gpu.shader = sm;
    g_gpu.bgl = bgl;
    g_gpu.pl = pl;
    g_gpu.pipelines = std::move(pipes);
    g_gpu.scale = std::max(ctx.scale, 1u);
    g_gpu.msaa = msaa;
    g_active.store(true, std::memory_order_release);

    std::fprintf(stderr, "[nfg-hwgs] initialized standalone hardware GS foundation (scale=%ux, msaa=%ux, pipelines=%u)\n",
                 g_gpu.scale, g_gpu.msaa, static_cast<unsigned>(g_gpu.pipelines.size()));
    return true;
}

std::uint32_t compiled_pipeline_count() noexcept {
    return static_cast<std::uint32_t>(g_gpu.pipelines.size());
}

void enqueue_batch(const Classification &cls,
                   const std::uint32_t *prims,
                   std::uint32_t prim_count,
                   const std::uint32_t *setups,
                   std::uint32_t setup_words,
                   std::uint32_t fbp,
                   std::uint32_t fbw,
                   int maxx,
                   int maxy) {
    if (!active() || cls.route == Route::PainterFallback || !prims || !setups || prim_count == 0u) return;
    std::lock_guard<std::mutex> qlk(g_gpu.queue_mutex);

    const std::uint32_t first_v = static_cast<std::uint32_t>(g_gpu.staged_verts.size());
    const std::size_t added_v = unpack_batch_vertices(prims, prim_count, setups, setup_words, g_gpu.staged_verts);
    if (added_v == 0u) return;

    const std::uint32_t *st = setups;
    const std::uint32_t flags = st[0];
    const std::uint32_t w7 = st[7];
    const std::uint32_t sc_x0 = st[10] & 0xFFFFu;
    const std::uint32_t sc_x1 = st[10] >> 16u;
    const std::uint32_t sc_y0 = st[11] & 0xFFFFu;
    const std::uint32_t sc_y1 = st[11] >> 16u;

    const std::uint32_t fb_w_gs = std::max<std::uint32_t>({fbw * 64u, sc_x1 + 1u, static_cast<std::uint32_t>(std::max(maxx + 1, 64))});
    const std::uint32_t fb_h_gs = std::max<std::uint32_t>({448u, sc_y1 + 1u, static_cast<std::uint32_t>(std::max(maxy + 1, 64))});
    const std::uint32_t target_w_px = std::clamp(fb_w_gs * g_gpu.scale, 64u, 4096u);
    const std::uint32_t target_h_px = std::clamp(fb_h_gs * g_gpu.scale, 64u, 4096u);

    const std::uint32_t sx0 = std::min(sc_x0 * g_gpu.scale, target_w_px - 1u);
    const std::uint32_t sy0 = std::min(sc_y0 * g_gpu.scale, target_h_px - 1u);
    const std::uint32_t sx1 = std::clamp((sc_x1 + 1u) * g_gpu.scale, sx0 + 1u, target_w_px);
    const std::uint32_t sy1 = std::clamp((sc_y1 + 1u) * g_gpu.scale, sy0 + 1u, target_h_px);

    HwgsParams base{};
    base.vp_scale[0] = 2.0f * static_cast<float>(g_gpu.scale) / static_cast<float>(target_w_px);
    base.vp_scale[1] = 2.0f * static_cast<float>(g_gpu.scale) / static_cast<float>(target_h_px);
    base.vp_scale[2] = static_cast<float>(g_gpu.scale * g_gpu.scale);
    base.vp_scale[3] = static_cast<float>(st[9]) / 128.0f;
    base.cfg0[0] = (cls.route == Route::HwColorOnly) ? 3u : 0u;
    base.cfg0[1] = (flags & 64u) ? (w7 & 7u) : 1u;  // atst (ALWAYS if ATE off)
    base.cfg0[2] = st[8];                            // aref
    base.cfg0[3] = ((flags & 2u) ? 1u : 0u) |
                   ((flags & 16u) ? 2u : 0u) |
                   ((flags & 8192u) ? 4u : 0u) |
                   ((flags & 16384u) ? 8u : 0u);
    base.cfg1[0] = (w7 >> 20) & 3u;                  // tfx
    base.cfg1[1] = (flags & 4u) ? 1u : 0u;           // fge
    base.cfg1[2] = st[21];                           // fogcol
    base.cfg1[3] = st[22];                           // clut_slot
    base.tex0[0] = st[12];                           // tbp
    base.tex0[1] = st[13];                           // tbw
    base.tex0[2] = st[14];                           // tpsm
    base.tex0[3] = (st[15] & 0xFFFFu) | ((st[15] >> 8) << 16);
    base.clamp0[0] = (w7 >> 24) & 3u;
    base.clamp0[1] = (w7 >> 26) & 3u;
    base.clamp0[2] = st[18];
    base.clamp0[3] = st[19];

    const bool zwrite_cfg = (flags & 32u) == 0u && (flags & 512u) != 0u;

    auto push_draw = [&](std::uint32_t pass_mode, bool zw) {
        PendingDraw pd{};
        pd.fbp = fbp;
        pd.target_w_px = target_w_px;
        pd.target_h_px = target_h_px;
        pd.scissor[0] = sx0; pd.scissor[1] = sy0; pd.scissor[2] = sx1 - sx0; pd.scissor[3] = sy1 - sy0;
        pd.first_vertex = first_v;
        pd.vertex_count = static_cast<std::uint32_t>(added_v);
        pd.pipe_idx = select_pipeline_idx(st, zw);
        pd.params = base;
        pd.params.cfg0[0] = pass_mode;
        g_gpu.staged_draws.push_back(pd);
    };

    if (cls.route == Route::HwTwoPassRgbOnly) {
        push_draw(1u, zwrite_cfg);  // Pass 1: alpha-pass pixels write color + depth
        push_draw(2u, false);       // Pass 2: alpha-fail pixels write color only (no depth write)
    } else if (cls.route == Route::HwColorOnly) {
        push_draw(3u, false);
    } else {
        push_draw(0u, zwrite_cfg);
    }

    std::lock_guard<std::mutex> slk(g_stats_mutex);
    g_stats.vertices_packed += added_v;
}

void encode_pending(WGPUCommandEncoder enc) {
    if (!active() || !enc || !g_gpu.queue) return;

    std::vector<HwgsVertex> verts;
    std::vector<PendingDraw> draws;
    {
        std::lock_guard<std::mutex> qlk(g_gpu.queue_mutex);
        if (g_gpu.staged_draws.empty() || g_gpu.staged_verts.empty()) {
            g_gpu.staged_verts.clear();
            g_gpu.staged_draws.clear();
            return;
        }
        verts.swap(g_gpu.staged_verts);
        draws.swap(g_gpu.staged_draws);
    }

    const std::uint64_t vbytes = verts.size() * sizeof(HwgsVertex);
    const std::uint64_t ubytes = draws.size() * kUboStride;
    if (!ensure_buffer(g_gpu.vbo, g_gpu.vbo_cap, vbytes, WGPUBufferUsage_Vertex, "nfg_hwgs_vbo") ||
        !ensure_buffer(g_gpu.ubo, g_gpu.ubo_cap, ubytes, WGPUBufferUsage_Uniform, "nfg_hwgs_ubo") ||
        !ensure_bind_group()) {
        return;
    }

    wgpuQueueWriteBuffer(g_gpu.queue, g_gpu.vbo, 0, verts.data(), vbytes);
    std::vector<std::uint8_t> ubo_cpu(ubytes, 0u);
    for (std::size_t i = 0; i < draws.size(); ++i) {
        std::memcpy(ubo_cpu.data() + i * kUboStride, &draws[i].params, sizeof(HwgsParams));
    }
    wgpuQueueWriteBuffer(g_gpu.queue, g_gpu.ubo, 0, ubo_cpu.data(), ubytes);

    std::uint64_t passes_done = 0;
    std::uint64_t draws_done = 0;
    std::size_t idx = 0;
    while (idx < draws.size()) {
        const auto &head = draws[idx];
        TargetEntry *tgt = get_or_create_target(head.fbp, head.target_w_px, head.target_h_px);
        std::size_t end = idx + 1u;
        while (end < draws.size() &&
               draws[end].fbp == head.fbp &&
               draws[end].target_w_px == head.target_w_px &&
               draws[end].target_h_px == head.target_h_px) {
            ++end;
        }
        if (tgt) {
            const WGPULoadOp load_op = tgt->initialized ? WGPULoadOp_Load : WGPULoadOp_Clear;
            WGPURenderPassColorAttachment ca = WGPU_RENDER_PASS_COLOR_ATTACHMENT_INIT;
            ca.view = (g_gpu.msaa > 1u) ? tgt->msaa_view : tgt->color_view;
            ca.resolveTarget = (g_gpu.msaa > 1u) ? tgt->color_view : nullptr;
            ca.loadOp = load_op;
            ca.storeOp = WGPUStoreOp_Store;
            ca.clearValue = {0.0, 0.0, 0.0, 1.0};

            WGPURenderPassDepthStencilAttachment da = WGPU_RENDER_PASS_DEPTH_STENCIL_ATTACHMENT_INIT;
            da.view = tgt->depth_view;
            da.depthLoadOp = load_op;
            da.depthStoreOp = WGPUStoreOp_Store;
            da.depthClearValue = 0.0f;

            WGPURenderPassDescriptor rpd = WGPU_RENDER_PASS_DESCRIPTOR_INIT;
            rpd.label = sv("nfg_hwgs_pass");
            rpd.colorAttachmentCount = 1;
            rpd.colorAttachments = &ca;
            rpd.depthStencilAttachment = &da;

            WGPURenderPassEncoder rp = wgpuCommandEncoderBeginRenderPass(enc, &rpd);
            if (rp) {
                wgpuRenderPassEncoderSetVertexBuffer(rp, 0, g_gpu.vbo, 0, vbytes);
                for (std::size_t di = idx; di < end; ++di) {
                    const PendingDraw &d = draws[di];
                    const std::uint32_t dyn_off = static_cast<std::uint32_t>(di * kUboStride);
                    wgpuRenderPassEncoderSetPipeline(rp, g_gpu.pipelines[d.pipe_idx]);
                    wgpuRenderPassEncoderSetBindGroup(rp, 0, g_gpu.bg, 1, &dyn_off);
                    wgpuRenderPassEncoderSetScissorRect(rp, d.scissor[0], d.scissor[1], d.scissor[2], d.scissor[3]);
                    wgpuRenderPassEncoderDraw(rp, d.vertex_count, 1u, d.first_vertex, 0u);
                    ++draws_done;
                }
                wgpuRenderPassEncoderEnd(rp);
                wgpuRenderPassEncoderRelease(rp);
                tgt->initialized = true;
                ++passes_done;
            }
        }
        idx = end;
    }

    std::lock_guard<std::mutex> slk(g_stats_mutex);
    g_stats.hw_render_passes += passes_done;
    g_stats.hw_draw_calls += draws_done;
}

void shutdown() {
    g_active.store(false, std::memory_order_release);
    {
        std::lock_guard<std::mutex> qlk(g_gpu.queue_mutex);
        g_gpu.staged_verts.clear();
        g_gpu.staged_draws.clear();
    }
    for (auto &t : g_gpu.targets) release_target(t);
    g_gpu.targets.clear();
    if (g_gpu.bg) { wgpuBindGroupRelease(g_gpu.bg); g_gpu.bg = nullptr; g_gpu.bg_ubo = nullptr; }
    if (g_gpu.vbo) { wgpuBufferRelease(g_gpu.vbo); g_gpu.vbo = nullptr; g_gpu.vbo_cap = 0; }
    if (g_gpu.ubo) { wgpuBufferRelease(g_gpu.ubo); g_gpu.ubo = nullptr; g_gpu.ubo_cap = 0; }
    for (WGPURenderPipeline p : g_gpu.pipelines) {
        if (p) wgpuRenderPipelineRelease(p);
    }
    g_gpu.pipelines.clear();
    if (g_gpu.pl) { wgpuPipelineLayoutRelease(g_gpu.pl); g_gpu.pl = nullptr; }
    if (g_gpu.bgl) { wgpuBindGroupLayoutRelease(g_gpu.bgl); g_gpu.bgl = nullptr; }
    if (g_gpu.shader) { wgpuShaderModuleRelease(g_gpu.shader); g_gpu.shader = nullptr; }
    g_gpu.device = nullptr;
    g_gpu.queue = nullptr;
    g_gpu.vram = nullptr;
    g_gpu.tables = nullptr;
    g_gpu.clut = nullptr;
}
#endif

}  // namespace ps2::gs::gpu::nfg_hwgs
