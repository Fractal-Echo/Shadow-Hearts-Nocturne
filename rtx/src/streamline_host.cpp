#include "nocturne_rtx/streamline_host.hpp"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <d3d12.h>
#endif

#if defined(_WIN32) && defined(NOCTURNE_HAS_STREAMLINE_HEADERS)
#include <sl.h>
#include <sl_dlss.h>
#include <sl_dlss_d.h>
#include <sl_dlss_g.h>
#include <sl_reflex.h>
#endif

#include <cstdio>
#include <filesystem>
#include <vector>

namespace nocturne::rtx {

#if defined(_WIN32) && defined(NOCTURNE_HAS_STREAMLINE_HEADERS)
namespace {

using PFunSlInit = sl::Result (*)(const sl::Preferences &, uint64_t);
using PFunSlShutdown = sl::Result (*)();
using PFunSlSetD3DDevice = sl::Result (*)(void *);
using PFunSlIsFeatureSupported = sl::Result (*)(sl::Feature, const sl::AdapterInfo &);

void sl_log_callback(sl::LogType type, const char *msg) {
    if (!msg) return;
    const char *tag = (type == sl::LogType::eError) ? "ERR"
                    : (type == sl::LogType::eWarn)  ? "WRN"
                                                    : "INF";
    std::fprintf(stderr, "[SL/%s] %s", tag, msg);
}

std::string wide_to_utf8(const std::wstring &w) {
    if (w.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (len <= 1) return {};
    std::string out(static_cast<std::size_t>(len - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, out.data(), len, nullptr, nullptr);
    return out;
}

}  // namespace

struct StreamlineHost::Impl {
    StreamlineFeatureStatus status;
    HMODULE interposer = nullptr;
    PFunSlInit fn_init = nullptr;
    PFunSlShutdown fn_shutdown = nullptr;
    PFunSlSetD3DDevice fn_set_d3d_device = nullptr;
    PFunSlIsFeatureSupported fn_is_feature_supported = nullptr;
    std::wstring plugin_dir_storage;

    std::filesystem::path find_interposer(const std::string &sdk_bin_dir) const {
        std::vector<std::filesystem::path> dirs;
        if (!sdk_bin_dir.empty()) {
            dirs.emplace_back(sdk_bin_dir);
        }
        wchar_t exe_path[MAX_PATH] = {};
        if (GetModuleFileNameW(nullptr, exe_path, MAX_PATH) > 0) {
            auto exe_dir = std::filesystem::path(exe_path).parent_path();
            dirs.push_back(exe_dir);
            dirs.push_back(exe_dir / "nvidia");
            dirs.push_back(exe_dir / ".." / ".." / "third_party" / "nvidia" / "streamline" / "bin" / "x64");
        }
        auto cwd = std::filesystem::current_path();
        dirs.push_back(cwd / "third_party" / "nvidia" / "streamline" / "bin" / "x64");
        dirs.push_back(cwd / "third_party" / "nvidia" / "streamline" / "bin" / "x64" / "development");

        for (const auto &d : dirs) {
            auto p = d / "sl.interposer.dll";
            if (std::filesystem::exists(p)) {
                return std::filesystem::weakly_canonical(p);
            }
        }
        return {};
    }

    void cleanup() {
        if (status.sdk_initialized && fn_shutdown) {
            fn_shutdown();
        }
        if (interposer) {
            FreeLibrary(interposer);
            interposer = nullptr;
        }
        fn_init = nullptr;
        fn_shutdown = nullptr;
        fn_set_d3d_device = nullptr;
        fn_is_feature_supported = nullptr;
        status = {};
    }
};

StreamlineHost::StreamlineHost() : impl_(std::make_unique<Impl>()) {}
StreamlineHost::~StreamlineHost() { shutdown(); }

bool StreamlineHost::init(const std::string &sdk_bin_dir, bool enable_log) {
    shutdown();

    auto dll_path = impl_->find_interposer(sdk_bin_dir);
    if (dll_path.empty()) {
        impl_->status.last_error = "sl.interposer.dll not found (run scripts/fetch_nvidia_sdks.py)";
        return false;
    }

    impl_->interposer = LoadLibraryW(dll_path.c_str());
    if (!impl_->interposer) {
        impl_->status.last_error = "LoadLibraryW(sl.interposer.dll) failed";
        return false;
    }
    impl_->status.interposer_path = wide_to_utf8(dll_path.wstring());

    impl_->fn_init = reinterpret_cast<PFunSlInit>(GetProcAddress(impl_->interposer, "slInit"));
    impl_->fn_shutdown = reinterpret_cast<PFunSlShutdown>(GetProcAddress(impl_->interposer, "slShutdown"));
    impl_->fn_set_d3d_device = reinterpret_cast<PFunSlSetD3DDevice>(GetProcAddress(impl_->interposer, "slSetD3DDevice"));
    impl_->fn_is_feature_supported = reinterpret_cast<PFunSlIsFeatureSupported>(
        GetProcAddress(impl_->interposer, "slIsFeatureSupported"));

    if (!impl_->fn_init || !impl_->fn_shutdown || !impl_->fn_set_d3d_device || !impl_->fn_is_feature_supported) {
        impl_->status.last_error = "Missing required exports in sl.interposer.dll";
        impl_->cleanup();
        return false;
    }

    impl_->plugin_dir_storage = dll_path.parent_path().wstring();
    const wchar_t *plugin_paths[] = {impl_->plugin_dir_storage.c_str()};

    const sl::Feature features[] = {
        sl::kFeatureDLSS,
        sl::kFeatureDLSS_RR,
        sl::kFeatureDLSS_G,
        sl::kFeatureReflex,
    };

    sl::Preferences pref{};
    pref.showConsole = false;
    pref.logLevel = enable_log ? sl::LogLevel::eVerbose : sl::LogLevel::eOff;
    pref.pathsToPlugins = plugin_paths;
    pref.numPathsToPlugins = 1;
    pref.logMessageCallback = enable_log ? sl_log_callback : nullptr;
    pref.featuresToLoad = features;
    pref.numFeaturesToLoad = static_cast<uint32_t>(sizeof(features) / sizeof(features[0]));
    pref.engine = sl::EngineType::eCustom;
    pref.engineVersion = "1.0.0";
    pref.projectId = "d7a8e41c-9b2f-4e1a-8c3d-5f6a7b8c9d0e";
    pref.renderAPI = sl::RenderAPI::eD3D12;
    pref.flags = sl::PreferenceFlags::eDisableCLStateTracking | sl::PreferenceFlags::eUseManualHooking;

    sl::Result res = impl_->fn_init(pref, sl::kSDKVersion);
    if (res != sl::Result::eOk) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "slInit failed (sl::Result=%d)", static_cast<int>(res));
        impl_->status.last_error = buf;
        impl_->cleanup();
        return false;
    }

