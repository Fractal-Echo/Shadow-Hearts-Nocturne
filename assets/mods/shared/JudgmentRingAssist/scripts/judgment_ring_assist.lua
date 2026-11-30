-- Judgment Ring Assist (Shadow Hearts Trilogy — All Rings)
-- Supports:
--   * Ring needle speed scaling (100% / 75% / 50% / 25%) at native 60 FPS + normal audio
--   * Hit area & Strike area width scaling (increase or decrease, overlap-safe)
--   * Auto-Ring: Off / Always Hit / Always Strike (works on 1-hit, multi-hit, shop & lottery rings)
--   * Achievements are automatically paused while this mod is enabled (pauses_achievements: true)
--   * Automatically suspended in online Co-op (coop_safe: false)

local SPEED_FACTORS = { [0] = 1.0, [1] = 0.75, [2] = 0.50, [3] = 0.25 }
local SPEED_LABELS  = { [0] = "100%", [1] = "75%", [2] = "50%", [3] = "25%" }
local AUTO_LABELS   = { [0] = "Off", [1] = "Auto-Hit", [2] = "Auto-Strike" }

-- Verified live CRing layouts in EE RAM:
--   SH1           (SLUS-20347)            — signature "Ch" @ 0x004CAE40, CRing vtable 0x004D4A60 (fast-path 0x00AEBD60)
--   SH2: Covenant (SLUS-21041/21044 + DC) — signature "BTL0" @ 0x00100120, CRing* pair @ 0x0043FD38/0x0043FD3C
--   SH3: FTNW     (SLUS-21326)            — signature "BTL " @ 0x00100D40, CRing* pair @ 0x003C868C/0x003C8690
local SH1_VTABLE     = 0x004D4A60
local SH1_FAST_OBJ   = 0x00AEBD60
local sh1_cached_obj = 0
local sh1_scan_cd    = 0
local sh1_last_start = -1
local sh1_fired_start = -1
local sh1_speed_patched = false

local PROFILES = {
    sh1 = {
        is_sh1         = true,
        sig_addr       = 0x004CAE40, -- "Changchun"
        rev_base_off   = 0x06C,      -- f32: seconds per 360 deg revolution (1.6f)
        rev_cur_off    = 0x070,      -- f32: active seconds per revolution (1.6f)
        needle_off     = 0x074,      -- f32: current needle angle in degrees (0..360)
        sec_start_off  = 0x026,      -- s16: active sector start angle (deg)
        sec_hit_off    = 0x028,      -- s16: active sector hit width (deg)
        sec_strike_off = 0x02C,      -- s16: active sector strike width (deg)
    },
    sh2 = {
        sig_addr       = 0x00100120,
        sig_val        = 0x304C5442, -- "BTL0"
        ptr0           = 0x0043FD38,
        ptr1           = 0x0043FD3C,
        state_off      = 0x046,      -- u8: 3=intro, 4=spinning, 6=ended
        rev_base_off   = 0x0B4,      -- f32: seconds per 360 deg revolution
        rev_cur_off    = 0x0BC,      -- f32: active seconds per revolution
        count_off      = 0x0FC,      -- u32: active sector count (1..12)
        sec_primary    = 0x100,      -- primary sector array (stride 0x24)
        sec_working    = 0x2B0,      -- working/render sector array (stride 0x24)
        sec_stride     = 0x24,
        needle_off     = 0x4AC,      -- f32: current needle angle in degrees (-180..180 or 0..360)
    },
    sh3 = {
        sig_addr       = 0x00100D40,
        sig_val        = 0x204C5442, -- "BTL "
        ptr0           = 0x003C868C,
        ptr1           = 0x003C8690,
        state_off      = 0x045,      -- u8: 3=intro, 4=spinning, 6=ended
        rev_base_off   = 0x114,      -- f32: seconds per 360 deg revolution
        rev_cur_off    = 0x11C,      -- f32: active seconds per revolution
        count_off      = 0x158,      -- u32: active sector count (1..12)
        sec_primary    = 0x15C,      -- primary sector array (stride 0x24)
        sec_working    = 0x30C,      -- working/render sector array (stride 0x24)
        sec_stride     = 0x24,
        needle_off     = 0x508,      -- f32: current needle angle in degrees (-180..180 or 0..360)
    },
}

