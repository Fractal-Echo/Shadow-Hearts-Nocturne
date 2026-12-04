#pragma once

// NFG-HWGS: Standalone opt-in [BETA] hardware PS2 Graphics Synthesizer (GS) renderer.
// Off unless NFG_HWGS=1 is set. Leaves gs.wgsl and hwdraw.cpp untouched.

#include <cstddef>
#include <cstdint>
#include <vector>

#if defined(PS2_GPU) && !defined(__EMSCRIPTEN__)
#include <webgpu/webgpu.h>
#endif

namespace ps2::gs::gpu::nfg_hwgs {

enum class Route : std::uint8_t {
    PainterFallback = 0,
    HwSinglePass = 1,
    HwTwoPassRgbOnly = 2,
    HwColorOnly = 3,
};

enum class FallbackReason : std::uint8_t {
    None = 0,
    Date,
    FbMask,
    Blend,
    Format,
    PrimType,
    SelfReadColor,
    ScanMask,
    AlphaFailZbOnly,
};

struct Classification {
    Route route = Route::PainterFallback;
    FallbackReason reason = FallbackReason::None;
};

struct HwgsVertex {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float s = 0.0f, t = 0.0f, q = 1.0f;
    float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;
    float fog = 1.0f, pad = 0.0f;
};
static_assert(sizeof(HwgsVertex) == 48, "HwgsVertex must stay 48 bytes for WebGPU vertex layout");

struct Stats {
    std::uint64_t batches_total = 0;
    std::uint64_t batches_hw = 0;
    std::uint64_t batches_fallback = 0;
    std::uint64_t shapes_total = 0;
    std::uint64_t shapes_hw_single = 0;
    std::uint64_t shapes_hw_twopass = 0;
    std::uint64_t shapes_hw_color_only = 0;
    std::uint64_t shapes_fallback = 0;
    std::uint64_t fallback_by_reason[9] = {};
    std::uint64_t vertices_packed = 0;
    std::uint64_t hw_draw_calls = 0;
    std::uint64_t hw_render_passes = 0;
};

bool enabled();
bool active() noexcept;
std::uint32_t requested_msaa();

// True for indexed formats stored inside the high bits of a 32-bit GS page (T8H, T4HL, T4HH).
// Shadow Hearts reads these over CT24 without reading the 24-bit color planes.
bool is_high_bit_tex_psm(std::uint32_t tpsm) noexcept;

// Classifies a batch's primary setup[40] + primitive kind (0=tri, 1=sprite, 2=line, 3=point)
// and whether its texture read range overlaps the active framebuffer memory range.
Classification classify_setup(const std::uint32_t *setup, std::uint32_t prim_kind, bool overlaps_color_fb) noexcept;

// Pure CPU vertex unpacker: expands packed 28-word gpu.cpp prim records (triangles + sprites)
// into 48-byte HwgsVertex lists. Appends to `out` and returns the number of vertices appended.
std::size_t unpack_batch_vertices(const std::uint32_t *prims,
                                  std::uint32_t prim_count,
                                  const std::uint32_t *setups,
                                  std::uint32_t setup_words,
                                  std::vector<HwgsVertex> &out);

void record_batch(const Classification &cls, std::uint32_t prim_count) noexcept;
Stats stats() noexcept;
void reset_stats() noexcept;
void report();

#if defined(PS2_GPU) && !defined(__EMSCRIPTEN__)
struct Context {
    WGPUDevice device = nullptr;
    WGPUQueue queue = nullptr;
    WGPUBuffer vram = nullptr;
    WGPUBuffer tables = nullptr;
    WGPUBuffer clut = nullptr;
    std::uint32_t scale = 1;
    std::uint32_t msaa = 1;
};

bool init(const Context &ctx);
std::uint32_t compiled_pipeline_count() noexcept;

void enqueue_batch(const Classification &cls,
                   const std::uint32_t *prims,
                   std::uint32_t prim_count,
                   const std::uint32_t *setups,
                   std::uint32_t setup_words,
                   std::uint32_t fbp,
                   std::uint32_t fbw,
                   int maxx,
                   int maxy);

// Encodes queued hardware render passes into `enc` (called right after ending the compute pass in submit()).
void encode_pending(WGPUCommandEncoder enc);

void shutdown();
#endif

}  // namespace ps2::gs::gpu::nfg_hwgs
