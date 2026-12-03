#pragma once

// Lightweight, non-blocking (<5 ms) in-game F1 Bug Snapshot writer shared by PS2 (window.cpp)
// and PS1 Koudelka (psx_main.cpp). Writes a privacy-scrubbed Markdown stat sheet into
// <nocturne_root>/bug_reports/ingame_<slug>_<YYYYMMDD_HHMMSS>.md alongside an optional PNG.

#include "build_stamp.hpp"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

namespace ingame_bug {

struct SnapshotInfo {
    std::string game_title;
    std::string game_slug;
    std::string serial;
    std::string disc_label;
    std::string stage_or_room;
    std::uint64_t frame_count = 0;

    double fps = 0.0;
    double fps_1pct = 0.0;
    double avg_frame_ms = 0.0;
    double max_frame_ms = 0.0;

    std::string gpu_adapter;
    std::string api_and_sync;
    std::string resolution;
    std::string aspect_and_ws;
    std::string post_fx;
    std::string hd_tex_packs;
    std::string hd_fmv_packs;
    std::string active_mods;
    std::string active_cheats;
    std::string audio_status;
    bool experimental_beta = false;
    bool coop_active = false;
    std::string screenshot_filename;  // Relative PNG filename saved alongside the .md (optional)
};

inline std::string scrub_username(std::string s) {
    // Redact Windows "C:\Users\<name>\" or "C:/Users/<name>/" paths so reports stay privacy-safe.
    auto redact_prefix = [&](const std::string &prefix) {
        std::size_t pos = 0;
        while ((pos = s.find(prefix, pos)) != std::string::npos) {
            const std::size_t start = pos + prefix.size();
            std::size_t end = start;
            while (end < s.size() && s[end] != '\\' && s[end] != '/' && s[end] != '"' && s[end] != ' ' && s[end] != '\n' && s[end] != '\r') {
                ++end;
            }
            if (end > start) {
                s.replace(start, end - start, "<USER>");
                pos = start + 6;
            } else {
                pos = start;
            }
        }
    };
    redact_prefix("\\Users\\");
    redact_prefix("/Users/");
    return s;
}

inline std::string timestamp_stamp() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
#ifdef _WIN32
    localtime_s(&tm_buf, &tt);
#else
    localtime_r(&tt, &tm_buf);
#endif
    char buf[32]{};
    std::snprintf(buf, sizeof(buf), "%04d%02d%02d_%02d%02d%02d",
                  tm_buf.tm_year + 1900, tm_buf.tm_mon + 1, tm_buf.tm_mday,
                  tm_buf.tm_hour, tm_buf.tm_min, tm_buf.tm_sec);
    return buf;
}

inline std::filesystem::path resolve_bug_reports_dir(const std::filesystem::path &game_dir) {
    // Portable layout: <nocturne_root>/games/<slug> -> <nocturne_root>/bug_reports
    std::filesystem::path root = game_dir;
    if (root.has_parent_path() && root.parent_path().filename() == "games") {
        root = root.parent_path().parent_path();
    }
    if (root.empty()) root = std::filesystem::current_path();
    return root / "bug_reports";
}

