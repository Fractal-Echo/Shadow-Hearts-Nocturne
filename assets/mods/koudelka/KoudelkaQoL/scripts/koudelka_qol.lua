-- Koudelka QoL HUD (Opt-In [BETA], coop_safe = true, achievement-safe)
-- Displays a subtle Save-Room [Triangle / Menu] reminder when standing in Nemeton Monastery save rooms.

local SAVE_ROOMS = {
    [0x0013] = "Guest Room (Save Point)",
    [0x0024] = "Study / Library (Save Point)",
    [0x0037] = "Chapel Antechamber (Save Point)",
    [0x004B] = "Monastery Cellar (Save Point)",
    [0x0062] = "Bell Tower Landing (Save Point)",
}

local last_room = -1

function on_boot()
    nocturne.log("Koudelka QoL HUD v1.0.0 loaded (coop_safe, achievement-safe)")
end

function on_frame()
    local room = nocturne.read_u16(0x0007C1DC)
    local in_battle = (nocturne.read_u8(0x000B4D5C) ~= 0)
    if in_battle or room == 0 then
        nocturne.clear_hud("kdl_qol_save")
        nocturne.clear_hud("kdl_qol_room")
        return
    end

    local show_save = nocturne.get_setting("show_save_hint", true)
    local show_room = nocturne.get_setting("show_room_id", false)

    local save_label = SAVE_ROOMS[room]
    if show_save and save_label then
        nocturne.set_hud("kdl_qol_save", 16, 46, "[Triangle / Menu] Save Available — " .. save_label, 0xF5D78EFF)
    else
        nocturne.clear_hud("kdl_qol_save")
    end

    if show_room then
        nocturne.set_hud("kdl_qol_room", 16, 68, string.format("Room 0x%04X", room), 0xC8D0E0CC)
    else
        nocturne.clear_hud("kdl_qol_room")
    end

    last_room = room
end
