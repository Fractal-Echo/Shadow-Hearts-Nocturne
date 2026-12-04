// NFG PS1 Host UI, Save-State Thumbnails, Debug HUD & Input Helpers (extracted from host/psx_main.cpp)

#include "psx_host_ui.hpp"

#include "psx/state.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iterator>

namespace psx_host {

namespace fs = std::filesystem;

std::string read_text_file(const fs::path &p) {
    std::ifstream ifs(p, std::ios::binary);
    if (!ifs.is_open()) return {};
    return std::string((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
}

void write_text_file(const fs::path &p, const std::string &text) {
    std::ofstream ofs(p, std::ios::binary | std::ios::trunc);
    if (ofs.is_open()) ofs.write(text.data(), static_cast<std::streamsize>(text.size()));
}

std::string now_display_timestamp() {
    const std::time_t t = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &t);
#else
    localtime_r(&t, &local);
#endif
    char buf[32] = {};
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &local);
    return buf;
}

// Migrate any legacy root-level Koudelka save states (games/koudelka/slot_N.state)
// into games/koudelka/states/slot_N.state so the Nocturne Launcher displays all slots.
void migrate_legacy_states(const fs::path &game_dir, const fs::path &states_dir) {
    std::error_code ec;
    for (int s = 0; s < 10; ++s) {
        const std::string fname = "slot_" + std::to_string(s) + ".state";
        const fs::path old_path = game_dir / fname;
        const fs::path new_path = states_dir / fname;
        if (fs::is_regular_file(old_path, ec) && !fs::exists(new_path, ec)) {
            fs::create_directories(states_dir, ec);
            fs::rename(old_path, new_path, ec);
            if (ec) {
                ec.clear();
                fs::copy_file(old_path, new_path, fs::copy_options::overwrite_existing, ec);
                if (!ec) fs::remove(old_path, ec);
            }
        }
    }
}

bool write_slot_thumb_ps2thb1(const fs::path &thumb_path, const std::vector<std::uint32_t> &rgba, int w, int h) {
    if (w <= 0 || h <= 0 || rgba.size() < static_cast<std::size_t>(w) * static_cast<std::size_t>(h)) return false;
    constexpr std::uint32_t kThumbW = 160u;
    constexpr std::uint32_t kThumbH = 112u;
    static constexpr char kMagic[8] = {'P', 'S', '2', 'T', 'H', 'B', '1', 0};

    std::vector<std::uint8_t> out(16u + static_cast<std::size_t>(kThumbW) * kThumbH * 3u, 0u);
    std::memcpy(out.data(), kMagic, 8);
    std::memcpy(out.data() + 8, &kThumbW, 4);
    std::memcpy(out.data() + 12, &kThumbH, 4);

    std::uint8_t *dst = out.data() + 16;
    for (std::uint32_t y = 0; y < kThumbH; ++y) {
        const double sy = (static_cast<double>(y) + 0.5) * static_cast<double>(h) / static_cast<double>(kThumbH) - 0.5;
        const int y0 = std::clamp(static_cast<int>(std::floor(sy)), 0, h - 1);
        const int y1 = std::min(y0 + 1, h - 1);
        const double fy = std::clamp(sy - y0, 0.0, 1.0);
        for (std::uint32_t x = 0; x < kThumbW; ++x) {
            const double sx = (static_cast<double>(x) + 0.5) * static_cast<double>(w) / static_cast<double>(kThumbW) - 0.5;
            const int x0 = std::clamp(static_cast<int>(std::floor(sx)), 0, w - 1);
            const int x1 = std::min(x0 + 1, w - 1);
            const double fx = std::clamp(sx - x0, 0.0, 1.0);

            const std::uint32_t c00 = rgba[static_cast<std::size_t>(y0) * w + x0];
            const std::uint32_t c10 = rgba[static_cast<std::size_t>(y0) * w + x1];
            const std::uint32_t c01 = rgba[static_cast<std::size_t>(y1) * w + x0];
            const std::uint32_t c11 = rgba[static_cast<std::size_t>(y1) * w + x1];

            const double w00 = (1.0 - fx) * (1.0 - fy);
            const double w10 = fx * (1.0 - fy);
            const double w01 = (1.0 - fx) * fy;
            const double w11 = fx * fy;

            auto blend_ch = [&](int shift) -> std::uint8_t {
                const double v = ((c00 >> shift) & 0xFFu) * w00 +
                                 ((c10 >> shift) & 0xFFu) * w10 +
                                 ((c01 >> shift) & 0xFFu) * w01 +
                                 ((c11 >> shift) & 0xFFu) * w11;
                return static_cast<std::uint8_t>(std::clamp(static_cast<int>(v + 0.5), 0, 255));
            };
            const std::size_t di = (static_cast<std::size_t>(y) * kThumbW + x) * 3u;
            dst[di + 0] = blend_ch(0);   // R (ABGR8888 little-endian)
            dst[di + 1] = blend_ch(8);   // G
            dst[di + 2] = blend_ch(16);  // B
        }
    }
    std::ofstream ofs(thumb_path, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) return false;
    ofs.write(reinterpret_cast<const char *>(out.data()), static_cast<std::streamsize>(out.size()));
    return ofs.good();
}

bool save_koudelka_slot(const fs::path &states_dir, int slot,
                        const psx::System &sys, const psx::Gpu &gpu,
                        const psx::Mdec &mdec, const psx::Spu &spu) {
    std::error_code ec;
    fs::create_directories(states_dir, ec);
    const std::string base = "slot_" + std::to_string(std::clamp(slot, 0, 9));
    const fs::path state_path = states_dir / (base + ".state");
    if (!psx::save_state_file(state_path.string(), sys, gpu, mdec, spu)) return false;

    const std::size_t bytes = fs::is_regular_file(state_path, ec)
                                  ? static_cast<std::size_t>(fs::file_size(state_path, ec))
                                  : 0u;
    const int disc = std::clamp(sys.cdrom.active_disc(), 1, 4);
    const psx_ach::PartySnapshot snap = psx_ach::inspect_ram(sys.mem.ram);
    const int party_lv = snap.valid ? snap.max_level : 0;
    const double fps_div = gpu.is_pal() ? 50.0 : 60.0;
    const double playtime_sec = (snap.valid && snap.playtime_frames > 0u)
                                    ? (static_cast<double>(snap.playtime_frames) / fps_div)
                                    : (static_cast<double>(sys.frame_count) / fps_div);
    char meta[512];
    std::snprintf(meta, sizeof meta,
                  "timestamp=%s\nframe=%llu\nbytes=%zu\ndisc=%d\narea=Nemeton Monastery (Disc %d)\nlevel=%d\nplaytime=%.2f\n",
                  now_display_timestamp().c_str(),
                  static_cast<unsigned long long>(sys.frame_count),
                  bytes,
                  disc,
                  disc,
                  party_lv,
                  playtime_sec);
    write_text_file(states_dir / (base + ".meta"), meta);

    std::vector<std::uint32_t> frame_rgba;
    int fw = 0, fh = 0;
    gpu.present_rgba8888(frame_rgba, fw, fh);
    if (fw > 0 && fh > 0) {
        write_slot_thumb_ps2thb1(states_dir / (base + ".thumb"), frame_rgba, fw, fh);
    }
    return true;
}


PsxSlotPreview load_psx_slot_preview(const fs::path &states_dir, int slot) {
    PsxSlotPreview p;
    slot = std::clamp(slot, 0, 9);
    p.loaded_slot = slot;
    const std::string base = "slot_" + std::to_string(slot);
    const fs::path state_path = states_dir / (base + ".state");
    std::error_code ec;
    p.exists = fs::is_regular_file(state_path, ec);
    if (!p.exists) return p;

    const auto sz = fs::file_size(state_path, ec);
    if (!ec) {
        char buf[32];
        if (sz >= 1024u * 1024u) {
            std::snprintf(buf, sizeof buf, "%.2f MB", static_cast<double>(sz) / (1024.0 * 1024.0));
        } else {
            std::snprintf(buf, sizeof buf, "%.0f KB", static_cast<double>(sz) / 1024.0);
        }
        p.size_text = buf;
    }

    const std::string meta = read_text_file(states_dir / (base + ".meta"));
    std::size_t pos = 0;
    while (pos < meta.size()) {
        std::size_t nl = meta.find('\n', pos);
        std::string line = (nl == std::string::npos) ? meta.substr(pos) : meta.substr(pos, nl - pos);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::size_t eq = line.find('=');
        if (eq != std::string::npos) {
            const std::string k = line.substr(0, eq);
            const std::string v = line.substr(eq + 1);
            if (k == "timestamp") p.timestamp = v;
            else if (k == "area") p.area = v;
            else if (k == "disc") p.disc = std::atoi(v.c_str());
        }
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }

    std::ifstream tf(states_dir / (base + ".thumb"), std::ios::binary);
    if (tf.is_open()) {
        char hdr[16] = {};
        if (tf.read(hdr, 16) && std::memcmp(hdr, "PS2THB1\0", 8) == 0) {
            std::uint32_t tw = 0, th = 0;
            std::memcpy(&tw, hdr + 8, 4);
            std::memcpy(&th, hdr + 12, 4);
            if (tw > 0 && th > 0 && tw <= 640 && th <= 480) {
                const std::size_t rgb_bytes = static_cast<std::size_t>(tw) * th * 3u;
                std::vector<std::uint8_t> rgb(rgb_bytes);
                if (tf.read(reinterpret_cast<char *>(rgb.data()), static_cast<std::streamsize>(rgb_bytes))) {
                    p.thumb_w = static_cast<int>(tw);
                    p.thumb_h = static_cast<int>(th);
                    p.thumb_rgba.resize(static_cast<std::size_t>(tw) * th);
                    for (std::size_t i = 0; i < p.thumb_rgba.size(); ++i) {
                        p.thumb_rgba[i] = ui_draw::rgba(rgb[i * 3 + 0], rgb[i * 3 + 1], rgb[i * 3 + 2], 255);
                    }
                }
            }
        }
    }
    return p;
}

void apply_post_fx(std::vector<std::uint32_t> &rgba, int w, int h, const keymap::Config &cfg) {
    const bool need_color = (cfg.brightness != 0 || cfg.contrast != 100);
    const bool need_scan = (cfg.scanlines > 0);
    if (!need_color && !need_scan) return;

    const int br_offset = (cfg.brightness * 255) / 100;
    const int contrast_mul = (cfg.contrast * 256) / 100;
    const int scan_Keep = 256 - std::clamp(cfg.scanlines * 2, 0, 220);

    for (int y = 0; y < h; ++y) {
        const bool is_scanline = need_scan && ((y & 1) != 0);
        std::uint32_t *row = rgba.data() + y * w;
        for (int x = 0; x < w; ++x) {
            std::uint32_t px = row[x];
            int r = px & 0xFF;
            int g = (px >> 8) & 0xFF;
            int b = (px >> 16) & 0xFF;
            if (need_color) {
                r = (((r - 128) * contrast_mul) >> 8) + 128 + br_offset;
                g = (((g - 128) * contrast_mul) >> 8) + 128 + br_offset;
                b = (((b - 128) * contrast_mul) >> 8) + 128 + br_offset;
                r = std::clamp(r, 0, 255);
                g = std::clamp(g, 0, 255);
                b = std::clamp(b, 0, 255);
            }
            if (is_scanline) {
                r = (r * scan_Keep) >> 8;
                g = (g * scan_Keep) >> 8;
                b = (b * scan_Keep) >> 8;
            }
            row[x] = static_cast<std::uint32_t>(r) |
                     (static_cast<std::uint32_t>(g) << 8) |
                     (static_cast<std::uint32_t>(b) << 16) |
                     0xFF000000u;
        }
    }
}

PsxMenuLayout compute_psx_menu_layout(int sw, int sh, int tab, int scroll_offset,
                                      int trophy_total, int mod_total,
                                      bool beta_on) {
    PsxMenuLayout L{};
    L.tab_count = psx_visible_tab_count(beta_on);
    L.total_rows = psx_tab_row_count(tab, trophy_total, mod_total, beta_on);
    L.row_count = std::min(L.total_rows, kPsxMaxVisibleRows);
    const int max_scroll = std::max(0, L.total_rows - L.row_count);
    L.scroll_offset = std::clamp(scroll_offset, 0, max_scroll);

    const int mw = std::clamp(sw - 48, 300, 740);
    const int mh = std::clamp(sh - 40, 260, 560);
    const int mx = (sw - mw) / 2;
    const int my = (sh - mh) / 2;
    L.modal = {mx, my, mw, mh};
    L.close_btn = {mx + mw - 102, my + 14, 84, 30};

    const int tab_y = my + 64;
    const int tab_h = 34;
    const int tab_gap = 6;
    const int tab_total_w = mw - 36;
    const int tab_w = (tab_total_w - tab_gap * (L.tab_count - 1)) / std::max(1, L.tab_count);
    for (int t = 0; t < L.tab_count; ++t) {
        L.tabs[t] = {mx + 18 + t * (tab_w + tab_gap), tab_y, tab_w, tab_h};
    }

    const int row_y0 = tab_y + tab_h + 14;
    const int footer_y = my + mh - 36;
    int avail_h = std::max(120, footer_y - row_y0 - 8);
    // On Save States tab, reserve room below the 5 action rows for the 160x112 slot preview card
    const int preview_reserve = (tab == 2 && avail_h >= 270) ? 132 : 0;
    const int rows_avail_h = std::max(120, avail_h - preview_reserve);
    const int row_h = std::clamp(rows_avail_h / std::max(1, L.row_count), 32, (tab == 2 && preview_reserve > 0) ? 40 : 46);
    const int btn_w = 34;
    const int val_span = std::min(250, mw / 2 - 20);
    for (int i = 0; i < L.row_count; ++i) {
        const int ry = row_y0 + i * row_h;
        L.rows[i] = {mx + 18, ry, mw - 36, row_h - 5};
        const int abs_row = L.scroll_offset + i;
        if (psx_row_is_stepper(tab, abs_row, beta_on)) {
            const int rx_end = mx + mw - 24;
            L.right_btn[i] = {rx_end - btn_w, ry + 3, btn_w, row_h - 11};
            L.left_btn[i] = {rx_end - val_span, ry + 3, btn_w, row_h - 11};
        }
    }
    if (tab == 2 && preview_reserve > 0) {
        const int py = row_y0 + L.row_count * row_h + 6;
        const int ph = std::max(96, footer_y - py - 6);
        L.preview_card = {mx + 18, py, mw - 36, ph};
    }
    return L;
}

// Format active PS1 disc serial (e.g. "SLES_028.99" -> "SLES-02899"), falling back to NTSC-U Koudelka serials.
std::string format_psx_disc_serial(const psx::Cdrom &cdrom) {
    const std::string raw = cdrom.active_boot_exe();
    if (raw.size() >= 10) {
        std::string out;
        out.reserve(raw.size());
        for (char c : raw) {
            if (c == '_') out.push_back('-');
            else if (c == '.') continue;
            else if (c >= 'a' && c <= 'z') out.push_back(static_cast<char>(c - ('a' - 'A')));
            else out.push_back(c);
        }
        if (!out.empty()) return out;
    }
    const int ad = cdrom.active_disc();
    return ad == 1 ? "SLUS-01051" : (ad == 2 ? "SLUS-01100" : (ad == 3 ? "SLUS-01101" : "SLUS-01102"));
}

void draw_quick_menu_overlay(ui_draw::Surface &surf, int tab, int cursor, int scroll_offset,
                             int hover_tab, int hover_row, bool hover_close, int capturing_key_row,
                             const keymap::Config &cfg, const PsxVideoExtras &vex, const psx::System &sys,
                             const psx::Gpu &gpu, bool turbo_toggle, const PsxSlotPreview &slot_prev,
                             const psx_ach::Tracker &trophies, const std::vector<mod_engine::InstalledMod> &mods,
                             const std::string &toast_msg, int mod_settings_idx) {
    using namespace ui_draw;
    const int sw = surf.width;
    const int sh = surf.height;

    // Dark translucent Gothic backdrop
    surf.fill_rect(0, 0, sw, sh, rgba(8, 6, 12, 195));

    const bool beta_on = (cfg.experimental_beta != 0);
    const bool in_mod_cfg = (tab == 6 && mod_settings_idx >= 0 && mod_settings_idx < static_cast<int>(mods.size()));
    const int mod_rows_total = in_mod_cfg
        ? (static_cast<int>(mods[static_cast<std::size_t>(mod_settings_idx)].settings.size()) + 2)
        : static_cast<int>(mods.size());
    const PsxMenuLayout L = compute_psx_menu_layout(sw, sh, tab, scroll_offset, trophies.total_count(), mod_rows_total, beta_on);
    const int mx = L.modal.x, my = L.modal.y, mw = L.modal.w, mh = L.modal.h;

    surf.fill_gradient_rounded_rect(mx, my, mw, mh, 12.0f, rgba(24, 17, 28, 248), rgba(14, 10, 18, 248));
    surf.stroke_rounded_rect(mx, my, mw, mh, 12.0f, 1.5f, rgba(196, 154, 88, 230));

    // Gothic Header
    draw_text(surf, mx + 22, my + 12, FontStyle::Serif, 20, true,
              "KOUDELKA (1898 PREQUEL) — QUICK MENU", rgba(240, 210, 145));
    char sub[256];
    if (beta_on) {
        std::snprintf(sub, sizeof(sub), "Disc %d/4  •  %s %dx  •  Slot %d  •  [BETA] Experimental Mode — Use at your own risk",
                      sys.cdrom.active_disc(),
                      gpu.is_hw_renderer_active() ? "D3D11" : "SW",
                      gpu.scale, cfg.save_slot);
    } else {
        std::snprintf(sub, sizeof(sub), "Disc %d/4  •  %s %dx (%dx%d)  •  Slot %d  •  Trophies %d/%d",
                      sys.cdrom.active_disc(),
                      gpu.is_hw_renderer_active() ? "D3D11" : "SW",
                      gpu.scale, 320 * gpu.scale, 240 * gpu.scale,
                      cfg.save_slot, trophies.unlocked_count(), trophies.total_count());
    }
    draw_text(surf, mx + 22, my + 38, FontStyle::Sans, 12, beta_on, sub,
              beta_on ? rgba(245, 185, 88) : rgba(178, 168, 188));

    // Close / Resume clickable pill button
    surf.fill_rounded_rect(L.close_btn.x, L.close_btn.y, L.close_btn.w, L.close_btn.h, 6.0f,
                           hover_close ? rgba(128, 42, 56, 235) : rgba(48, 30, 42, 225));
    surf.stroke_rounded_rect(L.close_btn.x, L.close_btn.y, L.close_btn.w, L.close_btn.h, 6.0f, 1.0f,
                             hover_close ? rgba(240, 198, 118, 240) : rgba(175, 138, 82, 180));
    const auto cm = measure_text(FontStyle::Sans, 12, true, "Resume");
    draw_text(surf, L.close_btn.x + (L.close_btn.w - cm.width) / 2, L.close_btn.y + 7,
              FontStyle::Sans, 12, true, "Resume", rgba(245, 226, 185));

    // Tab bar
    static constexpr const char *kTabNames[kPsxTabCount] = {
        "GRAPHICS", "AUDIO", "SAVES", "CONTROLS", "TROPHIES", "SYSTEM", "[BETA] MODS"
    };
    for (int t = 0; t < L.tab_count; ++t) {
        const UiRect &tr = L.tabs[t];
        const bool active = (t == tab);
        const bool hov = (t == hover_tab);
        surf.fill_rounded_rect(tr.x, tr.y, tr.w, tr.h, 7.0f,
                               active ? rgba(102, 36, 52, 240)
                                      : (hov ? rgba(54, 34, 48, 225) : rgba(28, 20, 34, 215)));
        surf.stroke_rounded_rect(tr.x, tr.y, tr.w, tr.h, 7.0f, active ? 1.5f : 1.0f,
                                 active ? rgba(232, 188, 110, 245) : rgba(140, 112, 74, 150));
        const auto tm = measure_text(FontStyle::Sans, 11, true, kTabNames[t]);
        draw_text(surf, tr.x + (tr.w - tm.width) / 2, tr.y + (tr.h - 15) / 2,
                  FontStyle::Sans, 11, true, kTabNames[t],
                  active ? rgba(255, 238, 195) : rgba(190, 182, 200));
    }

    std::string labels[kPsxMaxVisibleRows];
    std::string vals[kPsxMaxVisibleRows];
    char buf[96];

    if (tab == 0) {
        std::string all_labels[kPsxVideoRowCount];
        std::string all_vals[kPsxVideoRowCount];
        all_labels[0]  = "Renderer Backend";
        all_labels[1]  = "Internal Resolution Scale";
        all_labels[2]  = "PGXP Subpixel Precision";
        all_labels[3]  = "3D Texture Filtering";
        all_labels[4]  = "Aspect Ratio";
        all_labels[5]  = "Display Mode";
        all_labels[6]  = "Upscale Filter (2D / Output)";
        all_labels[7]  = "Brightness";
        all_labels[8]  = "Contrast";
        all_labels[9]  = "CRT Scanlines";
        all_labels[10] = nocturne::i18n::tr("qm.graphics.debug_hud", "Debug & Performance HUD (F10)");
        all_labels[11] = "24-Bit Smooth De-Dither";
        all_labels[12] = "Visual Preset";
        all_labels[13] = "CAS Contrast Sharpening";
        all_labels[14] = "AMD FSR 1.0 Upscaling (EASU)";
        all_labels[15] = "VSync";
        all_labels[16] = "Gothic Candlelight Bloom";
        all_labels[17] = "FXAA Anti-Aliasing";
        all_labels[18] = "Filmic Gothic Vignette";
        all_labels[19] = nocturne::i18n::tr("qm.graphics.hdr_mode", "Native HDR Output (scRGB)");
        all_labels[20] = nocturne::i18n::tr("qm.graphics.hdr_peak", "HDR Peak Brightness");
        all_labels[21] = nocturne::i18n::tr("qm.graphics.hdr_paper_white", "HDR Paper White (UI)");
        all_labels[22] = nocturne::i18n::tr("qm.graphics.fmv_upscale", "Real-Time FMV Enhancer");

        all_vals[0] = gpu.is_hw_renderer_active() ? "Direct3D 11 (Hardware GPU)" : "Software (CPU Rasterizer)";
        std::snprintf(buf, sizeof buf, "%dx (%dx%d)", gpu.scale, 320 * gpu.scale, 240 * gpu.scale);
        all_vals[1] = buf;
        all_vals[2] = gpu.pgxp_enabled ? "On (Subpixel + Persp UV)" : "Off (PS1 Integer GTE)";
        all_vals[3] = kPsxFilter3dLabels[std::clamp(gpu.filter_3d, 0, 2)];
        all_vals[4] = kPsxAspectLabels[std::clamp(vex.aspect_mode, 0, 6)];
        all_vals[5] = cfg.fullscreen ? "Fullscreen" : "Windowed";
        all_vals[6] = cfg.sharp_2d <= 0 ? "Smooth (Linear)" : "Crisp (Nearest)";
        std::snprintf(buf, sizeof buf, "%+d%%", cfg.brightness); all_vals[7] = buf;
        std::snprintf(buf, sizeof buf, "%d%%", cfg.contrast); all_vals[8] = buf;
        if (cfg.scanlines == 0) all_vals[9] = "Off";
        else { std::snprintf(buf, sizeof buf, "%d%%", cfg.scanlines); all_vals[9] = buf; }
        {
            const int pm = debug_hud::clamp_mode(cfg.perf_hud);
            if (pm == 1) all_vals[10] = nocturne::i18n::tr("qm.graphics.debug_hud_compact", "Compact");
            else if (pm == 2) all_vals[10] = nocturne::i18n::tr("qm.graphics.debug_hud_full", "Full");
            else all_vals[10] = nocturne::i18n::tr("qm.common.off", "Off");
        }
        all_vals[11] = gpu.disable_dithering ? "On (Smooth 24-Bit)" : "Off (PS1 4x4 Bayer)";
        all_vals[12] = kPsxVisualPresetLabels[std::clamp(gpu.visual_preset, 0, 4)];
        all_vals[13] = gpu.cas_sharpening ? "On (Crisp Edges)" : "Off";
        all_vals[14] = gpu.fsr_upscale ? "On (EASU Spatial)" : "Off";
        all_vals[15] = gpu.vsync ? "On (Sync to Display)" : "Off (Low Latency)";
        all_vals[16] = (vex.bloom <= 0) ? "Off" : (std::to_string(vex.bloom) + "%");
        all_vals[17] = gpu.fxaa ? "On (Smooth 3D Edges)" : "Off";
        all_vals[18] = (vex.vignette <= 0) ? "Off" : (std::to_string(vex.vignette) + "%");
        {
            const int hm = std::clamp(vex.hdr_mode, 0, 2);
            if (hm == 0) {
                all_vals[19] = nocturne::i18n::tr("qm.common.off", "Off");
            } else if (hm == 1) {
                all_vals[19] = gpu.is_hdr_active()
                    ? nocturne::i18n::tr("qm.graphics.hdr_auto_on", "Auto (scRGB HDR Active)")
                    : nocturne::i18n::tr("qm.graphics.hdr_auto_sdr", "Auto (SDR Display)");
            } else {
                all_vals[19] = gpu.is_hdr_active()
                    ? nocturne::i18n::tr("qm.graphics.hdr_on_active", "On (scRGB HDR Active)")
                    : nocturne::i18n::tr("qm.graphics.hdr_on_fallback", "On (SDR Fallback)");
            }
        }
        all_vals[20] = std::to_string(std::clamp(vex.hdr_peak_nits, 400, 1600)) + " nits";
        all_vals[21] = std::to_string(std::clamp(vex.hdr_paper_white, 80, 400)) + " nits";
        {
            const int fm = std::clamp(vex.fmv_upscale, 0, 3);
            if (fm == 1) all_vals[22] = nocturne::i18n::tr("qm.graphics.fmv_standard", "Standard (Deblock + Upscale)");
            else if (fm == 2) all_vals[22] = nocturne::i18n::tr("qm.graphics.fmv_strong", "Strong (Deep Deblock + Sharp)");
            else if (fm == 3) all_vals[22] = nocturne::i18n::tr("qm.graphics.fmv_cinema", "Cinema (2-Pass Deblock)");
            else all_vals[22] = nocturne::i18n::tr("qm.common.off", "Off");
        }

        const auto vis_rows = psx_visible_video_rows(beta_on);
        for (int i = 0; i < L.row_count; ++i) {
            const int vis_idx = L.scroll_offset + i;
            if (vis_idx >= 0 && vis_idx < static_cast<int>(vis_rows.size())) {
                const int orig_r = vis_rows[static_cast<std::size_t>(vis_idx)];
                labels[i] = psx_video_row_is_beta(orig_r) ? ("[BETA] " + all_labels[orig_r]) : all_labels[orig_r];
                vals[i] = all_vals[orig_r];
            }
        }
    } else if (tab == 1) {
        labels[0] = nocturne::i18n::tr("launcher.settings.master_vol", "Master Volume");
        labels[1] = nocturne::i18n::tr("launcher.settings.volume_boost", "Allow Volume Boost (up to 200%)");
        labels[2] = nocturne::i18n::tr("qm.audio.mute", "Mute Audio");
        labels[3] = "BGM / FMV (XA) Volume";
        labels[4] = "SFX / SPU Voice Volume";
        labels[5] = "Audio Time-Stretch";
        std::snprintf(buf, sizeof buf, "%d%%%s", cfg.master_volume, cfg.master_volume > 100 ? " [BOOST]" : ""); vals[0] = buf;
        vals[1] = cfg.volume_boost ? nocturne::i18n::tr("qm.common.on", "On") : nocturne::i18n::tr("qm.common.off", "Off");
        vals[2] = cfg.mute ? "Muted" : "Off";
        std::snprintf(buf, sizeof buf, "%d%%", cfg.bgm_volume); vals[3] = buf;
        std::snprintf(buf, sizeof buf, "%d%%", cfg.sfx_volume); vals[4] = buf;
        vals[5] = cfg.audio_stretch != 0 ? "On" : "Off";
    } else if (tab == 2) {
        labels[0] = "Active Save Slot";
        labels[1] = "Save State to Active Slot (Ctrl+Num 0-9)";
        labels[2] = "Load State from Active Slot (Shift+Num 0-9)";
        labels[3] = "Photo Mode (Free-Cam) (F4)";
        labels[4] = "Take Clean Screenshot (F12)";
        labels[5] = "Flush PS1 Memory Card Now";
        labels[6] = nocturne::i18n::tr("qm.main.bug_snapshot", "Capture Bug Snapshot");
        std::snprintf(buf, sizeof buf, "Slot %d (%s)", cfg.save_slot, slot_prev.exists ? "Saved" : "Empty"); vals[0] = buf;
        std::snprintf(buf, sizeof buf, "slot_%d.state", cfg.save_slot); vals[1] = buf;
        vals[2] = slot_prev.exists ? "Load & Resume" : "Empty";
        vals[3] = "HUD Toggle & Tilt";
        vals[4] = "PNG Capture";
        vals[5] = "memcard.mcr";
        vals[6] = "bug_reports/*.md";
    } else if (tab == 3) {
        const std::string unbound_lbl = nocturne::i18n::tr("qm.keys.unbound", "Unbound");
        for (int i = 0; i < L.row_count; ++i) {
            const int abs_row = L.scroll_offset + i;
            if (abs_row < kPsxBindCount) {
                const int act = kPsxBindActions[abs_row];
                labels[i] = keymap::action_label(act);
                if (capturing_key_row == abs_row) {
                    vals[i] = "Press a key... (Esc cancels)";
                } else {
                    vals[i] = keymap::keys_text(cfg, act);
                }
            } else if (abs_row == kPsxQuickSaveKbRow || abs_row == kPsxQuickLoadKbRow) {
                const bool is_qs = (abs_row == kPsxQuickSaveKbRow);
                labels[i] = is_qs
                    ? nocturne::i18n::tr("qm.keys.quicksave_kb", "Quick Save Hotkey (Optional)")
                    : nocturne::i18n::tr("qm.keys.quickload_kb", "Quick Load Hotkey (Optional)");
                if (capturing_key_row == abs_row) {
                    vals[i] = nocturne::i18n::tr("qm.keys.press_chord", "Press key or chord... (Backspace/Del clears, Esc cancels)");
                } else {
                    const std::string &cur = is_qs ? g_psx_hotkeys.quicksave_kb : g_psx_hotkeys.quickload_kb;
                    vals[i] = cur.empty() ? unbound_lbl : cur;
                }
            } else {
                labels[i] = "Restore Default Keyboard Bindings";
                vals[i] = "Reset keys.ini";
            }
        }
    } else if (tab == 4) {
        const auto &ents = trophies.entries();
        for (int i = 0; i < L.row_count; ++i) {
            const int abs_row = L.scroll_offset + i;
            if (abs_row >= 0 && abs_row < static_cast<int>(ents.size())) {
                const auto &e = ents[static_cast<std::size_t>(abs_row)];
                const bool masked = e.secret && !e.unlocked;
                labels[i] = masked ? "Secret Trophy" : e.title;
                if (e.unlocked) {
                    vals[i] = std::string(achievements::catalog_tier_short(e.tier)) + "  •  UNLOCKED";
                } else if (!masked && !e.progress_text.empty()) {
                    vals[i] = e.progress_text;
                } else {
                    vals[i] = achievements::catalog_tier_short(e.tier);
                }
            }
        }
    } else if (tab == 5) {
        const int ad = sys.cdrom.active_disc();
        const std::string ser = format_psx_disc_serial(sys.cdrom);
        labels[0] = "Active Disc (1-4)";
        labels[1] = "Fast Disc Loading (16x Data)";
        labels[2] = nocturne::i18n::tr("qm.beta.toggle", "Experimental / Beta Features");
        std::snprintf(buf, sizeof buf, "Disc %d (%s)", ad, ser.c_str());
        vals[0] = buf;
        vals[1] = sys.cdrom.fast_loading() ? "On (Auto 1x/2x XA/FMV)" : "Off (1x/2x PS1 CD)";
        vals[2] = beta_on
            ? nocturne::i18n::tr("qm.beta.on_val", "ON (Use at your own risk)")
            : nocturne::i18n::tr("qm.beta.off_val", "Off (Greenlit Only)");
        if (beta_on) {
            labels[3] = "[BETA] Turbo / Fast-Forward (F3)";
            labels[4] = "[BETA] Turbo Speed Multiplier";
            labels[5] = "[BETA] " + nocturne::i18n::tr("launcher.settings.kdl_pad_modern", "Modernized Gamepad Layout");
            labels[6] = "Resume Game";
            labels[7] = "Save Memcard & Quit";
            vals[3] = turbo_toggle ? "On" : "Off";
            if (cfg.turbo_speed <= 0) vals[4] = "Max";
            else if (cfg.turbo_speed == 15) vals[4] = "1.5x";
            else { std::snprintf(buf, sizeof buf, "%dx", std::clamp(cfg.turbo_speed, 2, 4)); vals[4] = buf; }
            vals[5] = vex.kdl_pad_modern ? "Modern (A/Cross=Confirm)" : "Classic PS1";
            vals[6] = "F1 / Esc";
            vals[7] = "Exit";
        } else {
            labels[3] = "Resume Game";
            labels[4] = "Save Memcard & Quit";
            vals[3] = "F1 / Esc";
            vals[4] = "Exit";
        }
    } else {  // tab == 6: MODS (list or drill-in per-mod settings sub-screen)
        if (in_mod_cfg) {
            const auto &m = mods[static_cast<std::size_t>(mod_settings_idx)];
            const int nset = static_cast<int>(m.settings.size());
            for (int i = 0; i < L.row_count; ++i) {
                const int abs_row = L.scroll_offset + i;
                if (abs_row >= 0 && abs_row < nset) {
                    const auto &sd = m.settings[static_cast<std::size_t>(abs_row)];
                    labels[i] = sd.label;
                    vals[i] = "< " + mod_engine::format_mod_setting_value(sd) + " >";
                } else if (abs_row == nset) {
                    labels[i] = "Reset to Defaults";
                    vals[i] = "Restore";
                } else if (abs_row == nset + 1) {
                    labels[i] = "< Back to Mods List";
                    vals[i] = m.name;
                }
            }
        } else if (mods.empty()) {
            labels[0] = "No mods installed in games/koudelka/mods/";
            vals[0] = "Use Mod Studio";
        } else {
            for (int i = 0; i < L.row_count; ++i) {
                const int abs_row = L.scroll_offset + i;
                if (abs_row >= 0 && abs_row < static_cast<int>(mods.size())) {
                    const auto &m = mods[static_cast<std::size_t>(abs_row)];
                    labels[i] = std::to_string(abs_row + 1) + ". " + m.name + " v" + m.version;
                    if (!m.settings.empty()) {
                        vals[i] = std::string(m.enabled ? "ON" : "OFF") + "  •  Settings [->]";
                    } else {
                        vals[i] = (m.enabled ? "ON  •  " : "OFF  •  ") +
                                  std::to_string(m.patch_count) + "P / " + std::to_string(m.script_count) + "L";
                    }
                }
            }
        }
    }

    for (int i = 0; i < L.row_count; ++i) {
        const UiRect &rr = L.rows[i];
        const int abs_row = L.scroll_offset + i;
        const bool sel = (abs_row == cursor);
        const bool hov = (i == hover_row);
        const bool cap = (tab == 3 && capturing_key_row == abs_row);
        if (cap) {
            surf.fill_rounded_rect(rr.x, rr.y, rr.w, rr.h, 7.0f, rgba(132, 82, 28, 235));
            surf.stroke_rounded_rect(rr.x, rr.y, rr.w, rr.h, 7.0f, 1.5f, rgba(255, 224, 130, 250));
        } else if (sel) {
            surf.fill_rounded_rect(rr.x, rr.y, rr.w, rr.h, 7.0f, rgba(96, 34, 50, 220));
            surf.stroke_rounded_rect(rr.x, rr.y, rr.w, rr.h, 7.0f, 1.25f, rgba(226, 182, 108, 235));
        } else if (hov) {
            surf.fill_rounded_rect(rr.x, rr.y, rr.w, rr.h, 7.0f, rgba(52, 34, 46, 180));
            surf.stroke_rounded_rect(rr.x, rr.y, rr.w, rr.h, 7.0f, 1.0f, rgba(165, 130, 82, 150));
        } else {
            surf.fill_rounded_rect(rr.x, rr.y, rr.w, rr.h, 7.0f, rgba(24, 18, 30, 140));
        }

        if (tab == 4 && abs_row >= 0 && abs_row < static_cast<int>(trophies.entries().size())) {
            const auto &e = trophies.entries()[static_cast<std::size_t>(abs_row)];
            const bool masked = e.secret && !e.unlocked;
            std::uint32_t gl = 0, gr = 0, bd = 0, ac = 0;
            achievements::catalog_theme_colors(e.tier, cfg.toast_theme, gl, gr, bd, ac);
            draw_tier_medallion(surf, static_cast<float>(rr.x + 22), static_cast<float>(rr.y + rr.h / 2),
                                12.0f, static_cast<int>(e.tier), gl, gr, bd, ac, e.unlocked, masked);
            const auto vm = measure_text(FontStyle::Sans, 12, true, vals[i]);
            const int title_max_w = std::max(120, rr.w - 64 - vm.width);
            draw_text(surf, rr.x + 42, rr.y + 4, FontStyle::Sans, 13, sel || e.unlocked,
                      fit_text_px(FontStyle::Sans, 13, sel || e.unlocked, labels[i], title_max_w),
                      e.unlocked ? rgba(255, 236, 182) : (sel ? rgba(240, 234, 246) : rgba(196, 190, 208)));
            const std::string desc = masked ? "Continue exploring Nemeton Monastery to reveal this secret." : e.description;
            draw_text(surf, rr.x + 42, rr.y + 20, FontStyle::Sans, 10, false,
                      fit_text_px(FontStyle::Sans, 10, false, desc, title_max_w),
                      rgba(154, 148, 170));
            draw_text(surf, rr.x + rr.w - 14 - vm.width, rr.y + (rr.h - 15) / 2, FontStyle::Sans, 12, true,
                      vals[i], e.unlocked ? ac : rgba(162, 156, 178));
            continue;
        }

        const int ty = rr.y + (rr.h - 17) / 2;
        draw_text(surf, rr.x + 14, ty, FontStyle::Sans, 14, sel || cap,
                  labels[i], (sel || cap) ? rgba(255, 240, 205) : rgba(218, 214, 224));

        if (psx_row_is_stepper(tab, abs_row, beta_on)) {
            const UiRect &lb = L.left_btn[i];
            const UiRect &rb = L.right_btn[i];
            const auto btn_bg = sel ? rgba(62, 24, 36, 230) : rgba(36, 26, 44, 210);
            const auto btn_bd = sel ? rgba(226, 182, 108, 220) : rgba(130, 108, 76, 150);
            surf.fill_rounded_rect(lb.x, lb.y, lb.w, lb.h, 5.0f, btn_bg);
            surf.stroke_rounded_rect(lb.x, lb.y, lb.w, lb.h, 5.0f, 1.0f, btn_bd);
            surf.fill_rounded_rect(rb.x, rb.y, rb.w, rb.h, 5.0f, btn_bg);
            surf.stroke_rounded_rect(rb.x, rb.y, rb.w, rb.h, 5.0f, 1.0f, btn_bd);
            draw_text(surf, lb.x + 12, lb.y + (lb.h - 16) / 2, FontStyle::Sans, 14, true, "<", rgba(240, 205, 130));
            draw_text(surf, rb.x + 12, rb.y + (rb.h - 16) / 2, FontStyle::Sans, 14, true, ">", rgba(240, 205, 130));

            const int mid_x = lb.x + lb.w;
            const int mid_w = rb.x - mid_x;
            const auto vm = measure_text(FontStyle::Sans, 13, true, vals[i]);
            draw_text(surf, mid_x + (mid_w - vm.width) / 2, ty, FontStyle::Sans, 13, true,
                      vals[i], sel ? rgba(248, 212, 132) : rgba(190, 182, 200));
        } else {
            const auto vm = measure_text(FontStyle::Sans, 13, true, vals[i]);
            draw_text(surf, rr.x + rr.w - 16 - vm.width, ty, FontStyle::Sans, 13, true,
                      vals[i], cap ? rgba(255, 245, 200) : (sel ? rgba(248, 212, 132) : rgba(175, 165, 186)));
        }
    }

    // Subtle scroll bar for Controls & Trophies tabs
    if (psx_tab_is_scrollable(tab) && L.total_rows > L.row_count && L.row_count > 0) {
        const int sb_x = mx + mw - 12;
        const int sb_y0 = L.rows[0].y;
        const int sb_y1 = L.rows[L.row_count - 1].y + L.rows[L.row_count - 1].h;
        const int sb_h = std::max(24, sb_y1 - sb_y0);
        surf.fill_rounded_rect(sb_x, sb_y0, 5, sb_h, 2.5f, rgba(44, 34, 52, 180));
        const int thumb_h = std::max(24, (sb_h * L.row_count) / L.total_rows);
        const int max_s = std::max(1, L.total_rows - L.row_count);
        const int thumb_y = sb_y0 + ((sb_h - thumb_h) * L.scroll_offset) / max_s;
        surf.fill_rounded_rect(sb_x, thumb_y, 5, thumb_h, 2.5f, rgba(215, 174, 102, 220));
    }

    // Save-slot thumbnail + metadata preview card on SAVE STATES tab
    if (tab == 2 && L.preview_card.h >= 90) {
        const UiRect &pc = L.preview_card;
        surf.fill_rounded_rect(pc.x, pc.y, pc.w, pc.h, 8.0f, rgba(18, 13, 24, 215));
        surf.stroke_rounded_rect(pc.x, pc.y, pc.w, pc.h, 8.0f, 1.0f, rgba(155, 122, 74, 175));

        const int pad = 10;
        const int th_h = std::min(112, pc.h - pad * 2);
        const int th_w = std::min(160, (th_h * 160) / 112);
        const int th_x = pc.x + pad;
        const int th_y = pc.y + (pc.h - th_h) / 2;

        if (slot_prev.exists && !slot_prev.thumb_rgba.empty() && slot_prev.thumb_w > 0 && slot_prev.thumb_h > 0) {
            surf.blit_rgba_fit(th_x, th_y, th_w, th_h,
                               slot_prev.thumb_rgba.data(), slot_prev.thumb_w, slot_prev.thumb_h, 5.0f);
            surf.stroke_rounded_rect(th_x, th_y, th_w, th_h, 5.0f, 1.0f, rgba(210, 170, 98, 210));
        } else {
            surf.fill_rounded_rect(th_x, th_y, th_w, th_h, 5.0f, rgba(28, 22, 36, 220));
            surf.stroke_rounded_rect(th_x, th_y, th_w, th_h, 5.0f, 1.0f, rgba(105, 86, 66, 140));
            const std::string ph_txt = slot_prev.exists ? "No Preview" : "Empty Slot";
            const auto pm = measure_text(FontStyle::Sans, 12, false, ph_txt);
            draw_text(surf, th_x + (th_w - pm.width) / 2, th_y + (th_h - 15) / 2,
                      FontStyle::Sans, 12, false, ph_txt, rgba(140, 132, 152));
        }

        const int tx = th_x + th_w + 16;
        int ty = pc.y + 14;
        char hdr[96];
        std::snprintf(hdr, sizeof hdr, "Slot %d  •  %s",
                      cfg.save_slot, slot_prev.exists ? "Saved State" : "Empty");
        draw_text(surf, tx, ty, FontStyle::Serif, 16, true, hdr,
                  slot_prev.exists ? rgba(246, 214, 142) : rgba(168, 158, 180));
        ty += 24;
        if (slot_prev.exists) {
            const std::string area_line = !slot_prev.area.empty()
                ? slot_prev.area
                : (slot_prev.disc > 0 ? ("Nemeton Monastery (Disc " + std::to_string(slot_prev.disc) + ")")
                                      : "Koudelka Save State");
            draw_text(surf, tx, ty, FontStyle::Sans, 13, false, area_line, rgba(224, 216, 232));
            ty += 20;
            std::string detail;
            if (!slot_prev.timestamp.empty()) detail = slot_prev.timestamp;
            if (!slot_prev.size_text.empty()) {
                if (!detail.empty()) detail += "  •  ";
                detail += slot_prev.size_text;
            }
            if (!detail.empty()) {
                draw_text(surf, tx, ty, FontStyle::Sans, 12, false, detail, rgba(176, 166, 190));
                ty += 20;
            }
            draw_text(surf, tx, ty, FontStyle::Sans, 11, false,
                      "Ctrl+Num 0-9: Save  •  Shift+Num 0-9: Load  •  Left/Right: Switch Slot", rgba(145, 138, 162));
        } else {
            draw_text(surf, tx, ty, FontStyle::Sans, 13, false,
                      "Press Ctrl+Num 0-9 or click Save State above to capture this slot.", rgba(182, 174, 196));
            ty += 22;
            draw_text(surf, tx, ty, FontStyle::Sans, 11, false,
                      "Saves include a 160x112 preview shared with the Nocturne Launcher.", rgba(145, 138, 162));
        }
    }

    std::string footer = toast_msg;
    if (footer.empty()) {
        if (tab == 3 && capturing_key_row >= 0) {
            footer = "Listening for keyboard key...  •  Press Esc to cancel  •  Reserved keys (F1/F2/F11/Numpad 0-9) cannot be bound";
        } else if (tab == 3) {
            char fbuf[160];
            std::snprintf(fbuf, sizeof fbuf,
                          "Showing %d-%d of %d  •  Click or Enter to Rebind  •  Wheel / Arrows to Scroll  •  F1/Esc: Resume",
                          L.scroll_offset + 1, L.scroll_offset + L.row_count, L.total_rows);
            footer = fbuf;
        } else if (tab == 4) {
            char fbuf[180];
            std::snprintf(fbuf, sizeof fbuf,
                          "Trophies: %d/%d Unlocked  •  Showing %d-%d of %d  •  Wheel / Arrows to Scroll  •  F1/Esc: Resume",
                          trophies.unlocked_count(), trophies.total_count(),
                          L.scroll_offset + 1, L.scroll_offset + L.row_count, L.total_rows);
            footer = fbuf;
        } else {
            footer = "Click / Tap  •  Q/E or L1/R1: Tabs  •  Arrows/D-Pad: Adjust  •  F4: Photo Mode  •  F1/Esc: Resume";
        }
    }
    draw_text(surf, mx + 22, my + mh - 28, FontStyle::Sans, 11, !toast_msg.empty() || capturing_key_row >= 0,
              footer, (!toast_msg.empty() || capturing_key_row >= 0) ? rgba(248, 214, 128) : rgba(158, 150, 170));
}

const nocturne::build_stamp::HudBuildInfo &psx_hud_build_info() {
    static const nocturne::build_stamp::HudBuildInfo s_info = []() {
        (void)nocturne::build_stamp::embedded_marker();
        std::error_code ec;
        return nocturne::build_stamp::compute_hud_build_info(std::filesystem::current_path(ec));
    }();
    return s_info;
}

debug_hud::Snapshot build_psx_debug_hud_snapshot(
    int win_w, int win_h, double fps_smooth, double cpu_pct, double ram_mb, std::uint64_t total_frames,
    bool turbo_active, int turbo_mul, const keymap::Config &cfg, const PsxVideoExtras &vex,
    const psx::System &sys, const psx::Gpu &gpu, const psx::Mdec &mdec, const psx::Spu &spu,
    const ps2sound::SoundPipe &sound_pipe, const mod_engine::Engine &mod_eng, const coop::CoopSession &coop,
    SDL_GameController *controller, const debug_hud::FrameTimeHistory &hist) {
    debug_hud::Snapshot snap;
    const auto &binfo = psx_hud_build_info();
    snap.title = "Koudelka (PS1)";
    const int disc = std::clamp(sys.cdrom.active_disc(), 1, 4);
    const int disc_cnt = std::max(1, sys.cdrom.disc_count());
    const std::string ser = format_psx_disc_serial(sys.cdrom);
    char sub[220];
    std::snprintf(sub, sizeof(sub), "%s  •  Disc %d/%d  •  %s", ser.c_str(), disc, disc_cnt, binfo.compact_tag.c_str());
    snap.subtitle = sub;

    snap.turbo_active = turbo_active;
    if (turbo_active) {
        snap.turbo_badge = (turbo_mul == 15) ? "TURBO 1.5x" : ("TURBO " + std::to_string(turbo_mul) + "x");
    }

    const auto fstats = hist.compute_stats();
    const double cur_fps = fps_smooth > 0.1 ? fps_smooth : static_cast<double>(fstats.fps_avg);
    const double cur_ms = cur_fps > 0.1 ? (1000.0 / cur_fps) : static_cast<double>(fstats.avg_ms);

    // ---- LEFT 1: PERFORMANCE & TIMING ----
    {
        debug_hud::Section sec;
        sec.title = "PERFORMANCE & TIMING";
        char buf[128];

        std::snprintf(buf, sizeof(buf), "%.1f FPS  (1%% low %.0f)", cur_fps, fstats.count > 0 ? fstats.fps_1pct_low : cur_fps);
        const debug_hud::Tone fps_tone = turbo_active ? debug_hud::Tone::Accent
                                       : (cur_fps >= 55.0 ? debug_hud::Tone::Good
                                       : (cur_fps >= 30.0 ? debug_hud::Tone::Warn : debug_hud::Tone::Bad));
        sec.rows.push_back({"Frame Rate", buf, fps_tone});

        std::snprintf(buf, sizeof(buf), "%.2f ms  (avg %.1f / max %.1f)", cur_ms, fstats.avg_ms, fstats.max_ms);
        const debug_hud::Tone ms_tone = (cur_ms <= 18.5) ? debug_hud::Tone::Good
                                      : (cur_ms <= 34.0 ? debug_hud::Tone::Warn : debug_hud::Tone::Bad);
        sec.rows.push_back({"Frame Time", buf, ms_tone});

        std::snprintf(buf, sizeof(buf), "%.0f%% process  •  %.0f MB RAM", cpu_pct, ram_mb);
        sec.rows.push_back({"CPU / Memory", buf, cpu_pct > 85.0 ? debug_hud::Tone::Warn : debug_hud::Tone::Normal});

        std::snprintf(buf, sizeof(buf), "frame #%llu  •  R3000A 33.87 MHz", static_cast<unsigned long long>(total_frames));
        sec.rows.push_back({"Emulation", buf, debug_hud::Tone::Muted});
        const debug_hud::Tone b_tone = binfo.mismatch ? debug_hud::Tone::Bad
                                     : (binfo.is_dev ? debug_hud::Tone::Warn : debug_hud::Tone::Good);
        sec.rows.push_back({"Build / Files", binfo.full_value, b_tone});

        snap.left_sections.push_back(std::move(sec));
    }

    // ---- LEFT 2: PS1 CORE & AUDIO ----
    {
        debug_hud::Section sec;
        sec.title = "PS1 CORE & AUDIO";
        char buf[128];

        std::snprintf(buf, sizeof(buf), "%llu prims  •  %llu VRAM xfers",
                      static_cast<unsigned long long>(gpu.primitives_drawn),
                      static_cast<unsigned long long>(gpu.vram_uploads));
        sec.rows.push_back({"PS1 GPU", buf, debug_hud::Tone::Normal});

        if (gpu.pgxp_enabled) {
            const std::uint64_t total_pgxp = gpu.pgxp_hits + gpu.pgxp_misses;
            const double hit_pct = total_pgxp > 0 ? (100.0 * static_cast<double>(gpu.pgxp_hits) / static_cast<double>(total_pgxp)) : 100.0;
            const bool low_pgxp = (total_pgxp >= 100u && hit_pct < 95.0);
            std::snprintf(buf, sizeof(buf), "%.1f%% hit  (%llu / %llu)%s",
                          hit_pct, static_cast<unsigned long long>(gpu.pgxp_hits),
                          static_cast<unsigned long long>(total_pgxp),
                          low_pgxp ? "  [LOW!]" : "");
            sec.rows.push_back({"GTE PGXP", buf, low_pgxp ? debug_hud::Tone::Warn : debug_hud::Tone::Good});
        }

        static std::uint64_t s_last_mdec_blocks = 0;
        static int s_mdec_hold = 0;
        if (mdec.blocks_decoded != s_last_mdec_blocks || mdec.active_cmd != 0 || gpu.is_24bit) {
            s_last_mdec_blocks = mdec.blocks_decoded;
            s_mdec_hold = 20;
        } else if (s_mdec_hold > 0) {
            --s_mdec_hold;
        }
        const bool fmv_live = (s_mdec_hold > 0 || gpu.is_24bit);
        std::string fmv_tag = (gpu.fmv_upscale == 3) ? "FMV-2Pass"
                            : (gpu.fmv_upscale == 2) ? "FMV-Strong"
                            : (gpu.fmv_upscale == 1) ? "FMV-Std"
                            : (gpu.fsr_upscale ? "FSR" : "Native");
        if (gpu.fmv_upscale > 0 && gpu.fmv_split_pos > 0) {
            fmv_tag += "+SPLIT " + std::to_string(std::clamp(gpu.fmv_split_pos, 5, 95)) + "%";
        }
        if (fmv_live) {
            std::snprintf(buf, sizeof(buf), "ACTIVE  •  %llu blks  [%s]",
                          static_cast<unsigned long long>(mdec.blocks_decoded), fmv_tag.c_str());
            sec.rows.push_back({"MDEC Decoder", buf,
                                (gpu.fmv_upscale > 0 || gpu.fsr_upscale) ? debug_hud::Tone::Good : debug_hud::Tone::Accent});
        } else {
            std::snprintf(buf, sizeof(buf), "Idle  •  %llu blocks",
                          static_cast<unsigned long long>(mdec.blocks_decoded));
            sec.rows.push_back({"MDEC Decoder", buf, debug_hud::Tone::Muted});
        }

        int active_voices = 0;
        for (const auto &v : spu.voices) {
            if (v.phase != psx::Spu::EnvPhase::Off) ++active_voices;
        }
        const auto ps = sound_pipe.stats();
        std::snprintf(buf, sizeof(buf), "%02d/24 voices  •  %03.0f ms  •  %.2fx",
                      active_voices, std::clamp(sound_pipe.queued_ms(), 0.0, 999.0), sound_pipe.tempo());
        const debug_hud::Tone aud_tone = (sound_pipe.queued_ms() < 8.0 || sound_pipe.queued_ms() > 180.0)
                                       ? debug_hud::Tone::Warn : debug_hud::Tone::Good;
        sec.rows.push_back({"SPU1 / XA", buf, aud_tone});

        std::snprintf(buf, sizeof(buf), "dry %llu  •  drop %llu  •  CD %s",
                      static_cast<unsigned long long>(ps.dry),
                      static_cast<unsigned long long>(ps.dropped),
                      sys.cdrom.fast_loading() ? "16x Smart" : "1x/2x");
        sec.rows.push_back({"Audio / CD", buf, (ps.dry > 0 || ps.dropped > 0) ? debug_hud::Tone::Warn : debug_hud::Tone::Muted});

        snap.left_sections.push_back(std::move(sec));
    }

    // ---- RIGHT 1: RENDERER & VISUALS ----
    {
        debug_hud::Section sec;
        sec.title = "RENDERER & VISUALS";
        char buf[160];

        sec.rows.push_back({"Backend",
                            gpu.is_hw_renderer_active() ? "Direct3D 11 (Hardware GPU)" : "Software (CPU Rasterizer)",
                            gpu.is_hw_renderer_active() ? debug_hud::Tone::Accent : debug_hud::Tone::Normal});

        std::snprintf(buf, sizeof(buf), "Win %dx%d  •  PS1 %dx%d (%dx)",
                      win_w, win_h, 320 * gpu.scale, 240 * gpu.scale, gpu.scale);
        sec.rows.push_back({"Resolution", buf, debug_hud::Tone::Normal});

        std::snprintf(buf, sizeof(buf), "%s  •  VSync %s  •  %s",
                      kPsxAspectLabels[std::clamp(vex.aspect_mode, 0, 6)],
                      gpu.vsync ? "ON" : "OFF",
                      gpu.is_hdr_active()
                          ? "scRGB HDR"
                          : (gpu.is_24bit ? "24-bit FMV" : (gpu.disable_dithering ? "24-bit Smooth" : "15-bit Bayer")));
        sec.rows.push_back({"Display", buf, gpu.is_hdr_active() ? debug_hud::Tone::Good : debug_hud::Tone::Muted});

        std::string fx;
        if (gpu.pgxp_enabled) fx += "PGXP ";
        if (gpu.fmv_upscale == 3) fx += "FMV-2Pass";
        else if (gpu.fmv_upscale == 2) fx += "FMV-Strong";
        else if (gpu.fmv_upscale == 1) fx += "FMV-Std";
        if (gpu.fmv_upscale > 0) {
            if (gpu.fmv_split_pos > 0) fx += "+SPLIT(" + std::to_string(std::clamp(gpu.fmv_split_pos, 5, 95)) + "%)";
            fx += " ";
        }
        if (gpu.fsr_upscale) fx += "FSR ";
        if (gpu.cas_sharpening) fx += "CAS ";
        if (gpu.fxaa) fx += "FXAA ";
        if (vex.bloom > 0) fx += "Bloom ";
        if (cfg.scanlines > 0) fx += "Scanlines";
        if (fx.empty()) fx = "Stock Clean";
        sec.rows.push_back({"Post-FX", fx, debug_hud::Tone::Muted});

        snap.right_sections.push_back(std::move(sec));
    }

    // ---- RIGHT 2: SESSION, MODS & CO-OP ----
    {
        debug_hud::Section sec;
        sec.title = "SESSION, MODS & CO-OP";
        char buf[160];

        const std::size_t mod_cnt = mod_eng.active_mod_names().size();
        std::snprintf(buf, sizeof(buf), "%zu loaded%s", mod_cnt, mod_eng.dev_mode() ? "  (MOD-DEV: Shift+F10)" : "");
        sec.rows.push_back({"Gameplay Mods", buf, mod_cnt > 0 ? debug_hud::Tone::Accent : debug_hud::Tone::Muted});

        std::string pad_str = "Keyboard";
        if (controller) {
            const char *cname = SDL_GameControllerName(controller);
            pad_str = (cname && cname[0]) ? std::string(cname) : std::string("Gamepad");
        }
        sec.rows.push_back({"Input", pad_str, debug_hud::Tone::Normal});

        if (coop.active()) {
            const std::uint32_t rtt = coop.max_peer_rtt_ms();
            std::snprintf(buf, sizeof(buf), "%s  •  %s  •  RTT %u ms",
                          coop.has_authority() ? "AUTHORITY" : "SPECTATING",
                          coop.authority_owner_name().c_str(), rtt);
            const debug_hud::Tone ct = rtt > 140 ? debug_hud::Tone::Bad
                                     : (rtt > 80 ? debug_hud::Tone::Warn : debug_hud::Tone::Good);
            sec.rows.push_back({"Co-op Status", buf, ct});
            if (!coop.kdl_turn_diag().empty()) {
                sec.rows.push_back({"Turn Diag", coop.kdl_turn_diag(), debug_hud::Tone::Accent});
            }
        } else {
            sec.rows.push_back({"Co-op", "Solo Offline", debug_hud::Tone::Muted});
        }

        snap.right_sections.push_back(std::move(sec));
    }

    // ---- RIGHT 3: LIVE GAME / VRAM STATE ----
    {
        debug_hud::Section sec;
        sec.title = "LIVE GAME STATE";
        char buf[128];
        std::snprintf(buf, sizeof(buf), "VRAM (%03d,%03d)  •  Disp %s",
                      gpu.disp_vram_x, gpu.disp_vram_y, gpu.display_disabled ? "BLANK" : "ACTIVE");
        sec.rows.push_back({"Display Window", buf, debug_hud::Tone::Normal});
        std::snprintf(buf, sizeof(buf), "Disc %d/%d  •  Lid %s",
                      disc, disc_cnt, sys.cdrom.lid_open() ? "OPEN" : "CLOSED");
        sec.rows.push_back({"Disc Tray", buf, sys.cdrom.lid_open() ? debug_hud::Tone::Warn : debug_hud::Tone::Good});
        snap.right_sections.push_back(std::move(sec));
    }

    return snap;
}

void draw_hud_and_toast(ui_draw::Surface &surf, bool show_hud, double fps, bool turbo, int turbo_mul,
                        int active_disc, int scale, const std::string &toast_msg, double toast_until, double now,
                        const std::string &coop_diag) {
    using namespace ui_draw;
    if (show_hud || turbo) {
        const auto &binfo = psx_hud_build_info();
        char hud[320];
        if (turbo) {
            const std::string tlabel = (turbo_mul == 15) ? "1.5x" : (std::to_string(turbo_mul) + "x");
            std::snprintf(hud, sizeof(hud), ">> TURBO %s  •  %.1f FPS  •  DISC %d  •  %dx  •  %s",
                          tlabel.c_str(), fps, active_disc, scale, binfo.compact_tag.c_str());
        } else if (!coop_diag.empty()) {
            std::snprintf(hud, sizeof(hud), "%.1f FPS  •  %s  •  %s", fps, coop_diag.c_str(), binfo.compact_tag.c_str());
        } else {
            std::snprintf(hud, sizeof(hud), "%.1f FPS (%.2f ms)  •  DISC %d/4  •  %dx  •  %s",
                          fps, fps > 0.1 ? (1000.0 / fps) : 0.0, active_disc, scale, binfo.compact_tag.c_str());
        }
        const std::uint32_t pill_bdr = binfo.mismatch ? rgba(235, 86, 86, 235)
                                     : (turbo || binfo.is_dev ? rgba(235, 185, 85, 235) : rgba(165, 130, 80, 190));
        draw_pill(surf, 12, 10, 24, FontStyle::Sans, 12, true, hud,
                  rgba(16, 12, 20, 215),
                  pill_bdr,
                  turbo ? rgba(255, 225, 140) : rgba(235, 225, 210));
    }

    if (!toast_msg.empty() && now < toast_until) {
        const auto tm = measure_text(FontStyle::Sans, 13, true, toast_msg);
        const int pw = tm.width + 28;
        const int px = std::max(12, surf.width - pw - 14);
        draw_pill(surf, px, 10, 26, FontStyle::Sans, 13, true, toast_msg,
                  rgba(26, 18, 28, 235), rgba(215, 175, 95, 235), rgba(250, 230, 180));
    }
}

void draw_photo_mode_bar(ui_draw::Surface &surf, float zoom, float roll_deg,
                         float pan_x, float pan_y, bool frozen, bool hud_hidden) {
    using namespace ui_draw;
    const int sw = surf.width;
    const int sh = surf.height;
    const float sc = std::clamp(static_cast<float>(sh) / 720.0f, 0.80f, 1.45f);
    const auto spx = [&](float base, int lo = 1) -> int {
        return std::max(lo, static_cast<int>(base * sc + 0.5f));
    };

    const int bar_w = std::clamp(sw * 90 / 100, std::min(sw - 16, 540), 1140);
    const int bar_h = spx(60.0f, 46);
    const int bx = std::max(8, (sw - bar_w) / 2);
    const int by = std::max(8, sh - bar_h - spx(14.0f, 10));

    surf.fill_gradient_rounded_rect(bx, by, bar_w, bar_h, 10.0f, rgba(24, 17, 28, 236), rgba(14, 10, 18, 240));
    surf.stroke_rounded_rect(bx, by, bar_w, bar_h, 10.0f, 1.4f, rgba(196, 154, 88, 230));

    char stat_buf[256];
    std::snprintf(stat_buf, sizeof stat_buf,
                  "PHOTO MODE  •  %s  •  2D HUD: %s  •  Zoom: %.2fx  •  Tilt: %+.1f deg  •  Pan: (%+.2f, %+.2f)",
                  frozen ? "FROZEN" : "LIVE",
                  hud_hidden ? "HIDDEN" : "SHOWN",
                  static_cast<double>(zoom),
                  static_cast<double>(roll_deg),
                  static_cast<double>(pan_x),
                  static_cast<double>(pan_y));

    const int top_px = spx(13.0f, 10);
    const int bot_px = spx(11.0f, 9);
    const int pad_x = spx(16.0f, 10);
    const std::string line1 = fit_text_px(FontStyle::Sans, top_px, true, stat_buf, bar_w - pad_x * 2);
    const std::string line2 = fit_text_px(
        FontStyle::Sans, bot_px, false,
        "WASD/Drag/L-Stick: Pan  •  Wheel/L2-R2: Zoom  •  Q-E/R-Drag/R-Stick: Tilt  •  Space/R1: +1 Frame  •  P/Start: Live  •  Tab/Sq: HUD  •  R/L3: Reset  •  H/Tri: Bar  •  F12/Cross: Capture  •  F4/Circle: Exit",
        bar_w - pad_x * 2);

    draw_text(surf, bx + pad_x, by + spx(9.0f, 6), FontStyle::Sans, top_px, true, line1, rgba(245, 222, 165));
    draw_text(surf, bx + pad_x, by + spx(33.0f, 24), FontStyle::Sans, bot_px, false, line2, rgba(188, 180, 200));
}

void update_pad_from_inputs(psx::PadState &pad, const keymap::Config &cfg,
                            const std::uint8_t *kb, SDL_GameController *ctrl, bool &f1_combo_latch,
                            bool modern_pad) {
    std::uint16_t pressed = 0;

    auto action_held = [&](keymap::Action act) -> bool {
        const bool alt_held = (kb[SDL_SCANCODE_LALT] || kb[SDL_SCANCODE_RALT]);
        for (int code : cfg.inputs[act]) {
            if (code == SDL_SCANCODE_RETURN && alt_held) continue;
            if (code >= 0 && code < SDL_NUM_SCANCODES && kb[code]) return true;
        }
        return false;
    };

    if (action_held(keymap::DpadUp) || action_held(keymap::LeftUp)) pressed |= psx::kPadUp;
    if (action_held(keymap::DpadDown) || action_held(keymap::LeftDown)) pressed |= psx::kPadDown;
    if (action_held(keymap::DpadLeft) || action_held(keymap::LeftLeft)) pressed |= psx::kPadLeft;
    if (action_held(keymap::DpadRight) || action_held(keymap::LeftRight)) pressed |= psx::kPadRight;
    if (action_held(keymap::Cross)) pressed |= psx::kPadCross;
    if (action_held(keymap::Circle)) pressed |= psx::kPadCircle;
    if (action_held(keymap::Square)) pressed |= psx::kPadSquare;
    if (action_held(keymap::Triangle)) pressed |= psx::kPadTriangle;
    if (action_held(keymap::L1)) pressed |= psx::kPadL1;
    if (action_held(keymap::R1)) pressed |= psx::kPadR1;
    if (action_held(keymap::L2)) pressed |= psx::kPadL2;
    if (action_held(keymap::R2)) pressed |= psx::kPadR2;
    if (action_held(keymap::L3)) pressed |= psx::kPadL3;
    if (action_held(keymap::R3)) pressed |= psx::kPadR3;
    if (action_held(keymap::Start)) pressed |= psx::kPadStart;
    if (action_held(keymap::Select)) pressed |= psx::kPadSelect;

    if (ctrl) {
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_UP)) pressed |= psx::kPadUp;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_DOWN)) pressed |= psx::kPadDown;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_LEFT)) pressed |= psx::kPadLeft;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_DPAD_RIGHT)) pressed |= psx::kPadRight;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_A)) pressed |= (modern_pad ? psx::kPadCircle : psx::kPadCross);
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_B)) pressed |= (modern_pad ? psx::kPadCross : psx::kPadCircle);
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_X)) pressed |= psx::kPadSquare;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_Y)) pressed |= psx::kPadTriangle;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) pressed |= psx::kPadL1;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) pressed |= psx::kPadR1;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_LEFTSTICK)) pressed |= psx::kPadL3;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_RIGHTSTICK)) pressed |= psx::kPadR3;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_START)) pressed |= psx::kPadStart;
        if (SDL_GameControllerGetButton(ctrl, SDL_CONTROLLER_BUTTON_BACK)) pressed |= psx::kPadSelect;
        if (SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_TRIGGERLEFT) > 8000) pressed |= psx::kPadL2;
        if (SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) > 8000) pressed |= psx::kPadR2;

        const Sint16 lx = SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_LEFTX);
        const Sint16 ly = SDL_GameControllerGetAxis(ctrl, SDL_CONTROLLER_AXIS_LEFTY);
        if (ly < -12000) pressed |= psx::kPadUp;
        if (ly >  12000) pressed |= psx::kPadDown;
        if (lx < -12000) pressed |= psx::kPadLeft;
        if (lx >  12000) pressed |= psx::kPadRight;
    }

    g_psx_raw_pad_mask = pressed;
    const bool combo = nocturne::hotkeys::pad_chord_active(pressed, g_psx_hotkeys.menu_pad);
    f1_combo_latch = combo;

    // Swallow active menu/hotkey chords so Start+Select (or any custom chord) NEVER leaks
    // to Koudelka and triggers its built-in PS1 soft-reset.
    if (combo) {
        g_psx_block_pad_until_release = true;
        pressed &= static_cast<std::uint16_t>(~g_psx_hotkeys.menu_pad);
    }
    if (nocturne::hotkeys::pad_chord_active(pressed, g_psx_hotkeys.ffw_toggle_pad)) {
        pressed &= static_cast<std::uint16_t>(~g_psx_hotkeys.ffw_toggle_pad);
    }
    if (nocturne::hotkeys::pad_chord_active(pressed, g_psx_hotkeys.ffw_hold_pad)) {
        pressed &= static_cast<std::uint16_t>(~g_psx_hotkeys.ffw_hold_pad);
    }
    if (g_psx_block_pad_until_release) {
        if (pressed == 0u) g_psx_block_pad_until_release = false;
        pressed = 0u;
    }

    // PS1 controller buttons are active-low (0 = pressed, 1 = released)
    pad.buttons = static_cast<std::uint16_t>(~pressed);
}


}  // namespace psx_host
