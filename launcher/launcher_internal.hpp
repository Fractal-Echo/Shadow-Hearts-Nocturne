#pragma once

#include "launcher_app.hpp"
#include "../host/i18n.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

#ifdef _WIN32
#include <shellapi.h>
#include <shobjidl.h>
#ifdef DrawText
#undef DrawText
#endif
#endif

namespace launcher {

inline constexpr float kWinW = 1220.0f;
inline constexpr float kWinH = 740.0f;
inline constexpr float kTitlebarH = 44.0f;
inline constexpr float kSidebarW = 156.0f;
inline constexpr float kPi = 3.14159265358979323846f;

#ifdef _WIN32
inline std::wstring utf8_to_wide(const std::string &s) {
    if (s.empty()) return {};
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) return {};
    std::wstring w(static_cast<std::size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), w.data(), n);
    return w;
}

inline D2D1_COLOR_F col_rgba(int r, int g, int b, float a = 1.0f) {
    return D2D1::ColorF(static_cast<float>(r) / 255.0f, static_cast<float>(g) / 255.0f,
                        static_cast<float>(b) / 255.0f, std::clamp(a, 0.0f, 1.0f));
}

inline D2D1_COLOR_F from_u32(std::uint32_t c, float alpha_mul = 1.0f) {
    return D2D1::ColorF(static_cast<float>(c & 255u) / 255.0f,
                        static_cast<float>((c >> 8) & 255u) / 255.0f,
                        static_cast<float>((c >> 16) & 255u) / 255.0f,
                        std::clamp((static_cast<float>((c >> 24) & 255u) / 255.0f) * alpha_mul, 0.0f, 1.0f));
}

inline D2D1_COLOR_F with_a(D2D1_COLOR_F c, float a) {
    c.a = std::clamp(a, 0.0f, 1.0f);
    return c;
}

inline D2D1_COLOR_F lerp_col(D2D1_COLOR_F a, D2D1_COLOR_F b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    return D2D1::ColorF(a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t,
                        a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t);
}

inline bool pt_in(D2D1_RECT_F r, float x, float y) {
    return x >= r.left && x <= r.right && y >= r.top && y <= r.bottom;
}

inline void fill_hgrad_rounded(ID2D1RenderTarget *rt, D2D1_ROUNDED_RECT rr, D2D1_COLOR_F c0, D2D1_COLOR_F c1) {
    D2D1_GRADIENT_STOP stops[2] = {{0.0f, c0}, {1.0f, c1}};
    ID2D1GradientStopCollection *gsc = nullptr;
    if (SUCCEEDED(rt->CreateGradientStopCollection(stops, 2, &gsc)) && gsc) {
        ID2D1LinearGradientBrush *br = nullptr;
        const auto props = D2D1::LinearGradientBrushProperties(
            D2D1::Point2F(rr.rect.left, rr.rect.top), D2D1::Point2F(rr.rect.right, rr.rect.bottom));
        if (SUCCEEDED(rt->CreateLinearGradientBrush(props, gsc, &br)) && br) {
            rt->FillRoundedRectangle(rr, br);
            br->Release();
        }
        gsc->Release();
    }
}

inline void fill_radial_glow(ID2D1RenderTarget *rt, float cx, float cy, float rx, float ry, D2D1_COLOR_F center, D2D1_COLOR_F edge) {
    D2D1_GRADIENT_STOP stops[2] = {{0.0f, center}, {1.0f, edge}};
    ID2D1GradientStopCollection *gsc = nullptr;
    if (SUCCEEDED(rt->CreateGradientStopCollection(stops, 2, &gsc)) && gsc) {
        ID2D1RadialGradientBrush *br = nullptr;
        const auto props = D2D1::RadialGradientBrushProperties(D2D1::Point2F(cx, cy), D2D1::Point2F(0, 0), rx, ry);
        if (SUCCEEDED(rt->CreateRadialGradientBrush(props, gsc, &br)) && br) {
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), rx, ry), br);
            br->Release();
        }
        gsc->Release();
    }
}