    impl_->status.sdk_initialized = true;
    return true;
}

void StreamlineHost::shutdown() {
    if (impl_) impl_->cleanup();
}

bool StreamlineHost::bind_d3d12_device(ID3D12Device *device,
                                       std::uint32_t adapter_luid_low,
                                       std::int32_t adapter_luid_high) {
    if (!impl_ || !impl_->status.sdk_initialized || !device || !impl_->fn_set_d3d_device) {
        return false;
    }
    sl::Result res = impl_->fn_set_d3d_device(device);
    if (res != sl::Result::eOk) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "slSetD3DDevice failed (sl::Result=%d)", static_cast<int>(res));
        impl_->status.last_error = buf;
        return false;
    }
    query_features(adapter_luid_low, adapter_luid_high);
    return true;
}

StreamlineFeatureStatus StreamlineHost::query_features(std::uint32_t adapter_luid_low,
                                                       std::int32_t adapter_luid_high) {
    if (!impl_ || !impl_->status.sdk_initialized || !impl_->fn_is_feature_supported) {
        return impl_ ? impl_->status : StreamlineFeatureStatus{};
    }

    LUID luid{};
    luid.LowPart = adapter_luid_low;
    luid.HighPart = adapter_luid_high;

    sl::AdapterInfo info{};
    info.deviceLUID = reinterpret_cast<uint8_t *>(&luid);
    info.deviceLUIDSizeInBytes = sizeof(luid);

    impl_->status.dlss_sr = (impl_->fn_is_feature_supported(sl::kFeatureDLSS, info) == sl::Result::eOk);
    impl_->status.dlss_rr = (impl_->fn_is_feature_supported(sl::kFeatureDLSS_RR, info) == sl::Result::eOk);
    impl_->status.dlss_g = (impl_->fn_is_feature_supported(sl::kFeatureDLSS_G, info) == sl::Result::eOk);
    impl_->status.reflex = (impl_->fn_is_feature_supported(sl::kFeatureReflex, info) == sl::Result::eOk);
    return impl_->status;
}

const StreamlineFeatureStatus &StreamlineHost::status() const noexcept {
    return impl_->status;
}

bool StreamlineHost::is_initialized() const noexcept {
    return impl_ && impl_->status.sdk_initialized;
}

#else

struct StreamlineHost::Impl {
    StreamlineFeatureStatus status;
};

StreamlineHost::StreamlineHost() : impl_(std::make_unique<Impl>()) {}
StreamlineHost::~StreamlineHost() = default;

bool StreamlineHost::init(const std::string &, bool) {
    impl_->status = {};
    impl_->status.last_error = "Built without Streamline SDK headers (run scripts/fetch_nvidia_sdks.py then reconfigure CMake)";
    return false;
}

void StreamlineHost::shutdown() {
    if (impl_) impl_->status = {};
}

bool StreamlineHost::bind_d3d12_device(ID3D12Device *, std::uint32_t, std::int32_t) { return false; }

StreamlineFeatureStatus StreamlineHost::query_features(std::uint32_t, std::int32_t) {
    return impl_ ? impl_->status : StreamlineFeatureStatus{};
}

const StreamlineFeatureStatus &StreamlineHost::status() const noexcept { return impl_->status; }
bool StreamlineHost::is_initialized() const noexcept { return false; }

#endif

}  // namespace nocturne::rtx
