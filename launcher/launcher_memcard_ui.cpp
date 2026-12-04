#include "launcher_internal.hpp"
#include "nfg_memcard_suite.hpp"

#ifdef _WIN32
#include <commdlg.h>
#include <shlobj.h>

namespace launcher {

namespace {

std::filesystem::path pick_open_file(HWND owner, const wchar_t *filter, const wchar_t *title) {
    wchar_t buf[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrTitle = title;
    ofn.lpstrFile = buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&ofn) && buf[0] != L'\0') return std::filesystem::path(buf);
    return {};
}

std::filesystem::path pick_save_file(HWND owner, const wchar_t *filter, const wchar_t *def_ext,
                                     const std::wstring &def_name, const wchar_t *title) {
    wchar_t buf[MAX_PATH] = L"";
    std::wcsncpy(buf, def_name.c_str(), MAX_PATH - 1);
    buf[MAX_PATH - 1] = L'\0';
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrDefExt = def_ext;
    ofn.lpstrTitle = title;
    ofn.lpstrFile = buf;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetSaveFileNameW(&ofn) && buf[0] != L'\0') return std::filesystem::path(buf);
    return {};
}

std::filesystem::path pick_folder_dialog(HWND owner, const wchar_t *title) {
    BROWSEINFOW bi{};
    bi.hwndOwner = owner;
    bi.lpszTitle = title;
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    PIDLIST_ABSOLUTE pidl = SHBrowseForFolderW(&bi);
    if (!pidl) return {};
    wchar_t path[MAX_PATH] = L"";
    std::filesystem::path out;
    if (SHGetPathFromIDListW(pidl, path)) out = std::filesystem::path(path);
    CoTaskMemFree(pidl);
    return out;
}

std::wstring utf8_to_wide_mc(const std::string &s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

}  // namespace

void LauncherApp::refresh_memcard_cache() {
    mc_cached_game_ = active_game_;
    mc_cache_dirty_ = false;
    if (active_game_ == GameId::Koudelka) {
        mc_ps1_summary_ = nfg::memcard::inspect_ps1_card(state_.paths.memcard_path);
    } else {
        mc_ps2_summary_ = nfg::memcard::inspect_ps2_card(state_.paths.memcard_path);
    }
}

void LauncherApp::run_memcard_async(std::function<bool(const nfg::memcard::ProgressFn &, std::string *)> task) {
    {
        std::lock_guard<std::mutex> lk(mc_mu_);
        if (mc_busy_) return;
        mc_busy_ = true;
        mc_progress_ = 0.05f;
        mc_stage_ = nocturne::i18n::tr("launcher.mc.working", "Working...");
        mc_has_result_ = false;
    }
    if (mc_thread_.joinable()) mc_thread_.join();
    mc_thread_ = std::thread([this, fn = std::move(task)]() {
        std::string msg;
        const bool ok = fn(
            [this](float p, const std::string &step) {
                std::lock_guard<std::mutex> lk(mc_mu_);
                mc_progress_ = std::clamp(p, 0.0f, 1.0f);
                mc_stage_ = step;
            },
            &msg);
        {
            std::lock_guard<std::mutex> lk(mc_mu_);
            mc_busy_ = false;
            mc_progress_ = ok ? 1.0f : 0.0f;
            mc_has_result_ = true;
            mc_result_ok_ = ok;
            mc_result_msg_ = msg;
            mc_cache_dirty_ = true;
        }
    });
}

