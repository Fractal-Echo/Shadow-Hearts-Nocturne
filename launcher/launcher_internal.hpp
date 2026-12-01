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
#endif

}  // namespace launcher