inline bool write_snapshot_markdown(const std::filesystem::path &bug_reports_dir,
                                    const std::string &stem,
                                    const SnapshotInfo &info,
                                    std::filesystem::path *out_md_path = nullptr,
                                    std::string *out_markdown_body = nullptr) {
    std::error_code ec;
    std::filesystem::create_directories(bug_reports_dir, ec);
    if (ec) return false;

    const std::filesystem::path md_path = bug_reports_dir / (stem + ".md");
    const auto build_audit = nocturne::build_stamp::audit_install(bug_reports_dir.parent_path());
    std::ostringstream md;
    md << "# Shadow Hearts: Nocturne — In-Game Bug Snapshot\n\n"
       << "> Generated directly from the in-game `F1` Quick Menu. Attach this file"
       << (info.screenshot_filename.empty() ? "" : (" and `" + info.screenshot_filename + "`"))
       << " to a [GitHub Issue](https://github.com/NfgOdin/Shadow-Hearts-Nocturne/issues/new?template=bug_report.yml).\n\n"
       << nocturne::build_stamp::format_markdown_section(build_audit)
       << "## Session & Game State\n"
       << "- **Title:** " << (info.game_title.empty() ? info.game_slug : info.game_title) << "\n"
       << "- **Serial / Disc:** " << (info.serial.empty() ? "Unknown" : info.serial)
       << (info.disc_label.empty() ? "" : (" (" + info.disc_label + ")")) << "\n"
       << "- **Stage / Room:** " << (info.stage_or_room.empty() ? "N/A" : info.stage_or_room) << "\n"
       << "- **Frame #:** " << info.frame_count << "\n"
       << "- **Experimental / Beta Mode:** " << (info.experimental_beta ? "ON" : "OFF (Safe Mode)") << "\n"
       << "- **Co-op Session:** " << (info.coop_active ? "Active" : "Solo Offline") << "\n\n"
       << "## Performance & Timing\n";
    char perf_buf[160]{};
    std::snprintf(perf_buf, sizeof(perf_buf), "%.1f FPS (1%% low %.0f)  •  avg %.2f ms / max %.2f ms",
                  info.fps, info.fps_1pct, info.avg_frame_ms, info.max_frame_ms);
    md << "- **Frame Rate / Time:** " << perf_buf << "\n"
       << "- **Audio:** " << (info.audio_status.empty() ? "Default" : info.audio_status) << "\n\n"
       << "## Renderer, Packs & Mods\n"
       << "- **GPU Adapter:** " << (info.gpu_adapter.empty() ? "Default" : info.gpu_adapter) << "\n"
       << "- **API / Sync:** " << (info.api_and_sync.empty() ? "Default" : info.api_and_sync) << "\n"
       << "- **Resolution / Scale:** " << (info.resolution.empty() ? "Default" : info.resolution) << "\n"
       << "- **Aspect / Widescreen:** " << (info.aspect_and_ws.empty() ? "4:3" : info.aspect_and_ws) << "\n"
       << "- **Post-FX:** " << (info.post_fx.empty() ? "None" : info.post_fx) << "\n"
       << "- **HD Texture Packs:** " << (info.hd_tex_packs.empty() ? "OFF" : info.hd_tex_packs) << "\n"
       << "- **HD FMV Packs:** " << (info.hd_fmv_packs.empty() ? "OFF" : info.hd_fmv_packs) << "\n"
       << "- **Gameplay Mods:** " << (info.active_mods.empty() ? "None" : info.active_mods) << "\n"
       << "- **Active Cheats:** " << (info.active_cheats.empty() ? "None" : info.active_cheats) << "\n";
    if (!info.screenshot_filename.empty()) {
        md << "- **Attached Screenshot:** `" << info.screenshot_filename << "`\n";
    }
    md << "\n## What Happened?\n"
       << "*(Describe the visual, audio, or gameplay issue you saw here.)*\n";

    const std::string body = scrub_username(md.str());
    std::ofstream out(md_path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(body.data(), static_cast<std::streamsize>(body.size()));
    out.close();
    if (!out) return false;
    if (out_md_path) *out_md_path = md_path;
    if (out_markdown_body) *out_markdown_body = body;
    return true;
}

inline void open_bug_reports_folder(const std::filesystem::path &md_or_dir) {
#ifdef _WIN32
    std::error_code ec;
    const std::filesystem::path abs = std::filesystem::absolute(md_or_dir, ec);
    const std::filesystem::path target = ec ? md_or_dir : abs;
    if (std::filesystem::is_regular_file(target, ec)) {
        const std::wstring arg = L"/select,\"" + target.wstring() + L"\"";
        ShellExecuteW(nullptr, L"open", L"explorer.exe", arg.c_str(), nullptr, SW_SHOWNORMAL);
    } else {
        std::filesystem::create_directories(target, ec);
        ShellExecuteW(nullptr, L"open", target.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
#else
    (void)md_or_dir;
#endif
}

inline void open_github_bug_form() {
#ifdef _WIN32
    ShellExecuteW(nullptr, L"open",
                  L"https://github.com/NfgOdin/Shadow-Hearts-Nocturne/issues/new?template=bug_report.yml",
                  nullptr, nullptr, SW_SHOWNORMAL);
#endif
}

}  // namespace ingame_bug
