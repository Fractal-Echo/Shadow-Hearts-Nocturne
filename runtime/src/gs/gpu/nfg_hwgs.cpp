#include "nfg_hwgs.hpp"

#include "ps2/os.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

#if defined(PS2_GPU) && !defined(__EMSCRIPTEN__)
#include <vector>
extern const char kNfgHwgsShader[];
#endif

namespace ps2::gs::gpu::nfg_hwgs {

namespace {

std::atomic<bool> g_active{false};
std::mutex g_stats_mutex;
Stats g_stats{};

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
    // Destination-alpha factor (Ad) is unsupported in standard fixed-function without dual-pass target copy.
    if (c == 1u) return false;
    // Supported equations covering Shadow Hearts SH1 / Covenant / FTNW hardware workloads:
    // 1. Standard alpha / FIX lerp: (Cs - Cd) * C + Cd (A=0, B=1, D=1)
    if (a == 0u && b == 1u && d == 1u) return true;
    // 2. Additive: (Cs - 0) * C + Cd (A=0, B=2, D=1)
    if (a == 0u && b == 2u && d == 1u) return true;
    // 3. Subtractive / darken: (0 - Cs) * C + Cd (A=2, B=0, D=1) or (Cd - Cs) * C + 0 (A=1, B=0, D=2)
    if (a == 2u && b == 0u && d == 1u) return true;
    if (a == 1u && b == 0u && d == 2u) return true;
    // 4. Reverse multiplicative fade: (0 - Cd) * C + Cd (A=2, B=1, D=1)
    if (a == 2u && b == 1u && d == 1u) return true;
    // 5. No-op / replace shortcuts: (Cs - 0)*C + 0, (Cd - 0)*C + 0, etc. with D=2 and simple A/B
    if (a == 0u && b == 2u && d == 2u) return true;
    return false;
}

#if defined(PS2_GPU) && !defined(__EMSCRIPTEN__)
struct GpuState {
    WGPUDevice device = nullptr;
    WGPUShaderModule shader = nullptr;
    WGPUBindGroupLayout bgl = nullptr;
    WGPUPipelineLayout pl = nullptr;
    std::vector<WGPURenderPipeline> pipelines;
    std::uint32_t scale = 1;
    std::uint32_t msaa = 1;
} g_gpu;

WGPUStringView sv(const char *s) noexcept {
    return WGPUStringView{s, std::strlen(s)};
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
    vbl.arrayStride = 48;  // 11 floats + 4 bytes padding = 48 bytes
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
    // 0x1B = PSMT8H, 0x24 = PSMT4HL, 0x2C = PSMT4HH
    return tpsm == 0x1Bu || tpsm == 0x24u || tpsm == 0x2Cu;
}

Classification classify_setup(const std::uint32_t *setup, std::uint32_t prim_kind, bool overlaps_color_fb) noexcept {
    if (!setup) return {Route::PainterFallback, FallbackReason::Format};
    // prim_kind: 0 = triangle, 1 = sprite, 2 = line, 3 = point
    if (prim_kind > 1u) return {Route::PainterFallback, FallbackReason::PrimType};

    const std::uint32_t flags = setup[0];
    const std::uint32_t fpsm = setup[3];
    const std::uint32_t fbmsk = setup[4];
    const std::uint32_t w7 = setup[7];

    // Target format must be CT32 (0x00) or CT24 (0x01) for hardware color attachment.
    if (fpsm != 0x00u && fpsm != 0x01u) return {Route::PainterFallback, FallbackReason::Format};
    if (fbmsk != 0u) return {Route::PainterFallback, FallbackReason::FbMask};
    if ((flags & 128u) != 0u) return {Route::PainterFallback, FallbackReason::Date};  // DATE on
    if (((w7 >> 28) & 3u) != 0u) return {Route::PainterFallback, FallbackReason::ScanMask};  // SCANMSK != off

    // Self-read check: CT24 high-bit textures (T8H/T4HL/T4HH) packed inside fbp=0 are SAFE on hardware.
    const bool textured = (flags & 2u) != 0u;
    if (textured && overlaps_color_fb) {
        const std::uint32_t tpsm = setup[14];
        if (!(fpsm == 0x01u && is_high_bit_tex_psm(tpsm))) {
            return {Route::PainterFallback, FallbackReason::SelfReadColor};
        }
    }

    // Alpha blending check
    const bool abe = (flags & 8u) != 0u;
    if (abe) {
        const bool colclamp = (flags & 2048u) != 0u;
        if (!colclamp) return {Route::PainterFallback, FallbackReason::Blend};
        const std::uint32_t alpha_word = (w7 >> 12) & 0xFFu;
        if (!blend_supported(alpha_word)) return {Route::PainterFallback, FallbackReason::Blend};
    }

    // Alpha test + AFAIL routing
    const bool ate = (flags & 64u) != 0u;
    if (!ate) return {Route::HwSinglePass, FallbackReason::None};

    const std::uint32_t atst = w7 & 7u;
    const std::uint32_t afail = (w7 >> 4) & 3u;
    if (afail == 2u) return {Route::PainterFallback, FallbackReason::AlphaFailZbOnly};  // ZB_ONLY
    if (atst == 0u) {
        // ATST=NEVER with FB_ONLY(1) or RGB_ONLY(3): draws color without updating Z.
        return {Route::HwColorOnly, FallbackReason::None};
    }
    if (atst == 1u) {
        return {Route::HwSinglePass, FallbackReason::None};
    }
    if (afail == 3u || afail == 1u) {
        return {Route::HwTwoPassRgbOnly, FallbackReason::None};
    }
    return {Route::HwSinglePass, FallbackReason::None};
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
                 "[nfg-hwgs] batches=%llu (hw=%llu, fallback=%llu) | shapes=%llu | hw_eligible=%llu (%.2f%%: single=%llu, twopass_rgbonly=%llu, color_only=%llu) | fallback=%llu\n",
                 static_cast<unsigned long long>(s.batches_total),
                 static_cast<unsigned long long>(s.batches_hw),
                 static_cast<unsigned long long>(s.batches_fallback),
                 static_cast<unsigned long long>(s.shapes_total),
                 static_cast<unsigned long long>(hw_shapes),
                 pct,
                 static_cast<unsigned long long>(s.shapes_hw_single),
                 static_cast<unsigned long long>(s.shapes_hw_twopass),
                 static_cast<unsigned long long>(s.shapes_hw_color_only),
                 static_cast<unsigned long long>(s.shapes_fallback));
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

