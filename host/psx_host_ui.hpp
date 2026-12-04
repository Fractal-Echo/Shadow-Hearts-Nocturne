#pragma once

// NFG PS1 Host UI, Save-State Thumbnails, Debug HUD & Input Helpers (extracted from host/psx_main.cpp)

#include "psx/gpu.hpp"
#include "psx/mdec.hpp"
#include "psx/spu.hpp"
#include "psx/system.hpp"

#include "build_stamp.hpp"
#include "coop_session.hpp"
#include "debug_hud.hpp"
#include "hotkeys.hpp"
#include "keymap.hpp"
#include "mod_engine.hpp"
#include "psx_achievements.hpp"
#include "stretch.hpp"
#include "ui_draw.hpp"

#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif
#include <SDL.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <string>
#include <vector>

namespace psx_host {

std::string read_text_file(const std::filesystem::path &p);
void write_text_file(const std::filesystem::path &p, const std::string &text);
std::string now_display_timestamp();
void migrate_legacy_states(const std::filesystem::path &game_dir, const std::filesystem::path &states_dir);
bool write_slot_thumb_ps2thb1(const std::filesystem::path &thumb_path,
                              const std::vector<std::uint32_t> &rgba, int w, int h);
bool save_koudelka_slot(const std::filesystem::path &states_dir, int slot,
                        const psx::System &sys, const psx::Gpu &gpu,
                        const psx::Mdec &mdec, const psx::Spu &spu);

struct PsxSlotPreview {
    int loaded_slot = -1;
    bool exists = false;
    std::string timestamp;
    std::string area;
    std::string size_text;
    int disc = 0;
    std::vector<std::uint32_t> thumb_rgba;
    int thumb_w = 0;
    int thumb_h = 0;
};


PsxSlotPreview load_psx_slot_preview(const std::filesystem::path &states_dir, int slot);

void apply_post_fx(std::vector<std::uint32_t> &rgba, int w, int h, const keymap::Config &cfg);

struct UiRect {
    int x = 0, y = 0, w = 0, h = 0;
    bool contains(int px, int py) const noexcept {
        return px >= x && px < (x + w) && py >= y && py < (y + h);
    }
};

constexpr int kPsxTabCount = 7;
constexpr int kPsxMaxVisibleRows = 8;
constexpr int kPsxVideoRowCount = 23;

constexpr const char *kPsxHdrModeKeys[3] = { "off", "auto", "on" };
constexpr const char *kPsxFmvUpscaleKeys[4] = { "off", "standard", "strong", "cinema" };

constexpr const char *kPsxVisualPresetLabels[5] = {
    "Raw PS1 (Original)", "Gothic Noir", "Crisp Classic", "Vibrant HD", "1898 Candlelight"
};
constexpr const char *kPsxVisualPresetKeys[5] = {
    "raw", "gothic_noir", "crisp_classic", "vibrant_hd", "candlelight_1898"
};

struct PsxVideoExtras {
    bool hw_renderer = true;
    bool pgxp = false;
    bool kdl_pad_modern = false;  // [BETA] Swaps Circle/Cross (Circle=Action, Cross=Cancel)
    bool vsync = false;   // false = DXGI ALLOW_TEARING unlocked FPS (safe on 30Hz TVs)
    int hdr_mode = 0;     // 0=Off, 1=Auto (Windows HDR), 2=On (scRGB R16G16B16A16F)
    int hdr_peak_nits = 800;    // 400..1600 peak luminance in nits
    int hdr_paper_white = 200;  // 80..400 paper-white / UI brightness in nits
    int fmv_upscale = 0;        // 0=Off, 1=Standard, 2=Strong, 3=Cinema (2-Pass Deblock)
    int fmv_deblock = 50;       // 0..100 MDEC 8x8 macroblock deblock strength
    int fmv_sharpness = 50;     // 0..100 clamped zero-halo RCAS edge sharpening
    int filter_3d = 2;    // 0=Nearest (stock), 1=Bilinear, 2=Sharp-3D (default)
    int aspect_mode = 1;  // 0=Auto, 1=4:3 (stock), 2=16:10, 3=16:9, 4=21:9, 5=32:9, 6=Stretch
    int scale = 1;        // 1..8 (1 = Native 1x stock)
    int bloom = 0;        // 0..100% Gothic Candlelight HDR Bloom
    bool fxaa = false;    // FXAA 3.11-Lite post-process anti-aliasing
    int vignette = 0;     // 0..75% Filmic Gothic Vignette
    nocturne::hotkeys::HotkeyConfig hotkeys;
};

inline nocturne::hotkeys::HotkeyConfig g_psx_hotkeys{};
inline std::uint16_t g_psx_raw_pad_mask = 0u;
inline bool g_psx_block_pad_until_release = false;

constexpr const char *kPsxAspectLabels[7] = {
    "Auto (Native 4:3)",
    "4:3 Original",
    "16:10 Widescreen",
    "16:9 Widescreen",
    "21:9 Ultrawide",
    "32:9 Super Ultrawide",
    "Stretch"
};

constexpr const char *kPsxAspectKeys[7] = {
    "auto", "4:3", "16:10", "16:9", "21:9", "32:9", "stretch"
};

constexpr const char *kPsxFilter3dLabels[3] = {
    "Nearest (PS1 Authentic)",
    "Bilinear (Smooth 3D)",
    "Sharp-3D (Crisp Bilinear)"
};

constexpr const char *kPsxFilter3dKeys[3] = {
    "nearest", "bilinear", "sharp"
};

inline void parse_psx_video_extras(const std::string &text, const keymap::Config &base_cfg, PsxVideoExtras &vex) {
    vex.hw_renderer = true;
    vex.pgxp = false;
    vex.vsync = false;
    vex.hdr_mode = 0;
    vex.hdr_peak_nits = 800;
    vex.hdr_paper_white = 200;
    vex.fmv_upscale = 0;
    vex.fmv_deblock = 50;
    vex.fmv_sharpness = 50;
    vex.bloom = 0;
    vex.fxaa = false;
    vex.vignette = 0;
    vex.filter_3d = 2; // Sharp-3D default (overridden by explicit filter_3d in keys.ini)
    vex.scale = std::clamp(base_cfg.scale > 0 ? base_cfg.scale : 1, 1, 8);
    if (base_cfg.aspect == 1) vex.aspect_mode = 3;       // 16:9
    else if (base_cfg.aspect == 2) vex.aspect_mode = 6;  // stretch
    else vex.aspect_mode = 1;                            // 4:3

    auto trim = [](std::string s) {
        while (!s.empty() && (s.front() == ' ' || s.front() == '\t' || s.front() == '\r')) s.erase(s.begin());
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) s.pop_back();
        return s;
    };

