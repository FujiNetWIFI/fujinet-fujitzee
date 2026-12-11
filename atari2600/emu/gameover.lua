-- gameover.lua -- play until the server calls it, then snapshot.
--
-- Round 99 is the game-over screen: the server's prompt is the only thing on
-- the wire that names the winner, and it gets the panel's last two rows.
dofile(os.getenv("DRIVE_LUA"))
local K36 = dofile((os.getenv("A2600_EMU") or ".") .. "/k36.lua")
local sp = manager.machine.devices[":maincpu"].spaces["program"]
local shot = false
emu.register_frame_done(function()
    if shot then return end
    if sp:readv_u8(0xAE) == 99 and K36.bank() == 1 then
        local p = ""
        for i = 0, 40 do
            local c = sp:readv_u8(0x1B00 + 22 + i)
            if c == 0 then break end
            p = p .. string.char(c)
        end
        print("-- GAME OVER, prompt: " .. p)
        K36.dump(print)
        manager.machine.video:snapshot()
        shot = true
    end
end)
