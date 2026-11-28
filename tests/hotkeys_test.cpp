#include "../host/hotkeys.hpp"

#include <cassert>
#include <cstdio>

int main() {
    using namespace nocturne::hotkeys;

    // 1. Defaults (L3 = FFW Toggle, R3 = FFW Hold, Start+Select = Menu)
    HotkeyConfig cfg;
    assert(cfg.menu_pad == (kStart | kSelect));
    assert(cfg.ffw_toggle_pad == kL3);
    assert(cfg.ffw_hold_pad == kR3);
    assert(format_pad_chord(cfg.menu_pad) == "Start+Select");
    assert(format_pad_chord(cfg.ffw_toggle_pad) == "L3");
    assert(format_pad_chord(cfg.ffw_hold_pad) == "R3");

    // 2. Arbitrary multi-button chord parsing & formatting (2, 3, and 6 buttons!)
    const std::uint16_t c2 = parse_pad_chord("L2+R2");
    assert(c2 == (kL2 | kR2));
    assert(format_pad_chord(c2) == "L2+R2");

    const std::uint16_t c3 = parse_pad_chord("LB+LT+X");
    assert(c3 == (kL1 | kL2 | kCross));
    assert(format_pad_chord(c3) == "L1+L2+Cross");

    const std::uint16_t c6 = parse_pad_chord("L1+L2+R1+R2+Start+Select");
    assert(c6 == (kL1 | kL2 | kR1 | kR2 | kStart | kSelect));
    assert(format_pad_chord(c6) == "L1+L2+R1+R2+Start+Select");
    assert(pad_chord_active(c6, c6));
    assert(!pad_chord_active(static_cast<std::uint16_t>(c6 & ~kR2), c6));

    // 3. Peak-chord capture state machine (press LB, add LT, add Cross, release Cross -> commits LB+LT+Cross)
    PadChordCapture cap;
    cap.begin();
    std::uint16_t committed = 0u;
    assert(!cap.step(kL1, committed));
    assert(!cap.step(kL1 | kL2, committed));
    assert(!cap.step(kL1 | kL2 | kCross, committed));
    assert(cap.step(kL1 | kL2, committed));
    assert(committed == (kL1 | kL2 | kCross));
    assert(!cap.active);

    // 4. INI parsing including "None" unbind
    apply_ini_setting(cfg, "hotkey_menu_pad", "L2+R2");
    apply_ini_setting(cfg, "hotkey_ffw_hold_pad", "None");
    apply_ini_setting(cfg, "hotkey_ffw_toggle_kb", "Ctrl+Shift+A");
    assert(cfg.menu_pad == (kL2 | kR2));
    assert(cfg.ffw_hold_pad == 0u);
    assert(cfg.ffw_toggle_kb == "Ctrl+Shift+A");

    // 5. Full keys.ini text parsing
    HotkeyConfig from_ini;
    parse_ini_text("# comment\nhotkey_menu_pad = L1+L2+R1+R2+Start+Select\nhotkey_ffw_toggle_pad = R3\nhotkey_ffw_hold_pad = L3\n", from_ini);
    assert(from_ini.menu_pad == (kL1 | kL2 | kR1 | kR2 | kStart | kSelect));
    assert(from_ini.ffw_toggle_pad == kR3);
    assert(from_ini.ffw_hold_pad == kL3);

    std::printf("hotkeys_test: ALL PASSED\n");
    return 0;
}