void LauncherApp::render_memcard_manager(ID2D1RenderTarget *rt, D2D1_RECT_F view, const Palette &pal) {
    // Poll async completion
    {
        std::lock_guard<std::mutex> lk(mc_mu_);
        if (mc_has_result_) {
            mc_has_result_ = false;
            show_toast(mc_result_msg_);
            if (mc_result_ok_) load_save_slots(state_);
        }
    }
    if (mc_cache_dirty_ || mc_cached_game_ != active_game_) {
        refresh_memcard_cache();
    }

    const bool is_ps1 = (active_game_ == GameId::Koudelka);
    const float x = view.left;
    const float w = view.right - view.left;
    float cy = view.top;

    // Experimental / Beta notice banner (Rule 13)
    {
        const D2D1_RECT_F br{x, cy, x + w, cy + 28.0f};
        if (ID2D1SolidColorBrush *bg = solid_brush(rt, col_rgba(92, 48, 12, 0.72f))) {
            rt->FillRoundedRectangle(D2D1::RoundedRect(br, 6.0f, 6.0f), bg);
        }
        if (ID2D1SolidColorBrush *bd = solid_brush(rt, col_rgba(245, 190, 82, 0.75f))) {
            rt->DrawRoundedRectangle(D2D1::RoundedRect(br, 6.0f, 6.0f), bd, 1.0f);
        }
        draw_text(rt, nocturne::i18n::tr("launcher.beta.banner",
                      "Experimental / Beta — Use at your own risk"),
                  fmt_small_, D2D1::RectF(br.left + 12, br.top, br.right - 12, br.bottom),
                  col_rgba(255, 232, 168), DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        cy += 36.0f;
    }

    bool busy_now = false;
    float prog_now = 0.0f;
    std::string stage_now;
    {
        std::lock_guard<std::mutex> lk(mc_mu_);
        busy_now = mc_busy_;
        prog_now = mc_progress_;
        stage_now = mc_stage_;
    }

    // 1. Summary & Free Space Header Card
    const float hdr_h = busy_now ? 116.0f : 86.0f;
    const D2D1_RECT_F hdr_r{x, cy, x + w, cy + hdr_h};
    const D2D1_ROUNDED_RECT hdr_rr = D2D1::RoundedRect(hdr_r, 10.0f, 10.0f);
    fill_hgrad_rounded(rt, hdr_rr, with_a(pal.card_bg, 0.94f), with_a(pal.bg_bot, 0.90f));
    if (ID2D1SolidColorBrush *bd = solid_brush(rt, with_a(pal.border_hi, 0.55f))) {
        rt->DrawRoundedRectangle(hdr_rr, bd, 1.0f);
    }

    std::string card_title;
    std::string card_sub;
    float fill_frac = 0.0f;
    if (is_ps1) {
        card_title = nocturne::i18n::tr("launcher.mc.ps1_header", "PS1 Memory Card (memcard.mcr — 128 KB, 15 Blocks)");
        if (!mc_ps1_summary_.exists) {
            card_sub = nocturne::i18n::tr("launcher.mc.not_created_yet", "No memory card created yet — launch the game or import a card/save below.");
        } else if (!mc_ps1_summary_.valid) {
            card_sub = mc_ps1_summary_.error;
        } else {
            card_sub = nocturne::i18n::tr_fmt("launcher.mc.ps1_usage",
                "{0} / 15 Blocks Used  •  {1} Free  •  100% DuckStation & RetroArch Compatible",
                {std::to_string(mc_ps1_summary_.used_blocks), std::to_string(mc_ps1_summary_.free_blocks)});
            fill_frac = static_cast<float>(mc_ps1_summary_.used_blocks) / 15.0f;
        }
    } else {
        card_title = nocturne::i18n::tr("launcher.mc.ps2_header", "PS2 Memory Card (memcard.ps2 — 8 MB ECC-Protected)");
        if (!mc_ps2_summary_.exists) {
            card_sub = nocturne::i18n::tr("launcher.mc.not_created_yet", "No memory card created yet — launch the game or import a card/save below.");
        } else if (!mc_ps2_summary_.valid) {
            card_sub = mc_ps2_summary_.error;
        } else {
            card_sub = nocturne::i18n::tr_fmt("launcher.mc.ps2_usage",
                "{0} KB / {1} KB Used  •  {2} KB Free  •  ECC Valid  •  100% PCSX2 Compatible",
                {std::to_string(mc_ps2_summary_.used_kb), std::to_string(mc_ps2_summary_.total_kb),
                 std::to_string(mc_ps2_summary_.free_kb)});
            fill_frac = mc_ps2_summary_.total_kb > 0
                ? static_cast<float>(mc_ps2_summary_.used_kb) / static_cast<float>(mc_ps2_summary_.total_kb)
                : 0.0f;
        }
    }

    draw_text(rt, card_title, fmt_card_title_, D2D1::RectF(x + 16, cy + 10, x + w - 16, cy + 32), pal.accent);
    draw_text(rt, card_sub, fmt_small_, D2D1::RectF(x + 16, cy + 33, x + w - 16, cy + 52), pal.text_dim);

    // Usage meter bar
    const D2D1_RECT_F bar_bg{x + 16, cy + 58, x + w - 16, cy + 70};
    if (ID2D1SolidColorBrush *bb = solid_brush(rt, col_rgba(14, 12, 22, 0.90f))) {
        rt->FillRoundedRectangle(D2D1::RoundedRect(bar_bg, 5, 5), bb);
    }
    const float fw = std::max(0.0f, (bar_bg.right - bar_bg.left) * std::clamp(fill_frac, 0.0f, 1.0f));
    if (fw > 2.0f) {
        fill_hgrad_rounded(rt, D2D1::RoundedRect(D2D1::RectF(bar_bg.left, bar_bg.top, bar_bg.left + fw, bar_bg.bottom), 5, 5),
                           pal.accent_crimson, pal.accent);
    }

    // Live progress bar when async operation is active (Rule 14)
    if (busy_now) {
        const D2D1_RECT_F pbg{x + 16, cy + 82, x + w - 16, cy + 94};
        if (ID2D1SolidColorBrush *pb = solid_brush(rt, col_rgba(18, 16, 28, 0.95f))) {
            rt->FillRoundedRectangle(D2D1::RoundedRect(pbg, 4, 4), pb);
        }
        const float pw = (pbg.right - pbg.left) * std::clamp(prog_now, 0.05f, 1.0f);
        fill_hgrad_rounded(rt, D2D1::RoundedRect(D2D1::RectF(pbg.left, pbg.top, pbg.left + pw, pbg.bottom), 4, 4),
                           col_rgba(52, 168, 132), pal.accent);
        draw_text(rt, stage_now, fmt_small_, D2D1::RectF(x + 16, cy + 96, x + w - 16, cy + 112), pal.accent);
    }

    cy += hdr_h + 12.0f;

    // 2. Action Toolbar (Import / Export / Convert)
    const float btn_h = 34.0f;
    const float gap = 10.0f;
    if (is_ps1) {
        const float bw = (w - gap * 2.0f) / 3.0f;
        const D2D1_RECT_F b1{x, cy, x + bw, cy + btn_h};
        const D2D1_RECT_F b2{b1.right + gap, cy, b1.right + gap + bw, cy + btn_h};
        const D2D1_RECT_F b3{b2.right + gap, cy, x + w, cy + btn_h};

        draw_button(rt, "mc_ps1_imp_card", b1,
                    nocturne::i18n::tr("launcher.mc.ps1_imp_card", "Import Card (.mcr / .mcd / .srm / .gme)"),
                    with_a(pal.accent, 0.20f), pal.border_hi, pal.text, false, [this, busy_now]() {
                        if (busy_now) return;
                        const auto src = pick_open_file(hwnd_,
                            L"PS1 Memory Cards (*.mcr;*.mcd;*.srm;*.gme)\0*.mcr;*.mcd;*.srm;*.gme\0All Files (*.*)\0*.*\0",
                            L"Import PS1 Memory Card");
                        if (src.empty()) return;
                        const auto dst = state_.paths.memcard_path;
                        const auto bak = state_.paths.backups_dir;
                        run_memcard_async([src, dst, bak](const nfg::memcard::ProgressFn &p, std::string *m) {
                            return nfg::memcard::import_ps1_full_card(src, dst, bak, p, m);
                        });
                    });
        register_tooltip(b1, nocturne::i18n::tr("launcher.tooltip.mc_ps1_imp_card",
            "Replace Koudelka's memcard.mcr with a DuckStation/RetroArch (.mcr/.mcd/.srm) or DexDrive (.gme) card. Auto-backs up first."));

        draw_button(rt, "mc_ps1_exp_card", b2,
                    nocturne::i18n::tr("launcher.mc.ps1_exp_card", "Export Card (.mcr / .mcd / .srm / .gme)"),
                    pal.card_bg, pal.border, pal.text, false, [this, busy_now]() {
                        if (busy_now) return;
                        const auto dst = pick_save_file(hwnd_,
                            L"Raw PS1 Card (*.mcr)\0*.mcr\0DuckStation Card (*.mcd)\0*.mcd\0RetroArch Save (*.srm)\0*.srm\0DexDrive Card (*.gme)\0*.gme\0",
                            L"mcr", L"koudelka_memcard.mcr", L"Export PS1 Memory Card");
                        if (dst.empty()) return;
                        const auto src = state_.paths.memcard_path;
                        run_memcard_async([src, dst](const nfg::memcard::ProgressFn &p, std::string *m) {
                            return nfg::memcard::export_ps1_full_card(src, dst, p, m);
                        });
                    });
        register_tooltip(b2, nocturne::i18n::tr("launcher.tooltip.mc_ps1_exp_card",
            "Export Koudelka's memcard.mcr directly for DuckStation (.mcd/.mcr), RetroArch (.srm), or DexDrive (.gme)."));

        draw_button(rt, "mc_ps1_imp_mcs", b3,
                    nocturne::i18n::tr("launcher.mc.ps1_imp_mcs", "Import Single Save (.mcs)"),
                    with_a(pal.accent_crimson, 0.42f), pal.border_hi, pal.text, false, [this, busy_now]() {
                        if (busy_now) return;
                        const auto src = pick_open_file(hwnd_,
                            L"PS1 Single Save (*.mcs)\0*.mcs\0All Files (*.*)\0*.*\0",
                            L"Import PS1 .mcs Single Save");
                        if (src.empty()) return;
                        const auto dst = state_.paths.memcard_path;
                        const auto bak = state_.paths.backups_dir;
                        run_memcard_async([src, dst, bak](const nfg::memcard::ProgressFn &p, std::string *m) {
                            return nfg::memcard::import_ps1_mcs(src, dst, bak, p, m);
                        });
                    });
        register_tooltip(b3, nocturne::i18n::tr("launcher.tooltip.mc_ps1_imp_mcs",
            "Inject a single .mcs save into free blocks on memcard.mcr without erasing your other saves."));
    } else {
        const float bw = (w - gap * 3.0f) / 4.0f;
        const D2D1_RECT_F b1{x, cy, x + bw, cy + btn_h};
        const D2D1_RECT_F b2{b1.right + gap, cy, b1.right + gap + bw, cy + btn_h};
        const D2D1_RECT_F b3{b2.right + gap, cy, b2.right + gap + bw, cy + btn_h};
        const D2D1_RECT_F b4{b3.right + gap, cy, x + w, cy + btn_h};

        draw_button(rt, "mc_ps2_imp_card", b1,
                    nocturne::i18n::tr("launcher.mc.ps2_imp_card", "Import .ps2 Card"),
                    with_a(pal.accent, 0.20f), pal.border_hi, pal.text, false, [this, busy_now]() {
                        if (busy_now) return;
                        const auto src = pick_open_file(hwnd_,
                            L"PCSX2 8MB Memory Card (*.ps2)\0*.ps2\0All Files (*.*)\0*.*\0",
                            L"Import 8 MB PS2 Memory Card");
                        if (src.empty()) return;
                        const auto dst = state_.paths.memcard_path;
                        const auto bak = state_.paths.backups_dir;
                        run_memcard_async([src, dst, bak](const nfg::memcard::ProgressFn &p, std::string *m) {
                            return nfg::memcard::import_ps2_full_card(src, dst, bak, p, m);
                        });
                    });
        register_tooltip(b1, nocturne::i18n::tr("launcher.tooltip.mc_ps2_imp_card",
            "Import a full 8 MB PCSX2 .ps2 card (verifies superblock & 16,384-page Hamming ECC; auto-backs up first)."));

        draw_button(rt, "mc_ps2_exp_card", b2,
                    nocturne::i18n::tr("launcher.mc.ps2_exp_card", "Export .ps2 Card"),
                    pal.card_bg, pal.border, pal.text, false, [this, busy_now]() {
                        if (busy_now) return;
                        const std::wstring def_name = utf8_to_wide_mc(std::string(game_profile(active_game_).slug) + "_memcard.ps2");
                        const auto dst = pick_save_file(hwnd_,
                            L"PCSX2 8MB Memory Card (*.ps2)\0*.ps2\0All Files (*.*)\0*.*\0",
                            L"ps2", def_name, L"Export 8 MB PS2 Memory Card");
                        if (dst.empty()) return;
                        const auto src = state_.paths.memcard_path;
                        run_memcard_async([src, dst](const nfg::memcard::ProgressFn &p, std::string *m) {
                            return nfg::memcard::export_ps2_full_card(src, dst, p, m);
                        });
                    });
        register_tooltip(b2, nocturne::i18n::tr("launcher.tooltip.mc_ps2_exp_card",
            "Export Nocturne's ECC-verified 8 MB memcard.ps2 directly for PCSX2 / AetherSX2 / real PS2."));

        draw_button(rt, "mc_ps2_imp_psu", b3,
                    nocturne::i18n::tr("launcher.mc.ps2_imp_psu", "Import .psu Save"),
                    with_a(pal.accent_crimson, 0.42f), pal.border_hi, pal.text, false, [this, busy_now]() {
                        if (busy_now) return;
                        const auto src = pick_open_file(hwnd_,
                            L"PS2 Single Save (*.psu)\0*.psu\0All Files (*.*)\0*.*\0",
                            L"Import PS2 .psu Save Archive");
                        if (src.empty()) return;
                        const auto dst = state_.paths.memcard_path;
                        const auto bak = state_.paths.backups_dir;
                        run_memcard_async([src, dst, bak](const nfg::memcard::ProgressFn &p, std::string *m) {
                            return nfg::memcard::import_ps2_psu(src, dst, bak, p, m);
                        });
                    });
        register_tooltip(b3, nocturne::i18n::tr("launcher.tooltip.mc_ps2_imp_psu",
            "Inject a single .psu (uLaunchELF/EMS) save into memcard.ps2 without erasing your other saves."));

        draw_button(rt, "mc_ps2_imp_dir", b4,
                    nocturne::i18n::tr("launcher.mc.ps2_imp_dir", "Import PCSX2 Folder"),
                    with_a(pal.accent_crimson, 0.42f), pal.border_hi, pal.text, false, [this, busy_now]() {
                        if (busy_now) return;
                        const auto src = pick_folder_dialog(hwnd_, L"Select a PCSX2 Folder Memory Card (Mcd001) or Save Folder (BASLUS-...)");
                        if (src.empty()) return;
                        const auto dst = state_.paths.memcard_path;
                        const auto bak = state_.paths.backups_dir;
                        run_memcard_async([src, dst, bak](const nfg::memcard::ProgressFn &p, std::string *m) {
                            return nfg::memcard::import_ps2_folder(src, dst, bak, p, m);
                        });
                    });
        register_tooltip(b4, nocturne::i18n::tr("launcher.tooltip.mc_ps2_imp_dir",
            "Import a PCSX2 Folder Memory Card (Mcd001/) or a single BASLUS/BESLES/BISLPS save folder directly into memcard.ps2."));
    }

    cy += btn_h + 14.0f;

    // 3. Scrollable Save Entries List
    const D2D1_RECT_F list_view{x, cy, x + w, view.bottom};
    const float list_h = std::max(1.0f, list_view.bottom - list_view.top);
    const float row_h = 62.0f;
    const float row_gap = 8.0f;
    const std::size_t count = is_ps1 ? mc_ps1_summary_.slots.size() : mc_ps2_summary_.saves.size();
    const float total_h = static_cast<float>(count) * (row_h + row_gap);
    media_max_scroll_ = std::max(0.0f, total_h - list_h);
    media_scroll_ = std::clamp(media_scroll_, 0.0f, media_max_scroll_);

    rt->PushAxisAlignedClip(list_view, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    has_clip_rect_ = true;
    active_clip_rect_ = list_view;

    if (count == 0) {
        draw_text(rt, nocturne::i18n::tr("launcher.mc.empty_list",
                      "No save entries on this memory card yet. Save at an in-game Save Point or import a save above."),
                  fmt_body_, D2D1::RectF(x + 20, cy + 30, x + w - 20, cy + 90),
                  pal.text_dim, DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    } else if (is_ps1) {
        for (std::size_t i = 0; i < mc_ps1_summary_.slots.size(); ++i) {
            const auto &sl = mc_ps1_summary_.slots[i];
            const float ry = list_view.top + static_cast<float>(i) * (row_h + row_gap) - media_scroll_;
            const D2D1_RECT_F rr{x, ry, x + w - 10.0f, ry + row_h};
            if (rr.bottom < list_view.top - 10.0f || rr.top > list_view.bottom + 10.0f) continue;

            if (ID2D1SolidColorBrush *bg = solid_brush(rt, pal.card_bg)) {
                rt->FillRoundedRectangle(D2D1::RoundedRect(rr, 8, 8), bg);
            }
            if (ID2D1SolidColorBrush *bd = solid_brush(rt, with_a(pal.border, 0.65f))) {
                rt->DrawRoundedRectangle(D2D1::RoundedRect(rr, 8, 8), bd, 1.0f);
            }
            const std::string hdr = "Block " + std::to_string(sl.start_block) + " (" + std::to_string(sl.block_count) + " blk)  •  " + sl.filename;
            draw_text(rt, hdr, fmt_card_title_, D2D1::RectF(rr.left + 14, rr.top + 8, rr.right - 250, rr.top + 30), pal.accent);
            draw_text(rt, sl.title.empty() ? "(PS1 Save Data)" : sl.title, fmt_small_,
                      D2D1::RectF(rr.left + 14, rr.top + 32, rr.right - 250, rr.bottom - 8), pal.text_dim);

            const D2D1_RECT_F b_exp{rr.right - 236, rr.top + 14, rr.right - 114, rr.bottom - 14};
            const D2D1_RECT_F b_del{rr.right - 104, rr.top + 14, rr.right - 12, rr.bottom - 14};
            const int blk = sl.start_block;
            const std::string fn_copy = sl.filename;
            draw_button(rt, "mc_ps1_exp_" + std::to_string(i), b_exp,
                        nocturne::i18n::tr("launcher.mc.export_mcs", "Export .mcs"),
                        pal.card_hover, pal.border, pal.text, false, [this, blk, fn_copy, busy_now]() {
                            if (busy_now) return;
                            const auto dst = pick_save_file(hwnd_, L"PS1 Single Save (*.mcs)\0*.mcs\0", L"mcs",
                                                            utf8_to_wide_mc(fn_copy + ".mcs"), L"Export PS1 .mcs Save");
                            if (dst.empty()) return;
                            const auto src = state_.paths.memcard_path;
                            run_memcard_async([src, blk, dst](const nfg::memcard::ProgressFn &p, std::string *m) {
                                return nfg::memcard::export_ps1_mcs(src, blk, dst, p, m);
                            });
                        });
            register_tooltip(b_exp, nocturne::i18n::tr("launcher.tooltip.mc_export_mcs",
                "Export this individual PS1 save slot as a portable .mcs file."));

            const bool armed = (mc_armed_delete_idx_ == static_cast<int>(i));
            draw_button(rt, "mc_ps1_del_" + std::to_string(i), b_del,
                        armed ? nocturne::i18n::tr("launcher.mc.confirm_del", "Confirm?")
                              : nocturne::i18n::tr("launcher.mc.delete", "Delete"),
                        armed ? col_rgba(170, 32, 46, 0.90f) : pal.card_bg,
                        armed ? pal.border_hi : pal.border,
                        armed ? col_rgba(255, 250, 240) : pal.warn, false, [this, i, blk, busy_now]() {
                            if (busy_now) return;
                            if (mc_armed_delete_idx_ != static_cast<int>(i)) {
                                mc_armed_delete_idx_ = static_cast<int>(i);
                                show_toast("Click Confirm? again to delete PS1 save (backup saved first).");
                                return;
                            }
                            mc_armed_delete_idx_ = -1;
                            std::string msg;
                            nfg::memcard::delete_ps1_slot(state_.paths.memcard_path, blk, state_.paths.backups_dir, &msg);
                            mc_cache_dirty_ = true;
                            show_toast(msg);
                        });
            register_tooltip(b_del, nocturne::i18n::tr("launcher.tooltip.mc_delete",
                "Click twice to delete this save slot from the memory card (auto-backs up first)."));
        }
    } else {
        for (std::size_t i = 0; i < mc_ps2_summary_.saves.size(); ++i) {
            const auto &sv = mc_ps2_summary_.saves[i];
            const float ry = list_view.top + static_cast<float>(i) * (row_h + row_gap) - media_scroll_;
            const D2D1_RECT_F rr{x, ry, x + w - 10.0f, ry + row_h};
            if (rr.bottom < list_view.top - 10.0f || rr.top > list_view.bottom + 10.0f) continue;

            if (ID2D1SolidColorBrush *bg = solid_brush(rt, pal.card_bg)) {
                rt->FillRoundedRectangle(D2D1::RoundedRect(rr, 8, 8), bg);
            }
            if (ID2D1SolidColorBrush *bd = solid_brush(rt, with_a(pal.border, 0.65f))) {
                rt->DrawRoundedRectangle(D2D1::RoundedRect(rr, 8, 8), bd, 1.0f);
            }
            draw_text(rt, sv.dir_name, fmt_card_title_, D2D1::RectF(rr.left + 14, rr.top + 8, rr.right - 360, rr.top + 30), pal.accent);
            const std::string sub = std::to_string(sv.file_count) + " files  •  " +
                                    std::to_string(sv.total_clusters) + " KB" +
                                    (sv.modified_str.empty() ? "" : ("  •  " + sv.modified_str));
            draw_text(rt, sub, fmt_small_, D2D1::RectF(rr.left + 14, rr.top + 32, rr.right - 360, rr.bottom - 8), pal.text_dim);

            const D2D1_RECT_F b_psu{rr.right - 350, rr.top + 14, rr.right - 236, rr.bottom - 14};
            const D2D1_RECT_F b_dir{rr.right - 228, rr.top + 14, rr.right - 106, rr.bottom - 14};
            const D2D1_RECT_F b_del{rr.right - 98, rr.top + 14, rr.right - 12, rr.bottom - 14};
            const std::string dname = sv.dir_name;

            draw_button(rt, "mc_ps2_psu_" + std::to_string(i), b_psu,
                        nocturne::i18n::tr("launcher.mc.export_psu", "Export .psu"),
                        pal.card_hover, pal.border, pal.text, false, [this, dname, busy_now]() {
                            if (busy_now) return;
                            const auto dst = pick_save_file(hwnd_, L"PS2 Save Archive (*.psu)\0*.psu\0", L"psu",
                                                            utf8_to_wide_mc(dname + ".psu"), L"Export PS2 .psu Save");
                            if (dst.empty()) return;
                            const auto src = state_.paths.memcard_path;
                            run_memcard_async([src, dname, dst](const nfg::memcard::ProgressFn &p, std::string *m) {
                                return nfg::memcard::export_ps2_psu(src, dname, dst, p, m);
                            });
                        });
            register_tooltip(b_psu, nocturne::i18n::tr("launcher.tooltip.mc_export_psu",
                "Export this save directory as a portable .psu archive (compatible with uLaunchELF, mymc, and PCSX2)."));

            draw_button(rt, "mc_ps2_dir_" + std::to_string(i), b_dir,
                        nocturne::i18n::tr("launcher.mc.export_folder", "Export Folder"),
                        pal.card_hover, pal.border, pal.text, false, [this, dname, busy_now]() {
                            if (busy_now) return;
                            const auto dst = pick_folder_dialog(hwnd_, L"Select Destination Folder (e.g. PCSX2 Mcd001 folder)");
                            if (dst.empty()) return;
                            const auto src = state_.paths.memcard_path;
                            run_memcard_async([src, dname, dst](const nfg::memcard::ProgressFn &p, std::string *m) {
                                return nfg::memcard::export_ps2_folder(src, dname, dst, p, m);
                            });
                        });
            register_tooltip(b_dir, nocturne::i18n::tr("launcher.tooltip.mc_export_folder",
                "Export this save directory directly into a PCSX2 Folder Memory Card."));

            const bool armed = (mc_armed_delete_idx_ == static_cast<int>(i));
            draw_button(rt, "mc_ps2_del_" + std::to_string(i), b_del,
                        armed ? nocturne::i18n::tr("launcher.mc.confirm_del", "Confirm?")
                              : nocturne::i18n::tr("launcher.mc.delete", "Delete"),
                        armed ? col_rgba(170, 32, 46, 0.90f) : pal.card_bg,
                        armed ? pal.border_hi : pal.border,
                        armed ? col_rgba(255, 250, 240) : pal.warn, false, [this, i, dname, busy_now]() {
                            if (busy_now) return;
                            if (mc_armed_delete_idx_ != static_cast<int>(i)) {
                                mc_armed_delete_idx_ = static_cast<int>(i);
                                show_toast("Click Confirm? again to delete PS2 save (backup saved first).");
                                return;
                            }
                            mc_armed_delete_idx_ = -1;
                            std::string msg;
                            nfg::memcard::delete_ps2_save(state_.paths.memcard_path, dname, state_.paths.backups_dir, &msg);
                            mc_cache_dirty_ = true;
                            show_toast(msg);
                        });
            register_tooltip(b_del, nocturne::i18n::tr("launcher.tooltip.mc_delete",
                "Click twice to delete this save from the memory card (auto-backs up first)."));
        }
    }

    has_clip_rect_ = false;
    rt->PopAxisAlignedClip();
}

}  // namespace launcher
#endif
