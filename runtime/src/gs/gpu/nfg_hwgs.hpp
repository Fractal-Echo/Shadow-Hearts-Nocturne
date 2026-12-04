#pragma once

// NFG-HWGS: Standalone opt-in [BETA] hardware PS2 Graphics Synthesizer (GS) renderer.
// Off unless NFG_HWGS=1 is set. Leaves gs.wgsl and hwdraw.cpp untouched.

#include <cstdint>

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
void shutdown();
#endif

}  // namespace ps2::gs::gpu::nfg_hwgs
