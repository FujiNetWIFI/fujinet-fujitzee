-- menu.lua -- open the SELECT menu mid-game, print it and the help page, and
-- snapshot both.
dofile(os.getenv("DRIVE_LUA"))
local K36 = dofile((os.getenv("A2600_EMU") or ".") .. "/k36.lua")
local F = {}
for _, p in pairs(manager.machine.ioport.ports) do
    for n, fl in pairs(p.fields) do F[n] = fl end
end
local n = 0
local WHEN = tonumber(os.getenv("MENU_AT") or "1500")
emu.register_frame_done(function()
    n = n + 1
    -- SELECT is acted on by the game bank.
    if n == WHEN and K36.bank() ~= 1 then n = n - 1; return end
    if n == WHEN then F["Select Game"]:set_value(1) end
    if n == WHEN + 6 then F["Select Game"]:set_value(0) end
    if n == WHEN + 60 then
        print("MENU bank " .. K36.bank()); K36.dump(print)
        manager.machine.video:snapshot()
        F["P1 Down"]:set_value(1)
    end
    if n == WHEN + 66 then F["P1 Down"]:set_value(0) end
    if n == WHEN + 80 then F["P1 Button 1"]:set_value(1) end
    if n == WHEN + 86 then F["P1 Button 1"]:set_value(0) end
    if n == WHEN + 150 then
        print("HELP"); K36.dump(print)
        manager.machine.video:snapshot()
    end
    if n == WHEN + 160 then manager.machine:exit() end
end)