// Crisp Direct2D vector country flag icons for all supported languages (zero external image assets)
inline void draw_flag_icon(ID2D1RenderTarget *rt, D2D1_RECT_F r, const std::string &code) {
    const float w = r.right - r.left;
    const float h = r.bottom - r.top;
    auto fill_r = [&](D2D1_RECT_F rr, D2D1_COLOR_F c) {
        ID2D1SolidColorBrush *b = nullptr;
        if (SUCCEEDED(rt->CreateSolidColorBrush(c, &b)) && b) {
            rt->FillRectangle(rr, b);
            b->Release();
        }
    };
    rt->PushAxisAlignedClip(r, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    if (code == "es") {
        fill_r(D2D1::RectF(r.left, r.top, r.right, r.top + h * 0.25f), col_rgba(198, 28, 36));
        fill_r(D2D1::RectF(r.left, r.top + h * 0.25f, r.right, r.top + h * 0.75f), col_rgba(244, 196, 36));
        fill_r(D2D1::RectF(r.left, r.top + h * 0.75f, r.right, r.bottom), col_rgba(198, 28, 36));
    } else if (code == "it") {
        fill_r(D2D1::RectF(r.left, r.top, r.left + w / 3.0f, r.bottom), col_rgba(0, 146, 70));
        fill_r(D2D1::RectF(r.left + w / 3.0f, r.top, r.left + w * 2.0f / 3.0f, r.bottom), col_rgba(248, 248, 248));
        fill_r(D2D1::RectF(r.left + w * 2.0f / 3.0f, r.top, r.right, r.bottom), col_rgba(206, 43, 55));
    } else if (code == "fr") {
        fill_r(D2D1::RectF(r.left, r.top, r.left + w / 3.0f, r.bottom), col_rgba(0, 85, 164));
        fill_r(D2D1::RectF(r.left + w / 3.0f, r.top, r.left + w * 2.0f / 3.0f, r.bottom), col_rgba(248, 248, 248));
        fill_r(D2D1::RectF(r.left + w * 2.0f / 3.0f, r.top, r.right, r.bottom), col_rgba(239, 65, 53));
    } else if (code == "de") {
        fill_r(D2D1::RectF(r.left, r.top, r.right, r.top + h / 3.0f), col_rgba(18, 18, 22));
        fill_r(D2D1::RectF(r.left, r.top + h / 3.0f, r.right, r.top + h * 2.0f / 3.0f), col_rgba(221, 0, 0));
        fill_r(D2D1::RectF(r.left, r.top + h * 2.0f / 3.0f, r.right, r.bottom), col_rgba(255, 206, 0));
    } else if (code == "pt-BR" || code == "pt-br") {
        fill_r(r, col_rgba(0, 155, 58));
        fill_r(D2D1::RectF(r.left + w * 0.22f, r.top + h * 0.22f, r.right - w * 0.22f, r.bottom - h * 0.22f), col_rgba(254, 223, 0));
        ID2D1SolidColorBrush *b = nullptr;
        if (SUCCEEDED(rt->CreateSolidColorBrush(col_rgba(0, 39, 118), &b)) && b) {
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(r.left + w * 0.5f, r.top + h * 0.5f), h * 0.22f, h * 0.22f), b);
            b->Release();
        }
    } else if (code == "ja") {
        fill_r(r, col_rgba(248, 248, 248));
        ID2D1SolidColorBrush *b = nullptr;
        if (SUCCEEDED(rt->CreateSolidColorBrush(col_rgba(188, 0, 45), &b)) && b) {
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(r.left + w * 0.5f, r.top + h * 0.5f), h * 0.28f, h * 0.28f), b);
            b->Release();
        }
    } else {
        // Default: US/English stripes + blue canton
        fill_r(r, col_rgba(245, 245, 248));
        for (int s = 0; s < 7; s += 2) {
            fill_r(D2D1::RectF(r.left, r.top + h * static_cast<float>(s) / 7.0f,
                               r.right, r.top + h * static_cast<float>(s + 1) / 7.0f), col_rgba(186, 30, 46));
        }
        fill_r(D2D1::RectF(r.left, r.top, r.left + w * 0.44f, r.top + h * 0.54f), col_rgba(24, 52, 118));
    }
    rt->PopAxisAlignedClip();
    ID2D1SolidColorBrush *bdr = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(col_rgba(230, 215, 180, 0.72f), &bdr)) && bdr) {
        rt->DrawRectangle(r, bdr, 1.0f);
        bdr->Release();
    }
}

// Vector Bell icon; when muted (!enabled), draws a circle + diagonal slash cancel sign over it
inline void draw_bell_icon(ID2D1RenderTarget *rt, D2D1_RECT_F r, bool enabled, D2D1_COLOR_F bell_col, D2D1_COLOR_F cancel_col) {
    const float cx = (r.left + r.right) * 0.5f;
    const float cy = (r.top + r.bottom) * 0.5f;
    const float sz = std::min(r.right - r.left, r.bottom - r.top) * 0.42f;
    ID2D1SolidColorBrush *b = nullptr;
    if (SUCCEEDED(rt->CreateSolidColorBrush(bell_col, &b)) && b) {
        // Bell dome + body + flared rim + clapper
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy - sz * 0.22f), sz * 0.56f, sz * 0.56f), b);
        rt->FillRectangle(D2D1::RectF(cx - sz * 0.56f, cy - sz * 0.22f, cx + sz * 0.56f, cy + sz * 0.36f), b);
        rt->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx - sz * 0.78f, cy + sz * 0.26f, cx + sz * 0.78f, cy + sz * 0.48f), 2.5f, 2.5f), b);
        rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy + sz * 0.64f), sz * 0.20f, sz * 0.20f), b);
        b->Release();
    }
    if (!enabled) {
        if (SUCCEEDED(rt->CreateSolidColorBrush(cancel_col, &b)) && b) {
            const float cr = sz * 0.96f;
            rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), cr, cr), b, 2.1f);
            const float d = cr * 0.68f;
            rt->DrawLine(D2D1::Point2F(cx - d, cy - d), D2D1::Point2F(cx + d, cy + d), b, 2.2f);
            b->Release();
        }
    }
}
#endif

}  // namespace launcher
