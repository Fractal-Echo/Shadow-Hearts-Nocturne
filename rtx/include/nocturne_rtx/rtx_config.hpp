#pragma once

#include <cstdint>
#include <string>

namespace nocturne::rtx {

enum class DlssMode : int {
    Off = 0,
    Dlaa = 1,
    Quality = 2,
    Balanced = 3,
    Performance = 4,
    UltraPerformance = 5,
};

enum class ReflexMode : int {
    Off = 0,
    On = 1,
    OnBoost = 2,
};

struct RtxConfig {
    bool enabled = true;
    DlssMode dlss_mode = DlssMode::Quality;
    ReflexMode reflex_mode = ReflexMode::OnBoost;
    bool frame_gen = false;            // DLSS-G (RTX 40+ Ada/Blackwell only; auto-gated at runtime)
    bool ray_reconstruction = false;   // DLSS-RR (RTX 20+ Tensor Cores; replaces NRD + DLSS SR)
    bool rt_shadows = true;
    bool rt_reflections = true;
    bool rt_gi = false;
    bool rtxdi_enabled = false;
    int rt_max_bounces = 1;
    float rt_roughness_bias = 0.0f;
    bool remix_capture = false;
    bool debug_layer = false;
    std::uint32_t vram_budget_mb = 0;  // 0 = auto (80% of OS DXGI budget)
};

struct RtxCapabilities {
    bool initialized = false;
    bool is_nvidia = false;
    bool is_rtx = false;
    std::string adapter_name;
    std::uint32_t vendor_id = 0;
    std::uint32_t device_id = 0;
    std::uint64_t dedicated_vram_mb = 0;
    std::uint64_t vram_budget_mb = 0;
    std::uint64_t vram_usage_mb = 0;
    int dxr_tier = 0;                  // 0 = none, 10 = DXR 1.0, 11 = DXR 1.1
    bool dxc_available = false;
    bool streamline_loaded = false;
    bool dlss_sr_supported = false;
    bool dlss_rr_supported = false;
    bool dlss_g_supported = false;
    bool reflex_supported = false;
    std::string last_error;
};

inline const char *dlss_mode_name(DlssMode m) noexcept {
    switch (m) {
        case DlssMode::Off: return "Off";
        case DlssMode::Dlaa: return "DLAA";
        case DlssMode::Quality: return "Quality";
        case DlssMode::Balanced: return "Balanced";
        case DlssMode::Performance: return "Performance";
        case DlssMode::UltraPerformance: return "Ultra Performance";
    }
    return "Unknown";
}

inline const char *reflex_mode_name(ReflexMode m) noexcept {
    switch (m) {
        case ReflexMode::Off: return "Off";
        case ReflexMode::On: return "On";
        case ReflexMode::OnBoost: return "On + Boost";
    }
    return "Unknown";
}

}  // namespace nocturne::rtx
