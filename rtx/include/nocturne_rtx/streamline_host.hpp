#pragma once

#include "nocturne_rtx/rtx_config.hpp"

#include <cstdint>
#include <memory>
#include <string>

struct ID3D12Device;
struct IDXGIFactory;
struct IDXGISwapChain;

namespace nocturne::rtx {

struct StreamlineFeatureStatus {
    bool sdk_initialized = false;
    bool dlss_sr = false;
    bool dlss_rr = false;
    bool dlss_g = false;
    bool reflex = false;
    std::string interposer_path;
    std::string last_error;
};

// Dynamic runtime host for NVIDIA Streamline SDK (sl.interposer.dll).
// Loads sl.interposer.dll via LoadLibraryW so builds remain 100% link-compatible with
// llvm-mingw and gracefully degrade when Streamline DLLs or NVIDIA GPUs are absent.
class StreamlineHost {
public:
    StreamlineHost();
    ~StreamlineHost();

    StreamlineHost(const StreamlineHost &) = delete;
    StreamlineHost &operator=(const StreamlineHost &) = delete;

    // Must be called BEFORE creating IDXGIFactory / ID3D12Device when using full interposer mode,
    // or before calling bind_d3d12_device() for explicit device registration.
    bool init(const std::string &sdk_bin_dir = {}, bool enable_log = false);
    void shutdown();

    // Register an existing D3D12 device with Streamline and query supported features on the adapter.
    bool bind_d3d12_device(ID3D12Device *device, std::uint32_t adapter_luid_low, std::int32_t adapter_luid_high);

    // Query Streamline feature support (DLSS SR, DLSS RR, DLSS-G, Reflex) for the given adapter LUID.
    StreamlineFeatureStatus query_features(std::uint32_t adapter_luid_low, std::int32_t adapter_luid_high);

    const StreamlineFeatureStatus &status() const noexcept;
    bool is_initialized() const noexcept;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace nocturne::rtx