    std::size_t pos = 0;
    while (pos < text.size()) {
        const std::size_t nl = text.find('\n', pos);
        std::string line = (nl == std::string::npos) ? text.substr(pos) : text.substr(pos, nl - pos);
        pos = (nl == std::string::npos) ? text.size() : (nl + 1);
        const std::size_t hash = line.find('#');
        if (hash != std::string::npos) line.erase(hash);
        const std::size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string k = trim(line.substr(0, eq));
        const std::string v = trim(line.substr(eq + 1));
        if (k == "renderer") {
            vex.hw_renderer = !(v == "sw" || v == "cpu" || v == "0" || v == "false" || v == "software");
        } else if (k == "pgxp") {
            vex.pgxp = !(v == "0" || v == "off" || v == "false");
        } else if (k == "kdl_pad_modern") {
            vex.kdl_pad_modern = !(v == "0" || v == "off" || v == "false");
        } else if (k == "vsync") {
            vex.vsync = (v == "1" || v == "on" || v == "true");
        } else if (k == "hdr_mode") {
            if (v == "auto" || v == "1") vex.hdr_mode = 1;
            else if (v == "on" || v == "2" || v == "true") vex.hdr_mode = 2;
            else vex.hdr_mode = 0;
        } else if (k == "hdr_peak_nits") {
            vex.hdr_peak_nits = std::clamp(std::atoi(v.c_str()), 400, 1600);
        } else if (k == "hdr_paper_white") {
            vex.hdr_paper_white = std::clamp(std::atoi(v.c_str()), 80, 400);
        } else if (k == "fmv_upscale") {
            if (v == "standard" || v == "1" || v == "on" || v == "true") vex.fmv_upscale = 1;
            else if (v == "strong" || v == "2" || v == "high") vex.fmv_upscale = 2;
            else if (v == "cinema" || v == "3" || v == "2pass" || v == "twopass") vex.fmv_upscale = 3;
            else vex.fmv_upscale = 0;
        } else if (k == "fmv_deblock") {
            vex.fmv_deblock = std::clamp(std::atoi(v.c_str()), 0, 100);
        } else if (k == "fmv_sharpness") {
            vex.fmv_sharpness = std::clamp(std::atoi(v.c_str()), 0, 100);
        } else if (k == "psx_bloom" || k == "bloom") {
            vex.bloom = std::clamp(std::atoi(v.c_str()), 0, 100);
        } else if (k == "psx_fxaa" || k == "fxaa") {
            vex.fxaa = (v == "1" || v == "on" || v == "true");
        } else if (k == "psx_vignette" || k == "vignette") {
            vex.vignette = std::clamp(std::atoi(v.c_str()), 0, 75);
        } else if (k == "filter_3d") {
            if (v == "0" || v == "nearest") vex.filter_3d = 0;
            else if (v == "1" || v == "bilinear" || v == "linear") vex.filter_3d = 1;
            else if (v == "2" || v == "sharp" || v == "sharp_3d") vex.filter_3d = 2;
        } else if (k == "scale") {
            const int sc = std::atoi(v.c_str());
            if (sc >= 1 && sc <= 8) vex.scale = sc;
        } else if (k == "aspect") {
            if (v == "auto") vex.aspect_mode = 0;
            else if (v == "4:3" || v == "0") vex.aspect_mode = 1;
            else if (v == "16:10") vex.aspect_mode = 2;
            else if (v == "16:9" || v == "1") vex.aspect_mode = 3;
            else if (v == "21:9") vex.aspect_mode = 4;
            else if (v == "32:9") vex.aspect_mode = 5;
            else if (v == "stretch" || v == "2") vex.aspect_mode = 6;
        } else if (k.rfind("hotkey_", 0) == 0) {
            nocturne::hotkeys::apply_ini_setting(vex.hotkeys, k, v);
        }
    }
    if (!vex.hw_renderer && vex.scale > 4) {
        vex.scale = 4;
    }
}