local active_profile = nil
local ring_was_active = false
local ring_patched = false
local ring_last_state = -1
local ring_fired = {}
local press_hold = 0
local press_cooldown = 0
local prev_needle_deg = nil

local function read_s16(addr)
    local v = read_u16(addr)
    if v >= 32768 then return v - 65536 end
    return v
end

local function write_s16(addr, v)
    local iv = floor(v + 0.5)
    if iv < 0 then iv = iv + 65536 end
    write_u16(addr, iv % 65536)
end

local function norm_deg(a)
    a = a % 360.0
    if a < 0.0 then a = a + 360.0 end
    return a
end

local function detect_profile()
    if read_u8(0x004CAE40) == 0x43 and read_u8(0x004CAE41) == 0x68 then
        return PROFILES.sh1
    end
    for k, p in pairs(PROFILES) do
        if not p.is_sh1 and read_u32(p.sig_addr) == p.sig_val then
            return p
        end
    end
    return nil
end

local function is_valid_sh1_ring(obj)
    if obj < 0x00500000 or obj >= 0x01E00000 or (obj % 4) ~= 0 then return false end
    if read_u32(obj) ~= SH1_VTABLE then return false end
    local rev = read_f32(obj + 0x070)
    return rev > 0.15 and rev < 20.0
end

local function get_active_sh1_obj()
    if sh1_cached_obj ~= 0 and is_valid_sh1_ring(sh1_cached_obj) then
        return sh1_cached_obj
    end
    if is_valid_sh1_ring(SH1_FAST_OBJ) then
        sh1_cached_obj = SH1_FAST_OBJ
        return sh1_cached_obj
    end
    if sh1_scan_cd > 0 then
        sh1_scan_cd = sh1_scan_cd - 1
        return 0
    end
    sh1_scan_cd = 15
    local found = scan_bytes("60 4A 4D 00", 0x00800000, 0x01400000)
    if found and found > 0 and is_valid_sh1_ring(found) then
        sh1_cached_obj = found
        return found
    end
    return 0
end

