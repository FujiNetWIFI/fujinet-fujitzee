-- shots.lua -- every screen, as the cartridge holds it and as a snapshot.
--
-- The table list, the ready lobby, your turn, the menu and the help, each
-- printed row by row from MAME's k36text share (k36.lua) -- with each row's
-- background and ink -- and snapshotted to build/snap. Dice print as their
-- faces: "4" in flight, "d" held, "[" and "]" the tray cursor.
--
--   needs fujinet-pc on 9995 with a username key file and a server; through
--   the rig, or: ./run.sh fujitzee shots
local K36 = dofile((os.getenv("A2600_EMU") or ".") .. "/k36.lua")
local space = manager.machine.devices[":maincpu"].spaces["program"]
local function ram(addr) return space:readv_u8(addr) end
local ENT, RND, MYTRN, ANM = 0xA5, 0xAE, 0xB0, 0xC0
local fails = 0
local function frames(count) for _idx = 1, count do coroutine.yield() end end
local function wait(done, limit, what)
    for _idx = 1, limit do
        if done() then return true end
        coroutine.yield()
    end
    print("FAIL: timed out waiting for " .. what)
    fails = fails + 1
    return false
end
local KEYS = {
    down = {":joyport1:joy:JOY", "P1 Down"}, up = {":joyport1:joy:JOY", "P1 Up"},
    left = {":joyport1:joy:JOY", "P1 Left"},
    fire = {":joyport1:joy:JOY", "P1 Button 1"}, sel = {":SWB", "Select Game"},
}
local function press(name, times)
    local key = KEYS[name]
    local field = manager.machine.ioport.ports[key[1]].fields[key[2]]
    for _idx = 1, times or 1 do
        field:set_value(1) frames(4) field:set_value(0) frames(8)
    end
end
local function shot(what)
    frames(30)                          -- the cartridge's rebuild, and a frame
    print("SHOT " .. what .. " (bank " .. K36.bank() .. ")")
    K36.dump(print)
    manager.machine.video:snapshot()
end

local function body()
    K36.bank()
    wait(function() return K36.bank() == 0 and ram(ENT) == 1 end, 3600, "the table list")
    shot("table list")
    press("fire")
    wait(function() return K36.bank() == 1 and ram(RND) == 0 end, 3600, "the ready lobby")
    frames(60)
    shot("ready lobby")
    press("fire")
    wait(function() return K36.bank() == 1 and ram(MYTRN) == 1 and ram(ANM) == 0 end,
         7200, "your turn")
    frames(60)
    shot("your turn")
    press("left", 2)
    press("fire")
    shot("a die held, the cursor on it")
    press("up")
    shot("the card cursor")
    press("sel")
    wait(function() return K36.bank() == 3 end, 600, "the menu")
    shot("menu")
    press("down")
    press("fire")
    shot("help")
    press("fire")
    press("up")
    press("fire")
    wait(function() return K36.bank() == 1 end, 600, "the table again")
    frames(60)
    shot("resumed")
end

local script = coroutine.create(body)
_G._shotsh = emu.add_machine_frame_notifier(function()
    if coroutine.status(script) == "dead" then return end
    local fine, err = coroutine.resume(script)
    if not fine then print("ERROR: " .. tostring(err)) fails = fails + 1 end
    if coroutine.status(script) == "dead" then
        print(fails == 0 and "RESULT: PASS" or ("RESULT: FAIL (" .. fails .. ")"))
        manager.machine:exit()
    end
end)
