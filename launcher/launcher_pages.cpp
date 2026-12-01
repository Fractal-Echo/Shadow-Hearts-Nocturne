#include "launcher_internal.hpp"

#ifdef _WIN32

namespace launcher {

void LauncherApp::render_saves_media(ID2D1RenderTarget *rt, D2D1_RECT_F area, const Palette &pal) {
    const float pad = 24.0f;
    const float x = area.left + pad;
    const float w = area.right - area.left - pad * 2.0f;
    const float y0 = area.top + 14.0f;

    draw_text(rt, nocturne::i18n::tr("launcher.saves.dedicated_title", "Saves & Backups"),
              fmt_h1_, D2D1::RectF(x, y0, x + 280, y0 + 30), pal.accent);

    const std::string slot_badge = nocturne::i18n::tr_fmt("launcher.saves.tab_states", "Save States ({0}/10)",
                                                          {std::to_string(state_.occupied_slots)});
    draw_text(rt, slot_badge, fmt_body_, D2D1::RectF(x + 284, y0 + 6, x + 460, y0 + 30), pal.text_dim);

    // Top-right dedicated Save Actions: Backup MemCard, Export .zip Bundle, Open Folder
    const D2D1_RECT_F r_open{x + w - 134, y0, x + w, y0 + 32};
    const D2D1_RECT_F r_exp{r_open.left - 156, y0, r_open.left - 8, y0 + 32};
    const D2D1_RECT_F r_bak{r_exp.left - 166, y0, r_exp.left - 8, y0 + 32};

    draw_button(rt, "sm_backup_mc", r_bak,
                nocturne::i18n::tr("launcher.saves.backup_mc", "Backup Memory Card"),
                with_a(pal.accent_crimson, 0.35f), pal.border_hi, pal.text, false, [this]() {
                    std::string msg;
                    backup_memcard(state_.paths, nullptr, &msg);
                    show_toast(msg);
                });
    register_tooltip(r_bak, nocturne::i18n::tr("launcher.tooltip.backup_mc",
        "Creates a timestamped backup copy of your current Memory Card in this game's backups/ folder."));

    draw_button(rt, "sm_export_bundle", r_exp,
                nocturne::i18n::tr("launcher.saves.export_zip", "Export .zip Bundle"),
                with_a(pal.accent_crimson, 0.50f), pal.border_hi, pal.text, false, [this]() {
                    std::string msg;
                    export_save_bundle(state_.paths, nullptr, &msg);
                    show_toast(msg);
                });
    register_tooltip(r_exp, nocturne::i18n::tr("launcher.tooltip.export_zip",
        "Packs your Memory Card, Save States, and Trophies for this game into a single portable .nocturne-save.zip backup."));

    draw_button(rt, "sm_open", r_open,
                nocturne::i18n::tr("launcher.saves.open_folder", "Open Folder"),
                pal.card_bg, pal.border, pal.text_dim, false, [this]() {
                    open_in_explorer(state_.paths.states_dir);
                });
    register_tooltip(r_open, nocturne::i18n::tr("launcher.tooltip.open_saves",
        "Open this game's states/ folder in Windows Explorer."));

    const D2D1_RECT_F view{x, y0 + 46.0f, x + w, area.bottom - 18.0f};
    const float view_h = view.bottom - view.top;
    rt->PushAxisAlignedClip(view, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    has_clip_rect_ = true;
    active_clip_rect_ = view;

    const float gap = 12.0f;
    const float cw = (w - gap) * 0.5f;
    const float ch = 112.0f;
    const bool show_auto = state_.autosave_slot.exists;
    const float auto_h = show_auto ? 104.0f : 0.0f;
    const float auto_off = show_auto ? (auto_h + gap) : 0.0f;
    const float total_h = auto_off + 5.0f * (ch + gap);
    media_max_scroll_ = std::max(0.0f, total_h - view_h);
    media_scroll_ = std::clamp(media_scroll_, 0.0f, media_max_scroll_);

    if (show_auto) {
        const auto &as = state_.autosave_slot;
        const D2D1_RECT_F acr{view.left, view.top - media_scroll_, view.left + w, view.top - media_scroll_ + auto_h};
        const D2D1_ROUNDED_RECT arr = D2D1::RoundedRect(acr, 10, 10);
        fill_hgrad_rounded(rt, arr, with_a(pal.accent_crimson, 0.22f), pal.card_bg);
        if (ID2D1SolidColorBrush *ab = solid_brush(rt, pal.border_hi)) {
            rt->DrawRoundedRectangle(arr, ab, 1.3f);
        }
        const D2D1_RECT_F atr{acr.left + 12, acr.top + 10, acr.left + 140, acr.bottom - 10};
        if (ID2D1SolidColorBrush *ab = solid_brush(rt, col_rgba(10, 10, 18))) {
            rt->FillRoundedRectangle(D2D1::RoundedRect(atr, 6, 6), ab);
        }
        if (ID2D1Bitmap *tb = load_slot_bitmap_cached(rt, as)) {
            rt->DrawBitmap(tb, atr, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        } else {
            draw_text(rt, nocturne::i18n::tr("launcher.saves.autosave", "Autosave"), fmt_small_, atr, pal.accent,
                      DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
        const float atx = atr.right + 16.0f;
        draw_text(rt, nocturne::i18n::tr("launcher.saves.area_autosave", "AREA AUTOSAVE") +
                      (as.area.empty() ? std::string() : ("  —  " + as.area)),
                  fmt_card_title_, D2D1::RectF(atx, acr.top + 12, acr.right - 230, acr.top + 32), pal.accent);
        const std::string astats = "Disc " + std::to_string(as.disc) +
                                   (as.max_level > 0 ? ("  •  Lv " + std::to_string(as.max_level)) : "") +
                                   "  •  " + format_playtime(as.playtime_sec) + "  •  " +
                                   nocturne::i18n::tr("launcher.saves.rolling_checkpoint", "Rolling safety checkpoint");
        draw_text(rt, astats, fmt_body_, D2D1::RectF(atx, acr.top + 36, acr.right - 230, acr.top + 56), pal.text);
        draw_text(rt, as.timestamp + "  •  " + format_bytes(as.bytes), fmt_small_,
                  D2D1::RectF(atx, acr.top + 60, acr.right - 230, acr.top + 80), pal.text_dim);
        draw_button(rt, "play_slot_10", D2D1::RectF(acr.right - 216, acr.top + 32, acr.right - 122, acr.top + 68),
                    nocturne::i18n::tr("launcher.saves.play_auto", "Play Auto"),
                    state_.ready_to_play ? pal.accent_crimson : col_rgba(44, 40, 50),
                    pal.border_hi, col_rgba(255, 248, 232), false, [this]() {
                        if (state_.ready_to_play) launch_game(10);
                        else show_toast(nocturne::i18n::tr("launcher.saves.exe_missing", "Game executable missing — run Builder in Settings > Advanced"));
                    });
        const bool a_armed = (armed_delete_slot_ == 10);
        draw_button(rt, "del_slot_10", D2D1::RectF(acr.right - 114, acr.top + 32, acr.right - 12, acr.top + 68),
                    a_armed ? nocturne::i18n::tr("launcher.saves.confirm_del", "Confirm Del")
                            : nocturne::i18n::tr("launcher.saves.delete", "Delete"),
                    a_armed ? col_rgba(168, 28, 46, 0.9f) : col_rgba(36, 24, 34, 0.85f),
                    a_armed ? pal.warn : pal.border, pal.text, false, [this]() {
                        if (armed_delete_slot_ != 10) {
                            armed_delete_slot_ = 10;
                            show_toast(nocturne::i18n::tr("launcher.saves.confirm_del_auto", "Click 'Confirm Del' again to delete Area Autosave"));
                            return;
                        }
                        armed_delete_slot_ = -1;
                        if (delete_save_slot(state_.paths, 10)) {
                            clear_bitmap_caches();
                            load_save_slots(state_);
                            show_toast(nocturne::i18n::tr("launcher.saves.deleted_auto", "Deleted Area Autosave"));
                        }
                    });
    }

    for (int s = 0; s < 10; ++s) {
        const auto &sl = state_.slots[static_cast<std::size_t>(s)];
        const int col = s % 2, row = s / 2;
        const float cx = view.left + static_cast<float>(col) * (cw + gap);
        const float cy = view.top + auto_off - media_scroll_ + static_cast<float>(row) * (ch + gap);
        const D2D1_RECT_F cr{cx, cy, cx + cw, cy + ch};
        const D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(cr, 10, 10);

        if (ID2D1SolidColorBrush *b = solid_brush(rt, pal.card_bg)) {
            rt->FillRoundedRectangle(rr, b);
        }
        if (ID2D1SolidColorBrush *b = solid_brush(rt, sl.exists ? pal.border : with_a(pal.border, 0.35f))) {
            rt->DrawRoundedRectangle(rr, b, 1.0f);
        }

        const D2D1_RECT_F tr{cr.left + 12, cr.top + 11, cr.left + 140, cr.bottom - 11};
        if (ID2D1SolidColorBrush *b = solid_brush(rt, col_rgba(10, 10, 18))) {
            rt->FillRoundedRectangle(D2D1::RoundedRect(tr, 6, 6), b);
        }
        if (ID2D1Bitmap *tb = load_slot_bitmap_cached(rt, sl)) {
            rt->DrawBitmap(tb, tr, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
        } else {
            draw_text(rt, sl.exists ? nocturne::i18n::tr("launcher.saves.no_preview", "No Preview")
                                    : nocturne::i18n::tr("launcher.saves.empty", "Empty"),
                      fmt_small_, tr, pal.text_dim,
                      DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }

        const float tx = tr.right + 14.0f;
        draw_text(rt, nocturne::i18n::tr("launcher.saves.slot", "Slot") + " " + std::to_string(s) +
                      (sl.exists && !sl.area.empty() ? ("  —  " + sl.area) : ""),
                  fmt_card_title_, D2D1::RectF(tx, cr.top + 12, cr.right - 14, cr.top + 32),
                  sl.exists ? pal.accent : pal.text_dim);
        if (sl.exists) {
            const std::string stats = "Disc " + std::to_string(sl.disc) +
                                      (sl.max_level > 0 ? ("  •  Lv " + std::to_string(sl.max_level)) : "") +
                                      "  •  " + format_playtime(sl.playtime_sec);
            draw_text(rt, stats, fmt_body_, D2D1::RectF(tx, cr.top + 36, cr.right - 14, cr.top + 56), pal.text);
            draw_text(rt, sl.timestamp + "  •  " + format_bytes(sl.bytes), fmt_small_,
                      D2D1::RectF(tx, cr.top + 58, cr.right - 14, cr.top + 76), pal.text_dim);

            draw_button(rt, "play_slot_" + std::to_string(s), D2D1::RectF(cr.right - 200, cr.bottom - 34, cr.right - 122, cr.bottom - 10),
                        nocturne::i18n::tr("launcher.nav.play", "Play"),
                        state_.ready_to_play ? with_a(pal.accent_crimson, 0.80f) : col_rgba(44, 40, 50),
                        pal.border_hi, col_rgba(255, 248, 232), false, [this, s]() {
                            if (state_.ready_to_play) launch_game(s);
                            else show_toast(nocturne::i18n::tr("launcher.saves.exe_missing", "Game executable missing — run Builder in Settings > Advanced"));
                        });

            const bool armed = (armed_delete_slot_ == s);
            draw_button(rt, "del_slot_" + std::to_string(s), D2D1::RectF(cr.right - 114, cr.bottom - 34, cr.right - 12, cr.bottom - 10),
                        armed ? nocturne::i18n::tr("launcher.saves.confirm_del", "Confirm Del")
                              : nocturne::i18n::tr("launcher.saves.delete", "Delete"),
                        armed ? col_rgba(168, 28, 46, 0.9f) : col_rgba(36, 24, 34, 0.85f),
                        armed ? pal.warn : pal.border, pal.text, false, [this, s]() {
                            if (armed_delete_slot_ != s) {
                                armed_delete_slot_ = s;
                                show_toast(nocturne::i18n::tr("launcher.saves.confirm_del_slot", "Click 'Confirm Del' again to delete this save slot"));
                                return;
                            }
                            armed_delete_slot_ = -1;
                            if (delete_save_slot(state_.paths, s)) {
                                clear_bitmap_caches();
                                load_save_slots(state_);
                                show_toast(nocturne::i18n::tr("launcher.saves.deleted_slot", "Deleted Save Slot"));
                            }
                        });
        } else {
            draw_text(rt, nocturne::i18n::tr("launcher.saves.empty_hint", "Press F5 in-game to save into this slot."),
                      fmt_small_, D2D1::RectF(tx, cr.top + 42, cr.right - 14, cr.top + 66), pal.text_dim);
        }
    }

    has_clip_rect_ = false;
    rt->PopAxisAlignedClip();
}

void LauncherApp::render_screenshots_gallery(ID2D1RenderTarget *rt, D2D1_RECT_F area, const Palette &pal) {
    const float pad = 24.0f;
    const float x = area.left + pad;
    const float w = area.right - area.left - pad * 2.0f;
    const float y0 = area.top + 10.0f;

    draw_text(rt, nocturne::i18n::tr_fmt("launcher.saves.tab_shots", "Screenshots ({0})",
                                         {std::to_string(state_.screenshots.size())}),
              fmt_h2_, D2D1::RectF(x, y0, x + 320, y0 + 28), pal.accent);

    const D2D1_RECT_F r_open{x + w - 150, y0, x + w, y0 + 30};
    draw_button(rt, "shots_open_dir", r_open,
                nocturne::i18n::tr("launcher.saves.open_folder", "Open Folder"),
                pal.card_bg, pal.border, pal.text_dim, false, [this]() {
                    open_in_explorer(state_.paths.screenshots_dir);
                });
    register_tooltip(r_open, nocturne::i18n::tr("launcher.tooltip.open_shots",
        "Open this game's screenshots folder in Windows Explorer."));

    const D2D1_RECT_F view{x, y0 + 40.0f, x + w, area.bottom - 16.0f};
    const float view_h = view.bottom - view.top;
    rt->PushAxisAlignedClip(view, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    has_clip_rect_ = true;
    active_clip_rect_ = view;

    if (state_.screenshots.empty()) {
        draw_text(rt, nocturne::i18n::tr("launcher.shots.empty",
                  "No screenshots captured yet. Press F12 in-game or unlock an achievement!"),
                  fmt_h2_, D2D1::RectF(view.left + 12, view.top + 30, view.right - 12, view.top + 70), pal.text_dim);
        media_max_scroll_ = 0.0f;
    } else {
        const int cols = 3;
        const float gap = 14.0f;
        const float cw = (w - gap * static_cast<float>(cols - 1)) / static_cast<float>(cols);
        const float ch = 196.0f;
        const int rows = (static_cast<int>(state_.screenshots.size()) + cols - 1) / cols;
        media_max_scroll_ = std::max(0.0f, static_cast<float>(rows) * (ch + gap) - view_h);
        media_scroll_ = std::clamp(media_scroll_, 0.0f, media_max_scroll_);

        for (std::size_t i = 0; i < state_.screenshots.size(); ++i) {
            const int r = static_cast<int>(i) / cols, c = static_cast<int>(i) % cols;
            const float cx = view.left + static_cast<float>(c) * (cw + gap);
            const float cy = view.top - media_scroll_ + static_cast<float>(r) * (ch + gap);
            if (cy + ch < view.top - 20.0f || cy > view.bottom + 20.0f) continue;

            const auto &sh = state_.screenshots[i];
            const D2D1_RECT_F cr{cx, cy, cx + cw, cy + ch};
            const std::string sid = "shot_" + std::to_string(i);
            const bool hov = (hovered_id_ == sid);
            if (ID2D1SolidColorBrush *b = solid_brush(rt, hov ? pal.card_hover : pal.card_bg)) {
                rt->FillRoundedRectangle(D2D1::RoundedRect(cr, 9, 9), b);
            }
            const D2D1_RECT_F ir{cr.left + 8, cr.top + 8, cr.right - 8, cr.bottom - 44};
            if (ID2D1Bitmap *bmp = load_bitmap_cached(rt, sh.path, 340, 200)) {
                rt->DrawBitmap(bmp, ir, 1.0f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            }
            if (ID2D1SolidColorBrush *b = solid_brush(rt, hov ? pal.border_hi : pal.border)) {
                rt->DrawRoundedRectangle(D2D1::RoundedRect(cr, 9, 9), b, hov ? 1.6f : 1.0f);
            }
            draw_text(rt, sh.display_name, fmt_small_, D2D1::RectF(cr.left + 10, cr.bottom - 38, cr.right - 10, cr.bottom - 20),
                      sh.is_achievement ? pal.accent : pal.text);
            draw_text(rt, sh.date_text, fmt_pill_, D2D1::RectF(cr.left + 10, cr.bottom - 20, cr.right - 10, cr.bottom - 4), pal.text_dim);
            push_hit({sid, cr, [this, sh]() {
                lightbox_image_ = sh.path;
                lightbox_title_ = sh.display_name + "  (" + sh.date_text + ")";
            }, nullptr, false});
            register_tooltip(cr, sh.display_name + " (" + sh.date_text + ")\n" +
                nocturne::i18n::tr("launcher.tooltip.shot_click", "Click to view full-screen."));
        }
    }

    has_clip_rect_ = false;
    rt->PopAxisAlignedClip();
}

void LauncherApp::render_archives(ID2D1RenderTarget *rt, D2D1_RECT_F area, const Palette &pal) {
    // Synchronize archives_subtab_ when navigated directly via Page enum (e.g. launcher_test.cpp)
    if (page_ == Page::RingDojo) archives_subtab_ = 2;
    else if (page_ == Page::Library) archives_subtab_ = 3;
    else if (page_ == Page::CardAlbum && !card_album_from_trilogy_) archives_subtab_ = 4;

    const float pad = 24.0f;
    const float bar_h = 46.0f;
    const float y0 = area.top + 10.0f;
    const float x = area.left + pad;

    struct ArchTab {
        const char *id;
        int idx;
        std::string label;
        std::string tip;
    };
    const ArchTab tabs[5] = {
        {"arch_tab_0", 0, nocturne::i18n::tr("launcher.archives.trophies", "Trophies"),
         nocturne::i18n::tr("launcher.tooltip.arch_trophies", "View unlocked and hidden achievements for this title.")},
        {"arch_tab_1", 1, nocturne::i18n::tr("launcher.archives.screenshots", "Screenshots"),
         nocturne::i18n::tr("launcher.tooltip.arch_shots", "Browse in-game F12 captures and achievement moments.")},
        {"arch_tab_2", 2, nocturne::i18n::tr("launcher.archives.dojo", "Ring Dojo"),
         nocturne::i18n::tr("launcher.tooltip.arch_dojo", "Practice Judgment Ring timing with zero-latency feedback.")},
        {"arch_tab_3", 3, nocturne::i18n::tr("launcher.archives.grimoire", "Grimoire"),
         nocturne::i18n::tr("launcher.tooltip.arch_grimoire", "Read bundled manuals, lore compendiums, and strategy guides.")},
        {"arch_tab_4", 4, nocturne::i18n::tr("launcher.archives.cards", "Card Album"),
         nocturne::i18n::tr("launcher.tooltip.arch_cards", "Collectible Card Binder, Deck Builder, and Judgment Ring Duel.")},
    };

    float tx = x;
    for (int i = 0; i < 5; ++i) {
        const bool active = (archives_subtab_ == tabs[i].idx);
        const float tw = 148.0f;
        const D2D1_RECT_F tr{tx, y0, tx + tw, y0 + 32.0f};
        draw_button(rt, tabs[i].id, tr, tabs[i].label,
                    active ? with_a(pal.accent_crimson, 0.72f) : pal.card_bg,
                    active ? pal.border_hi : pal.border,
                    active ? col_rgba(255, 250, 236) : pal.text_dim, false, [this, i]() {
                        audio_.play(SoundCue::TabSwitch);
                        archives_subtab_ = i;
                        if (i == 0) page_ = Page::Trophies;
                        else if (i == 1) { page_ = Page::Trophies; media_scroll_ = 0.0f; }
                        else if (i == 2) {
                            page_ = Page::RingDojo;
                            ring_dojo_.set_best_streak(global_cfg_.dojo_best_streak, global_cfg_.dojo_best_perfect);
                            dojo_last_tick_ms_ = GetTickCount64();
                        } else if (i == 3) {
                            page_ = Page::Library;
                        } else if (i == 4) {
                            card_collection_.reload_if_changed();
                            card_album_from_trilogy_ = false;
                            card_album_scroll_ = 0.0f;
                            card_inspect_id_.clear();
                            page_ = Page::CardAlbum;
                        }
                    });
        register_tooltip(tr, tabs[i].tip);
        tx += tw + 10.0f;
    }

    const D2D1_RECT_F sub_area{area.left, area.top + bar_h, area.right, area.bottom};
    switch (archives_subtab_) {
    case 0: render_trophies(rt, sub_area, pal); break;
    case 1: render_screenshots_gallery(rt, sub_area, pal); break;
    case 2: render_ring_dojo(rt, sub_area, pal); break;
    case 3: render_library(rt, sub_area, pal); break;
    case 4: render_card_album(rt, sub_area, pal); break;
    default: render_trophies(rt, sub_area, pal); break;
    }
}

}  // namespace launcher

#endif