local function tick_sh1(p)
    local obj = get_active_sh1_obj()
    if obj == 0 then
        sh1_speed_patched = false
        sh1_last_start = -1
        sh1_fired_start = -1
        press_cooldown = 0
        prev_needle_deg = nil
        return
    end

    local raw_angle = read_f32(obj + p.needle_off)
    if raw_angle ~= raw_angle then return end -- NaN guard
    local spinning = (raw_angle > 0.01 and raw_angle < 360.0)

    if not spinning then
        sh1_speed_patched = false
        sh1_last_start = -1
        sh1_fired_start = -1
        press_cooldown = 0
        prev_needle_deg = nil
        return
    end

    -- 1) Patch SH1 needle revolution time once per ring spin
    if not sh1_speed_patched then
        local spd_idx = clamp(floor(get_setting("ring_speed", 0) + 0.5), 0, 3)
        local speed_factor = SPEED_FACTORS[spd_idx] or 1.0
        if speed_factor < 0.999 then
            local rev = read_f32(obj + p.rev_cur_off)
            if rev > 0.15 and rev < 12.0 then
                local new_rev = rev / speed_factor
                write_f32(obj + p.rev_base_off, new_rev)
                write_f32(obj + p.rev_cur_off, new_rev)
            end
        end
        sh1_speed_patched = true
    end

    -- 2) Patch active SH1 sector Hit/Strike widths whenever a new sector is presented
    local st = read_s16(obj + p.sec_start_off)
    local hw = read_s16(obj + p.sec_hit_off)
    local sw = read_s16(obj + p.sec_strike_off)
    if st >= 0 and st < 360 and hw > 0 and hw <= 355 then
        if st ~= sh1_last_start then
            local hit_scale = clamp(get_setting("hit_area_scale", 1.0), 0.25, 2.5)
            local strike_scale = clamp(get_setting("strike_area_scale", 1.0), 0.25, 3.0)
            local new_st = st
            local new_hw = hw
            local new_sw = sw
            if abs(hit_scale - 1.0) > 0.01 then
                new_hw = clamp(floor(hw * hit_scale + 0.5), 4, 340)
                local delta = new_hw - hw
                new_st = clamp(st - floor(delta * 0.5), 2, max(2, 358 - new_hw))
                write_s16(obj + p.sec_start_off, new_st)
                write_s16(obj + p.sec_hit_off, new_hw)
            end
            if sw > 0 and (abs(strike_scale - 1.0) > 0.01 or new_sw > new_hw) then
                new_sw = clamp(floor(sw * strike_scale + 0.5), 2, new_hw)
                write_s16(obj + p.sec_strike_off, new_sw)
            end
            sh1_last_start = new_st
            st, hw, sw = new_st, new_hw, new_sw
        end

        -- 3) Auto-Ring (Always Hit / Always Strike)
        local auto_mode = clamp(floor(get_setting("auto_ring", 0) + 0.5), 0, 2)
        if auto_mode > 0 then
            if press_hold > 0 then
                pad_press("CROSS")
                press_hold = press_hold - 1
                return
            end
            if press_cooldown > 0 then
                press_cooldown = press_cooldown - 1
            elseif sh1_fired_start ~= st then
                local deg = norm_deg(raw_angle)
                local step = 3.8
                if prev_needle_deg ~= nil then
                    local d = deg - prev_needle_deg
                    if d > 0.1 and d < 30.0 then step = d end
                end
                prev_needle_deg = deg

                if auto_mode == 2 and sw > 0 then
                    local zone_lo = st + hw - sw
                    local zone_hi = st + hw
                    local fire_lo = zone_lo + min(1.0, sw * 0.2)
                    local fire_hi = zone_hi - 0.5
                    if fire_lo > fire_hi then fire_lo = zone_lo end
                    if deg >= fire_lo and deg <= fire_hi + step * 0.35 then
                        pad_press("CROSS")
                        press_hold = 1
                        sh1_fired_start = st
                        press_cooldown = 3
                    end
                else
                    local zone_lo = st
                    local zone_hi = st + hw
                    local safe_hi = (sw > 0 and hw > sw + 8) and (zone_hi - sw - 2) or (zone_hi - 1)
                    local fire_lo = zone_lo + min(4.0, (safe_hi - zone_lo) * 0.25)
                    if deg >= fire_lo and deg <= safe_hi then
                        pad_press("CROSS")
                        press_hold = 1
                        sh1_fired_start = st
                        press_cooldown = 3
                    end
                end
            end
        end
    end
end

local function get_active_ring_ptr(p)
    local p0 = read_u32(p.ptr0)
    local p1 = read_u32(p.ptr1)
    if p0 >= 0x00100000 and p0 < 0x01F00000 and (p0 % 4) == 0 and p0 == p1 then
        return p0
    end
    return 0
end

