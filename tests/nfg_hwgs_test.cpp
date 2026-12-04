#include "nfg_hwgs.hpp"

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace {

int g_fails = 0;

void check(bool cond, const char *msg) {
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_fails;
    }
}

std::array<std::uint32_t, 40> make_setup(std::uint32_t fpsm = 0x01u,
                                         std::uint32_t tpsm = 0x1Bu,
                                         bool textured = true,
                                         bool abe = true,
                                         std::uint32_t alpha_word = 0x44u,  // (Cs - Cd) * As + Cd
                                         bool ate = true,
                                         std::uint32_t atst = 5u,           // GEQUAL
                                         std::uint32_t afail = 3u,          // RGB_ONLY
                                         bool colclamp = true,
                                         std::uint32_t fbmsk = 0u,
                                         bool date = false,
                                         std::uint32_t scanmsk = 0u) {
    std::array<std::uint32_t, 40> w{};
    std::uint32_t flags = 0;
    if (textured) flags |= 2u;
    if (abe) flags |= 8u;
    if (ate) flags |= 64u;
    if (date) flags |= 128u;
    if (colclamp) flags |= 2048u;
    w[0] = flags;
    w[3] = fpsm;
    w[4] = fbmsk;
    w[7] = (atst & 7u) | ((afail & 3u) << 4) | ((alpha_word & 0xFFu) << 12) | ((scanmsk & 3u) << 28);
    w[14] = tpsm;
    return w;
}

}  // namespace

