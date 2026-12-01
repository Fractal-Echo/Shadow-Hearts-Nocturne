#include "launcher_internal.hpp"

#ifdef _WIN32

namespace launcher {

void LauncherApp::render_trilogy(ID2D1RenderTarget *rt, D2D1_RECT_F area, const Palette &pal) {
    constexpr std::size_t kCount = static_cast<std::size_t>(GameId::Count);
    static constexpr GameId kOrder[4] = {
        GameId::Koudelka,
        GameId::ShadowHearts1,
        GameId::Covenant,
        GameId::FromTheNewWorld,
    };
    static constexpr const char *kYears[4] = {"1898", "1913", "1915", "1929"};
    static constexpr const char *kEraKeys[4] = {
        "launcher.animus.era.koudelka",
        "launcher.animus.era.sh1",
        "launcher.animus.era.sh2",
        "launcher.animus.era.sh3",
    };
    static constexpr const char *kEraDefaults[4] = {
        "Nemeton Monastery, Wales — PS1 Gothic Survival RPG",
        "Manchuria & Europe — The Malice Awakens",
        "WWI Europe & Japan — The Covenant Chronicles",
        "Roaring Twenties Americas — The New World",
    };

    animus_selected_idx_ = std::clamp(animus_selected_idx_, 0, 3);
    const GameId sel_id = kOrder[animus_selected_idx_];
    const GameProfile &sel_prof = game_profile(sel_id);
    const TrilogyCardSummary &sel_sum = trilogy_summaries_[static_cast<std::size_t>(sel_id)];
    const Palette sel_pal = palette_for_game(sel_id, 0);

    const float aw = area.right - area.left;
    const float ah = area.bottom - area.top;

    // 1. Full-bleed atmospheric backdrop for the selected timeline title
    const std::filesystem::path &bg_path = !sel_sum.hero_screenshot.empty() ? sel_sum.hero_screenshot : sel_sum.cover_image;
    if (!bg_path.empty()) {
        if (ID2D1Bitmap *bmp = load_bitmap_cached(rt, bg_path, 1280, 720)) {
            const D2D1_SIZE_F bs = bmp->GetSize();
            if (bs.width > 1.0f && bs.height > 1.0f) {
                const float scale = std::max(aw / bs.width, ah / bs.height);
                const float dw = bs.width * scale;
                const float dh = bs.height * scale;
                const float dx = area.left + (aw - dw) * 0.5f;
                const float dy = area.top + (ah - dh) * 0.5f;
                rt->DrawBitmap(bmp, D2D1::RectF(dx, dy, dx + dw, dy + dh), 0.28f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            }
        }
    }

    // Deep gothic radial glow + dark legibility scrim over backdrop
    fill_radial_glow(rt, area.left + aw * 0.26f, area.top + ah * 0.32f, aw * 0.50f, ah * 0.48f,
                     with_a(sel_pal.accent_crimson, 0.24f), with_a(sel_pal.bg_top, 0.0f));
    if (ID2D1SolidColorBrush *scrim = solid_brush(rt, col_rgba(8, 8, 16, 0.56f))) {
        rt->FillRectangle(area, scrim);
    }

    // Subtle animated Judgment Ring watermark on right half of showcase
    render_judgment_ring(rt, area.right - 220.0f, area.top + 190.0f, 150.0f, 0.11f, sel_pal);

    // 2. Animus Hero Showcase (Upper Section)
    const float hx = area.left + 44.0f;
    const float hy = area.top + 28.0f;
    const float hero_w = std::min(680.0f, aw - 88.0f);

    // Era / Year Pill
    {
        const D2D1_RECT_F yr_pill{hx, hy, hx + 116.0f, hy + 28.0f};
        fill_hgrad_rounded(rt, D2D1::RoundedRect(yr_pill, 14.0f, 14.0f),
                           with_a(sel_pal.accent_crimson, 0.82f), with_a(sel_pal.accent, 0.55f));
        if (ID2D1SolidColorBrush *b = solid_brush(rt, sel_pal.border_hi)) {
            rt->DrawRoundedRectangle(D2D1::RoundedRect(yr_pill, 14.0f, 14.0f), b, 1.2f);
        }
        draw_text(rt, kYears[animus_selected_idx_], fmt_card_title_, yr_pill, col_rgba(255, 250, 236),
                  DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        const std::string era_lbl = nocturne::i18n::tr(kEraKeys[animus_selected_idx_], kEraDefaults[animus_selected_idx_]);
        draw_text(rt, era_lbl, fmt_body_, D2D1::RectF(yr_pill.right + 14.0f, hy + 3.0f, area.right - 410.0f, hy + 27.0f),
                  sel_pal.accent);
    }

    // Game Title
    std::string hero_title = sel_prof.full_title;
    if (sel_id == GameId::Covenant && sel_sum.dc_upgraded) {
        hero_title += " — Director's Cut";
    }
    draw_text(rt, hero_title, fmt_hero_, D2D1::RectF(hx, hy + 38.0f, hx + hero_w, hy + 94.0f), col_rgba(252, 246, 234));

    // Tagline & Status Line
    draw_text(rt, sel_prof.tagline, fmt_body_, D2D1::RectF(hx, hy + 98.0f, hx + hero_w, hy + 124.0f), pal.text_dim);

    const std::string status_badge = sel_sum.ready_to_play
        ? nocturne::i18n::tr("launcher.animus.ready", "Installed & Ready to Play")
        : (sel_sum.exe_present
            ? nocturne::i18n::tr("launcher.animus.needs_disc", "Disc Setup Required")
            : nocturne::i18n::tr("launcher.animus.not_installed", "Not Built Yet — Run Setup Wizard"));

    const int pct = (sel_sum.trophies_total > 0) ? (sel_sum.trophies_unlocked * 100 / sel_sum.trophies_total) : 0;
    const std::string meta_line =
        status_badge + "   •   " +
        format_playtime(static_cast<float>(sel_sum.playtime_seconds)) + "   •   " +
        std::to_string(sel_sum.trophies_unlocked) + "/" + std::to_string(sel_sum.trophies_total) +
        " " + nocturne::i18n::tr("launcher.nav.trophies", "Trophies") + " (" + std::to_string(pct) + "%)   •   " +
        std::to_string(sel_sum.occupied_slots) + " " + nocturne::i18n::tr("launcher.animus.saves_count", "Saves");
    draw_text(rt, meta_line, fmt_small_, D2D1::RectF(hx, hy + 128.0f, hx + hero_w, hy + 150.0f),
              sel_sum.ready_to_play ? sel_pal.good : sel_pal.warn);

    // Primary Action Row: [ PLAY / CONTINUE ]  [ ENTER HUB ]
    const float btn_y = hy + 166.0f;
    const bool can_continue = sel_sum.ready_to_play && (sel_sum.has_autosave || sel_sum.occupied_slots > 0);
    const std::string play_lbl = can_continue
        ? nocturne::i18n::tr("launcher.animus.play_continue", "PLAY / CONTINUE")
        : nocturne::i18n::tr("launcher.animus.play_now", "PLAY NOW");
    const D2D1_RECT_F r_play{hx, btn_y, hx + 244.0f, btn_y + 48.0f};
    draw_button(rt, "animus_play_now", r_play, play_lbl,
                sel_sum.ready_to_play ? sel_pal.accent_crimson : col_rgba(44, 40, 52),
                sel_pal.border_hi, col_rgba(255, 250, 238), true, [this, sel_id, sel_sum]() {
                    select_game(sel_id, true);
                    if (sel_sum.ready_to_play) {
                        launch_game(-1);
                    } else {
                        show_toast(nocturne::i18n::tr("launcher.animus.toast_not_ready",
                            "Game not built yet — run Setup Walkthrough in Updates or Builder in Settings."));
                    }
                });
    register_tooltip(r_play, nocturne::i18n::tr("launcher.tooltip.animus_play",
        "Launch this title immediately with your saved graphics, audio, and mod configuration."));

    const D2D1_RECT_F r_enter{r_play.right + 14.0f, btn_y, r_play.right + 206.0f, btn_y + 48.0f};
    draw_button(rt, "animus_enter_hub", r_enter,
                nocturne::i18n::tr("launcher.animus.enter_hub", "ENTER GAME HUB"),
                col_rgba(24, 20, 38, 0.90f), sel_pal.border_hi, sel_pal.accent, false, [this, sel_id]() {
                    audio_.play(SoundCue::TabSwitch);
                    updates_page_active_ = false;
                    select_game(sel_id, true);
                });
    register_tooltip(r_enter, nocturne::i18n::tr("launcher.tooltip.animus_enter",
        "Open this game's full command hub for Saves, Mods & Packs, Co-op, Archives, and Settings."));

    // 3. Chronological Animus Timeline Rail (Lower Band: 1898 — 1913 — 1915 — 1929)
    const float rail_y = area.bottom - 318.0f;
    const float card_top = rail_y + 30.0f;
    const float card_h = 204.0f;
    const float margin_x = 44.0f;
    const float gap = 18.0f;
    const float card_w = (aw - margin_x * 2.0f - gap * 3.0f) * 0.25f;

    // Connecting glowing horizontal timeline spine
    const float line_y = rail_y + 10.0f;
    if (ID2D1SolidColorBrush *line_bg = solid_brush(rt, with_a(pal.border, 0.45f))) {
        rt->DrawLine(D2D1::Point2F(area.left + margin_x + card_w * 0.5f, line_y),
                     D2D1::Point2F(area.right - margin_x - card_w * 0.5f, line_y), line_bg, 2.0f);
    }
    const float sel_cx = area.left + margin_x + static_cast<float>(animus_selected_idx_) * (card_w + gap) + card_w * 0.5f;
    if (ID2D1SolidColorBrush *line_hi = solid_brush(rt, with_a(sel_pal.accent, 0.85f))) {
        rt->DrawLine(D2D1::Point2F(area.left + margin_x + card_w * 0.5f, line_y),
                     D2D1::Point2F(sel_cx, line_y), line_hi, 2.5f);
    }

    for (std::size_t i = 0; i < 4 && i < kCount; ++i) {
        const GameId gid = kOrder[i];
        const GameProfile &gp = game_profile(gid);
        const TrilogyCardSummary &gs = trilogy_summaries_[static_cast<std::size_t>(gid)];
        const Palette gpal = palette_for_game(gid, 0);
        const bool is_sel = (static_cast<int>(i) == animus_selected_idx_);
        const std::string cid = "trilogy_card_" + std::to_string(static_cast<int>(gid));
        const bool is_hov = (hovered_id_ == cid || (gamepad_nav_active_ && focused_id_ == cid));

        const float cx0 = area.left + margin_x + static_cast<float>(i) * (card_w + gap);
        const float node_x = cx0 + card_w * 0.5f;

        // Timeline year node dot + year label above card
        if (is_sel) {
            fill_radial_glow(rt, node_x, line_y, 18.0f, 18.0f, with_a(gpal.accent, 0.45f), with_a(gpal.accent, 0.0f));
        }
        if (ID2D1SolidColorBrush *nb = solid_brush(rt, is_sel ? gpal.accent : (is_hov ? pal.border_hi : col_rgba(32, 30, 48)))) {
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(node_x, line_y), is_sel ? 7.0f : 5.0f, is_sel ? 7.0f : 5.0f), nb);
        }
        if (ID2D1SolidColorBrush *nbr = solid_brush(rt, is_sel ? col_rgba(255, 248, 224) : pal.border)) {
            rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(node_x, line_y), is_sel ? 7.0f : 5.0f, is_sel ? 7.0f : 5.0f), nbr, 1.4f);
        }
        draw_text(rt, kYears[i], fmt_pill_, D2D1::RectF(cx0, rail_y - 16.0f, cx0 + card_w, rail_y + 2.0f),
                  is_sel ? gpal.accent : pal.text_dim, DWRITE_TEXT_ALIGNMENT_CENTER);

