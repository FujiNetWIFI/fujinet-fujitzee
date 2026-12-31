-- reveal.lua -- catch the moment a bot's chosen row is held up.
--
-- The wire has no "last move" field, so the client works it out by diffing
-- the seat's filled rows against a two-byte shadow. This waits for a
-- highlighted row on somebody else's card and, once the game bank has put the
-- bar there, prints the screen and the row's background.
dofile(os.getenv("DRIVE_LUA"))
local K36 = dofile((os.getenv("A2600_EMU") or ".") .. "/k36.lua")
local sp = manager.machine.devices[":maincpu"].spaces["program"]
local armed, shot = false, false
emu.register_frame_done(function()
    if shot then return end
    -- A reveal is a highlighted row on a card that is NOT ours on a turn that
    -- is NOT ours. FZREVSL is disarmed by the time the picture is drawn --
    -- the shadow staging re-arms it with a meaningless answer, so it is not
    -- what to watch.
    local hl  = sp:readv_u8(0x9E)   -- FZHL, the highlighted row
    local hla = sp:readv_u8(0xA0)   -- FZHLA, the row HLSYNC last lit
    local my  = sp:readv_u8(0xB0)
    local view = sp:readv_u8(0xB1)
    if hl ~= 0xFF and hl == hla and my == 0 and view ~= 0 and K36.bank() == 1 then
        if not armed then
            armed = true
            print(string.format("-- reveal: row %d held up on seat %d's card",
                hl, view))
            return                  -- one more frame for the cartridge's rebuild
        end
        print(string.format("REVEAL row %d background %02X (the page is %02X)",
            hl, K36.back(hl), K36.back(hl == 1 and 2 or 1)))
        K36.dump(print)
        manager.machine.video:snapshot()
        shot = true
    end
end)