int main() {
    using namespace ps2::gs::gpu::nfg_hwgs;

    // 1. Default opt-in gate stays OFF when NFG_HWGS is unset.
    if (!std::getenv("NFG_HWGS")) {
        check(!enabled(), "NFG_HWGS defaults to disabled when unset");
    }
    check(!active(), "active() is false before WebGPU init");

    // 2. Shadow Hearts primary 3D case: CT24 + T8H (self-read safe!) + GEQUAL / RGB_ONLY -> HwTwoPassRgbOnly
    {
        const auto w = make_setup(/*fpsm=*/0x01u, /*tpsm=*/0x1Bu, true, true, 0x44u, true, 5u, 3u);
        const auto cls = classify_setup(w.data(), /*tri*/0u, /*overlaps_color_fb=*/true);
        check(cls.route == Route::HwTwoPassRgbOnly, "CT24 + T8H + GEQUAL/RGB_ONLY routes to HwTwoPassRgbOnly");
        check(cls.reason == FallbackReason::None, "CT24 + T8H has no fallback reason");
    }

    // 3. CT24 + T4HL / T4HH high-bit formats also safe on self-read
    {
        const auto w_hl = make_setup(0x01u, 0x24u, true, true, 0x44u, true, 5u, 0u);
        check(classify_setup(w_hl.data(), 0u, true).route == Route::HwSinglePass, "CT24 + T4HL self-read safe");
        const auto w_hh = make_setup(0x01u, 0x2Cu, true, true, 0x44u, true, 5u, 0u);
        check(classify_setup(w_hh.data(), 0u, true).route == Route::HwSinglePass, "CT24 + T4HH self-read safe");
    }

    // 4. Real color self-read (CT24 fb + CT32 tex overlap) falls back cleanly
    {
        const auto w = make_setup(0x01u, 0x00u, true, true, 0x44u, false);
        const auto cls = classify_setup(w.data(), 1u, /*overlaps_color_fb=*/true);
        check(cls.route == Route::PainterFallback, "CT24 + CT32 color self-read triggers fallback");
        check(cls.reason == FallbackReason::SelfReadColor, "Fallback reason is SelfReadColor");
    }

    // 5. FTNW/SH1 ATST=NEVER, AFAIL=FB_ONLY routes to HwColorOnly
    {
        const auto w = make_setup(0x01u, 0x13u, true, true, 0x44u, true, /*NEVER*/0u, /*FB_ONLY*/1u);
        const auto cls = classify_setup(w.data(), 0u, false);
        check(cls.route == Route::HwColorOnly, "NEVER + FB_ONLY routes to HwColorOnly");
    }

    // 6. Standard unsupported PS2 hardware cases fall back cleanly
    {
        const auto w_date = make_setup(0x00u, 0x13u, true, true, 0x44u, false, 0u, 0u, true, 0u, /*date=*/true);
        check(classify_setup(w_date.data(), 0u, false).reason == FallbackReason::Date, "DATE falls back");

        const auto w_mask = make_setup(0x00u, 0x13u, true, true, 0x44u, false, 0u, 0u, true, /*fbmsk=*/0x00FFFFFFu);
        check(classify_setup(w_mask.data(), 0u, false).reason == FallbackReason::FbMask, "Partial FBMSK falls back");

        const auto w_ad = make_setup(0x00u, 0x13u, true, true, /*C=1 (Ad)*/0x54u, false);
        check(classify_setup(w_ad.data(), 0u, false).reason == FallbackReason::Blend, "Ad blend falls back");

        const auto w_wrap = make_setup(0x00u, 0x13u, true, true, 0x44u, false, 0u, 0u, /*colclamp=*/false);
        check(classify_setup(w_wrap.data(), 0u, false).reason == FallbackReason::Blend, "Color wrap blend falls back");

        const auto w_line = make_setup();
        check(classify_setup(w_line.data(), /*line*/2u, false).reason == FallbackReason::PrimType, "Line falls back");
        check(classify_setup(w_line.data(), /*point*/3u, false).reason == FallbackReason::PrimType, "Point falls back");

        const auto w_zbonly = make_setup(0x01u, 0x13u, true, true, 0x44u, true, 5u, /*ZB_ONLY*/2u);
        check(classify_setup(w_zbonly.data(), 0u, false).reason == FallbackReason::AlphaFailZbOnly, "ZB_ONLY falls back");
    }

    // 7. Stats aggregation check
    reset_stats();
    record_batch({Route::HwTwoPassRgbOnly, FallbackReason::None}, 8000);
    record_batch({Route::HwColorOnly, FallbackReason::None}, 900);
    record_batch({Route::PainterFallback, FallbackReason::SelfReadColor}, 100);
    const Stats s = stats();
    check(s.batches_total == 3 && s.batches_hw == 2 && s.batches_fallback == 1, "Stats batch counts match");
    check(s.shapes_total == 9000 && s.shapes_hw_twopass == 8000 && s.shapes_hw_color_only == 900 && s.shapes_fallback == 100,
          "Stats shape counts match");
    check(s.fallback_by_reason[static_cast<std::size_t>(FallbackReason::SelfReadColor)] == 100,
          "Fallback reason counter matches");

    // 8. Pure CPU vertex unpacker (triangle + sprite records)
    {
        auto f2bits = [](float f) {
            std::uint32_t bits = 0;
            std::memcpy(&bits, &f, sizeof(bits));
            return bits;
        };
        auto st = make_setup();
        st[23] = 0x00FFFFFFu;  // Z24 max

        std::array<std::uint32_t, 56> prims{};
        // Prim 0: Triangle (kind=0)
        prims[0] = 0u;
        prims[1] = 0u;
        prims[4] = f2bits(10.0f); prims[5] = f2bits(20.0f);
        prims[6] = f2bits(30.0f); prims[7] = f2bits(40.0f);
        prims[8] = f2bits(50.0f); prims[9] = f2bits(60.0f);
        prims[11] = 0x0080FF00u;  // fog: 0, 255, 128
        prims[12] = 0x800000FFu;  // v0 RGBA = (255,0,0,128)
        prims[13] = 0x8000FF00u;  // v1 RGBA = (0,255,0,128)
        prims[14] = 0x80FF0000u;  // v2 RGBA = (0,0,255,128)
        prims[15] = f2bits(16.0f); prims[16] = f2bits(32.0f); prims[17] = f2bits(1.0f);
        prims[24] = 0x00FFFFFFu;  // z0 = max -> 1.0f

        // Prim 1: Sprite (kind=1)
        const std::size_t off = 28u;
        prims[off + 0] = 0u;
        prims[off + 1] = 1u;
        prims[off + 4] = f2bits(100.0f); prims[off + 5] = f2bits(200.0f);
        prims[off + 6] = f2bits(64.0f);  prims[off + 7] = f2bits(32.0f);
        prims[off + 13] = 0x80FFFFFFu;  // sprite color from v1
        prims[off + 15] = f2bits(0.0f);  prims[off + 16] = f2bits(0.0f);  prims[off + 17] = f2bits(1.0f);
        prims[off + 18] = f2bits(64.0f); prims[off + 19] = f2bits(32.0f); prims[off + 20] = f2bits(1.0f);
        prims[off + 24] = 0x00800000u;

        std::vector<HwgsVertex> verts;
        const std::size_t added = unpack_batch_vertices(prims.data(), 2u, st.data(), 40u, verts);
        check(added == 9u && verts.size() == 9u, "Triangle (3) + Sprite (6) unpacks 9 vertices");
        check(verts[0].x == 10.0f && verts[0].y == 20.0f && verts[0].z > 0.999f, "Triangle v0 xy/z matches");
        check(verts[0].r > 0.99f && verts[0].a > 0.99f && verts[0].fog == 0.0f, "Triangle v0 color/fog matches");
        check(verts[3].x == 100.0f && verts[4].x == 164.0f && verts[5].y == 232.0f, "Sprite corners unpack cleanly");
        check(verts[8].s == 0.0f && verts[8].t == 32.0f, "Sprite UV interpolates across quad corners");
    }

    // 9. Diagnostic Markdown serializer for in-game F1 Bug Snapshots
    {
        const std::string md = format_diagnostic_markdown();
        check(md.find("## NFG-HWGS Diagnostics") != std::string::npos, "Diagnostic markdown has NFG-HWGS header");
        check(md.find("self_read_color=100") != std::string::npos, "Diagnostic markdown reports fallback breakdown");
        check(md.find("twopass_rgbonly=8000") != std::string::npos, "Diagnostic markdown reports shape routing");
    }

    if (g_fails == 0) {
        std::printf("nfg_hwgs_test: ALL PASSED\n");
        return 0;
    }
    return 1;
}