        // Portrait timeline card (elevates slightly when selected/hovered)
        const float lift = is_sel ? -8.0f : (is_hov ? -4.0f : 0.0f);
        const D2D1_RECT_F cr{cx0, card_top + lift, cx0 + card_w, card_top + card_h + lift};
        const D2D1_ROUNDED_RECT crr = D2D1::RoundedRect(cr, 12.0f, 12.0f);

        if (ID2D1SolidColorBrush *bg = solid_brush(rt, is_sel ? with_a(gpal.card_hover, 0.94f) : with_a(pal.card_bg, 0.86f))) {
            rt->FillRoundedRectangle(crr, bg);
        }

        // Cover art thumbnail inside top portion of card
        const D2D1_RECT_F art_r{cr.left + 8.0f, cr.top + 8.0f, cr.right - 8.0f, cr.bottom - 68.0f};
        if (ID2D1SolidColorBrush *abg = solid_brush(rt, col_rgba(10, 10, 18, 0.90f))) {
            rt->FillRoundedRectangle(D2D1::RoundedRect(art_r, 8.0f, 8.0f), abg);
        }
        const std::filesystem::path &thumb_p = !gs.cover_image.empty() ? gs.cover_image : gs.hero_screenshot;
        if (!thumb_p.empty()) {
            if (ID2D1Bitmap *bmp = load_bitmap_cached(rt, thumb_p, 360, 220)) {
                rt->DrawBitmap(bmp, art_r, is_sel ? 0.95f : 0.72f, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
            }
        } else {
            draw_text(rt, kYears[i], fmt_h1_, art_r, with_a(gpal.accent, 0.55f),
                      DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }

        // Card title & status footer
        draw_text(rt, gp.short_name, fmt_card_title_, D2D1::RectF(cr.left + 12.0f, cr.bottom - 60.0f, cr.right - 12.0f, cr.bottom - 38.0f),
                  is_sel ? col_rgba(255, 248, 232) : pal.text);
        const std::string csub = gs.ready_to_play
            ? (format_playtime(static_cast<float>(gs.playtime_seconds)) + " • " + std::to_string(gs.trophies_unlocked) + "/" + std::to_string(gs.trophies_total))
            : nocturne::i18n::tr("launcher.animus.setup_required", "Setup Required");
        draw_text(rt, csub, fmt_small_, D2D1::RectF(cr.left + 12.0f, cr.bottom - 36.0f, cr.right - 12.0f, cr.bottom - 14.0f),
                  gs.ready_to_play ? (is_sel ? gpal.accent : pal.text_dim) : pal.warn);

        if (ID2D1SolidColorBrush *bdr = solid_brush(rt, is_sel ? gpal.border_hi : (is_hov ? pal.border_hi : with_a(pal.border, 0.55f)))) {
            rt->DrawRoundedRectangle(crr, bdr, is_sel ? 2.0f : 1.0f);
        }

        const int idx_i = static_cast<int>(i);
        push_hit({cid, cr, [this, idx_i, gid]() {
            if (animus_selected_idx_ == idx_i) {
                audio_.play(SoundCue::TabSwitch);
                updates_page_active_ = false;
                select_game(gid, true);
            } else {
                audio_.play(SoundCue::TabSwitch);
                animus_selected_idx_ = idx_i;
                active_game_ = gid;
                global_cfg_.last_game = gid;
                save_global_config(state_.paths.root_dir, global_cfg_);
            }
        }, nullptr, false});

        register_tooltip(cr, std::string(kYears[i]) + " — " + gp.full_title + "\n" +
            nocturne::i18n::tr("launcher.tooltip.animus_card", "Click to focus on timeline; click again to enter its Game Hub."));
    }

    // 4. Bottom Centered Collection Strip (Grimoire Library + Collectible Card Album)
    {
        const float bar_y = card_top + card_h + 18.0f;
        const float bar_h = 46.0f;
        const float bw_lib = 260.0f;
        const float bw_cards = 280.0f;
        const float total_bw = bw_lib + 16.0f + bw_cards;
        const float bx0 = area.left + (aw - total_bw) * 0.5f;
        const D2D1_RECT_F r_lib{bx0, bar_y, bx0 + bw_lib, bar_y + bar_h};
        const D2D1_RECT_F r_cards{r_lib.right + 16.0f, bar_y, r_lib.right + 16.0f + bw_cards, bar_y + bar_h};

        draw_button(rt, "quad_archives", r_lib,
                    nocturne::i18n::tr("launcher.hub.grimoire", "Grimoire Library"),
                    col_rgba(22, 18, 36, 0.90f), with_a(pal.border_hi, 0.72f), pal.accent, false, [this]() {
                        audio_.play(SoundCue::TabSwitch);
                        card_album_from_trilogy_ = true;
                        page_ = Page::Library;
                    });
        register_tooltip(r_lib, nocturne::i18n::tr("launcher.tooltip.grimoire",
            "Open the Grimoire Archives: manuals, lore compendiums, and strategy guides."));

        const std::string card_lbl = nocturne::i18n::tr("launcher.hub.cards", "Card Album") + " (" +
            std::to_string(card_collection_.unique_cards_owned()) + "/" +
            std::to_string(cards::catalog().size()) + ")";
        draw_button(rt, "quad_cards", r_cards, card_lbl,
                    col_rgba(28, 18, 34, 0.90f), with_a(pal.border_hi, 0.72f), pal.accent, false, [this]() {
                        audio_.play(SoundCue::TabSwitch);
                        card_collection_.reload_if_changed();
                        card_album_from_trilogy_ = true;
                        card_album_scroll_ = 0.0f;
                        card_inspect_id_.clear();
                        page_ = Page::CardAlbum;
                    });
        register_tooltip(r_cards, nocturne::i18n::tr("launcher.tooltip.cards",
            "Open your Collectible Card Binder, Deck Builder, and Judgment Ring Duel."));
    }
}

void LauncherApp::render_sidebar(ID2D1RenderTarget *rt, float h, const Palette &pal) {
    const GameProfile &prof = game_profile(active_game_);

    // Slim Left Sidebar background & divider
    if (ID2D1SolidColorBrush *br = solid_brush(rt, pal.sidebar_bg)) {
        rt->FillRectangle(D2D1::RectF(0, kTitlebarH, kSidebarW, h), br);
    }
    if (ID2D1SolidColorBrush *br = solid_brush(rt, with_a(pal.border, 0.45f))) {
        rt->DrawLine(D2D1::Point2F(kSidebarW, kTitlebarH), D2D1::Point2F(kSidebarW, h), br, 1.0f);
    }

    // 1. Top "<- Timeline" back button
    {
        const D2D1_RECT_F tr{10.0f, kTitlebarH + 12.0f, kSidebarW - 10.0f, kTitlebarH + 44.0f};
        const bool hov = (hovered_id_ == "nav_trilogy" || (gamepad_nav_active_ && focused_id_ == "nav_trilogy"));
        const D2D1_ROUNDED_RECT trr = D2D1::RoundedRect(tr, 8.0f, 8.0f);
        if (ID2D1SolidColorBrush *br = solid_brush(rt, hov ? pal.card_hover : col_rgba(20, 18, 32, 0.78f))) {
            rt->FillRoundedRectangle(trr, br);
        }
        if (ID2D1SolidColorBrush *br = solid_brush(rt, hov ? pal.border_hi : with_a(pal.border, 0.65f))) {
            rt->DrawRoundedRectangle(trr, br, hov ? 1.4f : 1.0f);
        }
        draw_text(rt, std::string("◀ ") + nocturne::i18n::tr("launcher.nav.timeline", "Timeline"),
                  fmt_body_, tr, hov ? col_rgba(255, 250, 236) : pal.accent,
                  DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        hits_.push_back({"nav_trilogy", tr, [this]() {
            audio_.play(SoundCue::TabSwitch);
            updates_page_active_ = false;
            return_to_trilogy();
        }, nullptr, false});
        register_tooltip(tr, nocturne::i18n::tr("launcher.tooltip.nav_timeline",
            "Return to the 1898-1929 Animus Timeline Hub to switch games."));
    }

    // Compact game badge
    draw_text(rt, prof.short_name, fmt_pill_,
              D2D1::RectF(12.0f, kTitlebarH + 52.0f, kSidebarW - 12.0f, kTitlebarH + 68.0f),
              pal.text_dim, DWRITE_TEXT_ALIGNMENT_CENTER);

    // 2. Main 5 Primary Navigation Items: Play, Saves, Mods & Packs, Co-op, Archives
    const bool is_archives_page = !updates_page_active_ &&
        (page_ == Page::Trophies || page_ == Page::RingDojo || page_ == Page::Library ||
         (page_ == Page::CardAlbum && !card_album_from_trilogy_));

    struct NavItem {
        const char *id;
        Page target;
        bool active;
        std::string label;
        std::string tip;
    };
    const NavItem nav[5] = {
        {"nav_play", Page::Home, !updates_page_active_ && page_ == Page::Home,
         nocturne::i18n::tr("launcher.nav.play", "Play"),
         nocturne::i18n::tr("launcher.tooltip.nav_play", "Game overview, quick launch, and playtime summary.")},
        {"nav_saves", Page::SavesMedia, !updates_page_active_ && page_ == Page::SavesMedia,
         nocturne::i18n::tr("launcher.nav.saves", "Saves"),
         nocturne::i18n::tr("launcher.tooltip.nav_saves", "Dedicated Save States, Area Autosave, Memory Card backups, and .zip bundles.")},
        {"nav_mods", Page::Tools, !updates_page_active_ && page_ == Page::Tools,
         nocturne::i18n::tr("launcher.nav.mods_packs", "Mods & Packs"),
         nocturne::i18n::tr("launcher.tooltip.nav_mods", "Gameplay Mods, HD Texture Packs, HD Video Packs, and 1-Click AI Upscalers.")},
        {"nav_coop", Page::Coop, !updates_page_active_ && page_ == Page::Coop,
         nocturne::i18n::tr("launcher.nav.coop", "Co-op"),
         nocturne::i18n::tr("launcher.tooltip.nav_coop", "2-4P Online & LAN Turn-Authority Co-op Lobby and Public Room Browser.")},
        {"nav_archives", Page::Trophies, is_archives_page,
         nocturne::i18n::tr("launcher.nav.archives", "Archives"),
         nocturne::i18n::tr("launcher.tooltip.nav_archives", "Trophies, Screenshots Gallery, Judgment Ring Dojo, Grimoire Library, and Card Album.")},
    };

    float y = kTitlebarH + 78.0f;
    for (int i = 0; i < 5; ++i) {
        const bool active = nav[i].active;
        const bool hov = (hovered_id_ == nav[i].id || (gamepad_nav_active_ && focused_id_ == nav[i].id));
        const D2D1_RECT_F r{10.0f, y, kSidebarW - 10.0f, y + 38.0f};
        const D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(r, 8.0f, 8.0f);
        if (active) {
            fill_hgrad_rounded(rt, rr, with_a(pal.accent_crimson, 0.48f), with_a(pal.accent, 0.22f));
            if (ID2D1SolidColorBrush *br = solid_brush(rt, pal.border_hi)) {
                rt->DrawRoundedRectangle(rr, br, 1.3f);
                rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(r.left + 2, r.top + 6, r.left + 5, r.bottom - 6), 2, 2), br);
            }
        } else if (hov) {
            if (ID2D1SolidColorBrush *br = solid_brush(rt, pal.card_hover)) {
                rt->FillRoundedRectangle(rr, br);
            }
        }
        draw_text(rt, nav[i].label, fmt_body_, D2D1::RectF(r.left + 14.0f, r.top, r.right - 8.0f, r.bottom),
                  active ? col_rgba(255, 248, 232) : pal.text,
                  DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        const Page target = nav[i].target;
        hits_.push_back({nav[i].id, r, [this, target]() {
            audio_.play(SoundCue::TabSwitch);
            updates_page_active_ = false;
            armed_delete_slot_ = -1;
            coop_edit_field_ = 0;
            if (target == Page::SavesMedia) {
                saves_subtab_ = 0;
                media_scroll_ = 0.0f;
            } else if (target == Page::Tools) {
                tools_subtab_ = 1;  // Always open directly into Mods & Packs
            } else if (target == Page::Coop && !coop_net_.is_open()) {
                coop_net_.open(0, true);
            }
            page_ = target;
        }, nullptr, false});
        register_tooltip(r, nav[i].tip);
        y += 44.0f;
    }

    // 3. Compact Trophy Progress Strip above bottom utility bar
    {
        const D2D1_RECT_F card{10.0f, h - 134.0f, kSidebarW - 10.0f, h - 68.0f};
        if (ID2D1SolidColorBrush *br = solid_brush(rt, pal.card_bg)) {
            rt->FillRoundedRectangle(D2D1::RoundedRect(card, 8, 8), br);
        }
        if (ID2D1SolidColorBrush *br = solid_brush(rt, with_a(pal.border, 0.50f))) {
            rt->DrawRoundedRectangle(D2D1::RoundedRect(card, 8, 8), br, 1.0f);
        }
        const int tot = static_cast<int>(state_.trophies.size());
        const int pct = tot > 0 ? (state_.trophies_unlocked * 100 / tot) : 0;
        draw_text(rt, std::to_string(state_.trophies_unlocked) + "/" + std::to_string(tot) + " (" + std::to_string(pct) + "%)",
                  fmt_small_, D2D1::RectF(card.left + 8, card.top + 8, card.right - 8, card.top + 24), pal.accent,
                  DWRITE_TEXT_ALIGNMENT_CENTER);
        const D2D1_RECT_F pb{card.left + 10, card.top + 28, card.right - 10, card.top + 34};
        if (ID2D1SolidColorBrush *br = solid_brush(rt, col_rgba(24, 24, 40))) {
            rt->FillRoundedRectangle(D2D1::RoundedRect(pb, 3, 3), br);
        }
        if (tot > 0 && state_.trophies_unlocked > 0) {
            const float fw = std::max(6.0f, (pb.right - pb.left) * static_cast<float>(state_.trophies_unlocked) / static_cast<float>(tot));
            fill_hgrad_rounded(rt, D2D1::RoundedRect(D2D1::RectF(pb.left, pb.top, pb.left + fw, pb.bottom), 3, 3),
                               pal.accent_crimson, pal.accent);
        }
        draw_text(rt, format_playtime(static_cast<float>(state_.playtime.effective_total_seconds)),
                  fmt_small_, D2D1::RectF(card.left + 8, card.top + 40, card.right - 8, card.bottom - 6),
                  pal.text_dim, DWRITE_TEXT_ALIGNMENT_CENTER);
    }

    // 4. Bottom-Left Compact Icon Utility Bar: [↻ Updates]  [⚙ Settings]
    const float util_y = h - 56.0f;
    const float util_w = (kSidebarW - 28.0f) * 0.5f;
    const D2D1_RECT_F r_upd{10.0f, util_y, 10.0f + util_w, util_y + 42.0f};
    const D2D1_RECT_F r_set{r_upd.right + 8.0f, util_y, kSidebarW - 10.0f, util_y + 42.0f};

    bool has_update_badge = false;
    {
        std::lock_guard<std::mutex> lk(update_mu_);
        has_update_badge = update_info_.checked && update_info_.ok && update_info_.update_available;
    }
    const bool has_vu1_badge = (active_game_ != GameId::Koudelka && state_.vu1_cache.unbaked_count > 0);

    const bool upd_active = updates_page_active_;
    draw_button(rt, "nav_updates_icon", r_upd, "↻",
                upd_active ? with_a(pal.accent_crimson, 0.72f) : pal.card_bg,
                upd_active ? pal.border_hi : pal.border,
                upd_active ? col_rgba(255, 250, 236) : pal.accent, false, [this]() {
                    audio_.play(SoundCue::TabSwitch);
                    updates_page_active_ = true;
                    page_ = Page::Tools;
                });
    if (has_update_badge) {
        if (ID2D1SolidColorBrush *dot = solid_brush(rt, pal.warn)) {
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(r_upd.right - 9.0f, r_upd.top + 9.0f), 4.5f, 4.5f), dot);
        }
    }
    register_tooltip(r_upd, has_update_badge
        ? nocturne::i18n::tr("launcher.tooltip.nav_updates_avail", "Updates Available! Click to view channel status and Quick Update.")
        : nocturne::i18n::tr("launcher.tooltip.nav_updates", "Updates & Setup: switch Stable/Nightly channel, check GitHub, or run Setup Wizard."));

    const bool set_active = (!updates_page_active_ && page_ == Page::Settings);
    draw_button(rt, "nav_settings_gear", r_set, "⚙",
                set_active ? with_a(pal.accent_crimson, 0.72f) : pal.card_bg,
                set_active ? pal.border_hi : pal.border,
                set_active ? col_rgba(255, 250, 236) : pal.accent, false, [this]() {
                    audio_.play(SoundCue::TabSwitch);
                    updates_page_active_ = false;
                    page_ = Page::Settings;
                    settings_scroll_ = 0.0f;
                });
    if (has_vu1_badge) {
        if (ID2D1SolidColorBrush *dot = solid_brush(rt, pal.accent)) {
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(r_set.right - 9.0f, r_set.top + 9.0f), 4.5f, 4.5f), dot);
        }
    }
    register_tooltip(r_set, has_vu1_badge
        ? nocturne::i18n::tr("launcher.tooltip.nav_settings_vu1", "Settings & Maintenance (new captured VU1 battle effects ready to bake in Advanced).")
        : nocturne::i18n::tr("launcher.tooltip.nav_settings", "Settings: Graphics, Post-FX, Gameplay & Launcher, and Advanced Maintenance."));
}

}  // namespace launcher

#endif