constexpr int kPsxBindActions[] = {
    keymap::Cross, keymap::Circle, keymap::Triangle, keymap::Square,
    keymap::DpadUp, keymap::DpadDown, keymap::DpadLeft, keymap::DpadRight,
    keymap::LeftUp, keymap::LeftDown, keymap::LeftLeft, keymap::LeftRight,
    keymap::L1, keymap::R1, keymap::L2, keymap::R2,
    keymap::Start, keymap::Select,
};
constexpr int kPsxBindCount = static_cast<int>(std::size(kPsxBindActions));
constexpr int kPsxQuickSaveKbRow = kPsxBindCount + 0;
constexpr int kPsxQuickLoadKbRow = kPsxBindCount + 1;
constexpr int kPsxResetKeysRow = kPsxBindCount + 2;
constexpr int kPsxControlsRowCount = kPsxBindCount + 3;
constexpr int kPsxTrophiesRowCount = 50;

inline bool psx_video_row_is_beta(int orig_row) noexcept {
    return orig_row == 2 || orig_row == 19 || orig_row == 20 || orig_row == 21 || orig_row == 22;
}

inline std::vector<int> psx_visible_video_rows(bool beta_on) {
    std::vector<int> rows;
    rows.reserve(kPsxVideoRowCount);
    for (int r = 0; r < kPsxVideoRowCount; ++r) {
        if (!beta_on && psx_video_row_is_beta(r)) continue;
        rows.push_back(r);
    }
    return rows;
}

inline int psx_visible_tab_count(bool beta_on) noexcept {
    return beta_on ? kPsxTabCount : (kPsxTabCount - 1);  // Hide MODS tab when Beta OFF
}