local function update_hud()
    if get_setting("show_hud", 1) == 0 then
        hud_clear("ring_assist")
        return
    end
    local spd_idx = clamp(floor(get_setting("ring_speed", 0) + 0.5), 0, 3)
    local auto_idx = clamp(floor(get_setting("auto_ring", 0) + 0.5), 0, 2)
    local hit_sc = get_setting("hit_area_scale", 1.0)
    local str_sc = get_setting("strike_area_scale", 1.0)

    local parts = {}
    if spd_idx > 0 then parts[#parts + 1] = "Spd " .. SPEED_LABELS[spd_idx] end
    if auto_idx > 0 then parts[#parts + 1] = AUTO_LABELS[auto_idx] end
    if abs(hit_sc - 1.0) > 0.01 then parts[#parts + 1] = string.format("Hit %.2gx", hit_sc) end
    if abs(str_sc - 1.0) > 0.01 then parts[#parts + 1] = string.format("Str %.2gx", str_sc) end

    local summary = (#parts > 0) and table.concat(parts, " | ") or "Default (100%)"
    hud_set("ring_assist", "RING ASSIST (ACH PAUSED)", summary, "#E8B858")
end

-- Patch speed and Hit/Strike sector widths once per newly spawned Judgment Ring.
local function patch_new_ring(p, base)
    local spd_idx = clamp(floor(get_setting("ring_speed", 0) + 0.5), 0, 3)
    local speed_factor = SPEED_FACTORS[spd_idx] or 1.0
    local hit_scale = clamp(get_setting("hit_area_scale", 1.0), 0.25, 2.5)
    local strike_scale = clamp(get_setting("strike_area_scale", 1.0), 0.25, 3.0)

    -- 1) Needle speed scaling: CRing stores seconds-per-360-deg revolution (e.g. 1.6s = 225 deg/s).
    --    Dividing by speed_factor slows the needle smoothly while keeping 60 FPS & audio untouched.
    if speed_factor < 0.999 then
        local rev = read_f32(base + p.rev_cur_off)
        if rev > 0.15 and rev < 12.0 then
            local new_rev = rev / speed_factor
            write_f32(base + p.rev_base_off, new_rev)
            write_f32(base + p.rev_cur_off, new_rev)
        end
    end

    -- 2) Hit & Strike sector width scaling across all active sectors (both primary & working arrays).
    if abs(hit_scale - 1.0) > 0.01 or abs(strike_scale - 1.0) > 0.01 then
        local count = read_u32(base + p.count_off)
        if count >= 1 and count <= 12 then
            local starts = {}
            local hits = {}
            local strikes = {}
            for i = 0, count - 1 do
                local s = base + p.sec_working + i * p.sec_stride
                starts[i] = read_s16(s + 0x04)
                hits[i] = read_s16(s + 0x06)
                strikes[i] = read_s16(s + 0x08)
            end

            local prev_end = 0
            for i = 0, count - 1 do
                local st = starts[i]
                local hw = hits[i]
                local sw = strikes[i]
                if st >= 0 and st < 360 and hw > 0 and hw <= 355 then
                    local new_hw = clamp(floor(hw * hit_scale + 0.5), 4, 340)

                    -- Compute safe angular bounds so sectors never wrap past 358 deg or collide.
                    local max_end = 358
                    if i + 1 < count and starts[i + 1] > st then
                        max_end = starts[i + 1] - 4
                    end
                    local min_start = (i == 0) and 2 or (prev_end + 4)

                    -- Expand/shrink symmetrically around original center when room permits.
                    local delta = new_hw - hw
                    local new_st = st - floor(delta * 0.5)
                    if new_st < min_start then new_st = min_start end
                    if new_st + new_hw > max_end then
                        new_st = max_end - new_hw
                        if new_st < min_start then
                            new_st = min_start
                            new_hw = max(4, max_end - min_start)
                        end
                    end

                    local new_sw = sw
                    if sw > 0 then
                        new_sw = clamp(floor(sw * strike_scale + 0.5), 2, new_hw)
                    end

                    prev_end = new_st + new_hw

                    -- Write to both primary & working sector tables so hit-testing and visuals match.
                    local sp = base + p.sec_primary + i * p.sec_stride
                    local swk = base + p.sec_working + i * p.sec_stride
                    write_s16(sp + 0x04, new_st)
                    write_s16(sp + 0x06, new_hw)
                    write_s16(sp + 0x08, new_sw)
                    write_s16(swk + 0x04, new_st)
                    write_s16(swk + 0x06, new_hw)
                    write_s16(swk + 0x08, new_sw)
                end
            end
        end
    end
end

-- Auto-Ring: fire a clean 2-frame Confirm press when the spinning needle enters each target window.
local function tick_auto_ring(p, base, state)
    local auto_mode = clamp(floor(get_setting("auto_ring", 0) + 0.5), 0, 2)
    if auto_mode == 0 then return end
    if state ~= 4 then
        press_hold = 0
        prev_needle_deg = nil
        return
    end

    if press_hold > 0 then
        pad_press("CROSS")
        press_hold = press_hold - 1
        return
    end
    if press_cooldown > 0 then
        press_cooldown = press_cooldown - 1
        return
    end

    local raw_angle = read_f32(base + p.needle_off)
    if raw_angle ~= raw_angle then return end -- NaN guard
    local deg = norm_deg(raw_angle)

    -- Compute angular step for lookahead so fast needles never skip narrow Strike zones.
    local step = 3.8
    if prev_needle_deg ~= nil then
        local d = deg - prev_needle_deg
        if d > 0.1 and d < 30.0 then step = d end
    end
    prev_needle_deg = deg

    local count = read_u32(base + p.count_off)
    if count < 1 or count > 12 then return end

    for i = 0, count - 1 do
        if not ring_fired[i] then
            local s = base + p.sec_working + i * p.sec_stride
            local sflag = read_u16(s + 0x00)
            local st = read_s16(s + 0x04)
            local hw = read_s16(s + 0x06)
            local sw = read_s16(s + 0x08)
            -- Skip only already-missed (10) or invalid sectors
            if sflag ~= 10 and st >= 0 and st < 360 and hw > 0 then
                if auto_mode == 2 and sw > 0 then
                    -- Always Strike: trailing edge of the Hit arc [st + hw - sw, st + hw]
                    local zone_lo = st + hw - sw
                    local zone_hi = st + hw
                    local margin = min(1.5, sw * 0.2)
                    local fire_lo = zone_lo + margin
                    local fire_hi = zone_hi - 0.5
                    if fire_lo > fire_hi then fire_lo = zone_lo end
                    if deg >= fire_lo and deg <= fire_hi + step * 0.35 then
                        pad_press("CROSS")
                        press_hold = 1
                        ring_fired[i] = true
                        press_cooldown = 3
                        return
                    end
                else
                    -- Always Hit: aim cleanly in the Hit area (before Strike zone if wide enough)
                    local zone_lo = st
                    local zone_hi = st + hw
                    local safe_hi = (sw > 0 and hw > sw + 8) and (zone_hi - sw - 2) or (zone_hi - 1)
                    local fire_lo = zone_lo + min(4.0, (safe_hi - zone_lo) * 0.25)
                    if deg >= fire_lo and deg <= safe_hi then
                        pad_press("CROSS")
                        press_hold = 1
                        ring_fired[i] = true
                        press_cooldown = 3
                        return
                    end
                end
                break -- Only evaluate the next unresolved sector in order
            end
        end
    end
end

function on_boot()
    active_profile = detect_profile()
    update_hud()
end

function on_setting_changed(key, val)
    update_hud()
end

function on_frame()
    if active_profile == nil then
        active_profile = detect_profile()
        if active_profile == nil then return end
    end

    if active_profile.is_sh1 then
        tick_sh1(active_profile)
        return
    end

    local base = get_active_ring_ptr(active_profile)
    if base == 0 then
        if ring_was_active then
            ring_was_active = false
            ring_patched = false
            ring_last_state = -1
            ring_fired = {}
            press_cooldown = 0
            prev_needle_deg = nil
        end
        return
    end

    local state = read_u8(base + active_profile.state_off)

    -- Detect a fresh ring (either idle->active transition, or state cycling back to intro=3)
    if (not ring_was_active) or (state == 3 and ring_last_state ~= 3 and ring_last_state ~= -1) then
        ring_was_active = true
        ring_patched = false
        ring_fired = {}
        press_cooldown = 0
        prev_needle_deg = nil
    end

    if not ring_patched and (state == 3 or state == 4) then
        patch_new_ring(active_profile, base)
        ring_patched = true
    end

    tick_auto_ring(active_profile, base, state)
    ring_last_state = state
end