    WGPUBindGroupLayoutEntry entries[3]{};
    for (int i = 0; i < 3; ++i) {
        entries[i] = WGPU_BIND_GROUP_LAYOUT_ENTRY_INIT;
        entries[i].binding = static_cast<std::uint32_t>(i);
    }
    entries[0].visibility = WGPUShaderStage_Fragment;
    entries[0].buffer.type = WGPUBufferBindingType_ReadOnlyStorage;
    entries[1].visibility = WGPUShaderStage_Fragment;
    entries[1].buffer.type = WGPUBufferBindingType_ReadOnlyStorage;
    entries[2].visibility = static_cast<WGPUShaderStage>(WGPUShaderStage_Vertex | WGPUShaderStage_Fragment);
    entries[2].buffer.type = WGPUBufferBindingType_Uniform;

    WGPUBindGroupLayoutDescriptor bgld = WGPU_BIND_GROUP_LAYOUT_DESCRIPTOR_INIT;
    bgld.entryCount = 3;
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
    // Pre-compile core Shadow Hearts hardware pipeline variants (Opaque, Alpha Z-write, Alpha Color-only, Additive)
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

void shutdown() {
    g_active.store(false, std::memory_order_release);
    for (WGPURenderPipeline p : g_gpu.pipelines) {
        if (p) wgpuRenderPipelineRelease(p);
    }
    g_gpu.pipelines.clear();
    if (g_gpu.pl) { wgpuPipelineLayoutRelease(g_gpu.pl); g_gpu.pl = nullptr; }
    if (g_gpu.bgl) { wgpuBindGroupLayoutRelease(g_gpu.bgl); g_gpu.bgl = nullptr; }
    if (g_gpu.shader) { wgpuShaderModuleRelease(g_gpu.shader); g_gpu.shader = nullptr; }
    g_gpu.device = nullptr;
}
#endif

}  // namespace ps2::gs::gpu::nfg_hwgs