inline int psx_tab_row_count(int tab, int trophy_total = kPsxTrophiesRowCount, int mod_total = 0, bool beta_on = false) noexcept {
    switch (tab) {
    case 0: return beta_on ? kPsxVideoRowCount : (kPsxVideoRowCount - 5);  // Hide PGXP, HDR x3, FMV Enhancer when Beta OFF
    case 1: return 6;                                   // Audio (+Volume Boost)
    case 2: return 7;                                   // Save States + Photo Mode + Screenshot + Flush + Bug Snapshot
    case 3: return kPsxControlsRowCount;                // Controls (scrollable)
    case 4: return std::max(1, trophy_total);           // Trophies (scrollable)
    case 5: return beta_on ? 8 : 5;                     // Disc & System (+Beta toggle; Turbo + Modern Pad only when Beta ON)
    case 6: return std::max(1, mod_total);              // Gameplay Mods (scrollable)
    default: return 8;
    }
}

inline bool psx_tab_is_scrollable(int tab) noexcept {
    return tab == 0 || tab == 3 || tab == 4 || tab == 6;
}

inline bool psx_row_is_stepper(int tab, int row, bool beta_on = false) noexcept {
    if (tab == 0) return true;        // All Video rows support < / >
    if (tab == 1) return true;        // All 5 Audio rows support < / >
    if (tab == 2) return (row == 0);  // Active Save Slot
    if (tab == 3) return false;       // Controls rows capture keys / reset defaults
    if (tab == 4) return false;       // Trophies rows display trophy progress
    if (tab == 5) return beta_on ? (row <= 5) : (row <= 2);  // Active Disc, Fast Disc, Beta toggle [, Turbo toggle, Turbo speed, Modern Pad]
    return false;
}

struct PsxMenuLayout {
    UiRect modal;
    UiRect close_btn;
    UiRect tabs[kPsxTabCount];
    UiRect rows[kPsxMaxVisibleRows];
    UiRect left_btn[kPsxMaxVisibleRows];
    UiRect right_btn[kPsxMaxVisibleRows];
    UiRect preview_card;
    int tab_count = kPsxTabCount;
    int row_count = 0;      // visible row count (<= kPsxMaxVisibleRows)
    int total_rows = 0;     // total rows in this tab
    int scroll_offset = 0;  // first visible row index
};


PsxMenuLayout compute_psx_menu_layout(int sw, int sh, int tab, int scroll_offset = 0,
                                      int trophy_total = kPsxTrophiesRowCount, int mod_total = 0,
                                      bool beta_on = false);

std::string format_psx_disc_serial(const psx::Cdrom &cdrom);

void draw_quick_menu_overlay(ui_draw::Surface &surf, int tab, int cursor, int scroll_offset,
                             int hover_tab, int hover_row, bool hover_close, int capturing_key_row,
                             const keymap::Config &cfg, const PsxVideoExtras &vex, const psx::System &sys,
                             const psx::Gpu &gpu, bool turbo_toggle, const PsxSlotPreview &slot_prev,
                             const psx_ach::Tracker &trophies, const std::vector<mod_engine::InstalledMod> &mods,
                             const std::string &toast_msg, int mod_settings_idx = -1);

const nocturne::build_stamp::HudBuildInfo &psx_hud_build_info();

debug_hud::Snapshot build_psx_debug_hud_snapshot(
    int win_w, int win_h, double fps_smooth, double cpu_pct, double ram_mb, std::uint64_t total_frames,
    bool turbo_active, int turbo_mul, const keymap::Config &cfg, const PsxVideoExtras &vex,
    const psx::System &sys, const psx::Gpu &gpu, const psx::Mdec &mdec, const psx::Spu &spu,
    const ps2sound::SoundPipe &sound_pipe, const mod_engine::Engine &mod_eng, const coop::CoopSession &coop,
    SDL_GameController *controller, const debug_hud::FrameTimeHistory &hist);

void draw_hud_and_toast(ui_draw::Surface &surf, bool show_hud, double fps, bool turbo, int turbo_mul,
                        int active_disc, int scale, const std::string &toast_msg, double toast_until, double now,
                        const std::string &coop_diag = {});

void draw_photo_mode_bar(ui_draw::Surface &surf, float zoom, float roll_deg,
                         float pan_x, float pan_y, bool frozen, bool hud_hidden);

void update_pad_from_inputs(psx::PadState &pad, const keymap::Config &cfg,
                            const std::uint8_t *kb, SDL_GameController *ctrl, bool &f1_combo_latch,
                            bool modern_pad = false);

}  // namespace psx_host
