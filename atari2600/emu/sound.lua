-- sound.lua -- a cue must END: the lobby's direction keys must not leave the
-- speaker on, first time through or after LEAVE and back.
--
-- AUDV0 is tapped, so this reads what the TIA was actually told, not what the
-- client thinks it did.
--
--   needs fujinet-pc on 9995 with a username key file (see README) and a
--   server; run with: ./run.sh fujitzee sound
local K36 = dofile((os.getenv("A2600_EMU") or ".") .. "/k36.lua")
local ENT = 0xA5
local sp = manager.machine.devices[":maincpu"].spaces["program"]
local function ram(a) return sp:readv_u8(a) end
local function bankof() return K36.bank() end
local fails = 0
local function check(good, what)
    print((good and "PASS: " or "FAIL: ") .. what)
    if not good then fails = fails + 1 end
end
local function frames(n) for _ = 1, n do coroutine.yield() end end
local function wait(done, limit, what)
    for _ = 1, limit do
        if done() then return true end
        coroutine.yield()
    end
    check(false, "timed out waiting for " .. what)
    return false
end
local KEYS = {
    down = {":joyport1:joy:JOY", "P1 Down"}, up = {":joyport1:joy:JOY", "P1 Up"},
    fire = {":joyport1:joy:JOY", "P1 Button 1"}, sel = {":SWB", "Select Game"},
}
local function press(name, times)
    local k = KEYS[name]
    local f = manager.machine.ioport.ports[k[1]].fields[k[2]]
    for _ = 1, times or 1 do f:set_value(1) frames(4) f:set_value(0) frames(6) end
end

local audv = 0
_G._sndtap = sp:install_write_tap(0x19, 0x19, "audv0", function(o, d) audv = d & 0x0F end)

local function in_list() return bankof() == 0 and ram(ENT) == 1 end
local function quiet(what)
    frames(40)
    check(audv == 0, what .. ": speaker off 40 frames after the press (AUDV0=" .. audv .. ")")
end

local function body()
    wait(in_list, 3600, "the table list")
    frames(30)
    for i = 1, 3 do press("down") quiet("list, down " .. i) end
    press("up") quiet("list, up")
    -- join, then LEAVE through the menu, and come back to the list
    press("fire")
    wait(function() return bankof() == 1 end, 3600, "the table")
    frames(120)
    for _ = 1, 30 do
        press("sel")
        if bankof() == 3 then break end
        frames(10)
    end
    check(bankof() == 3, "the menu opened")
    press("down", 2)
    press("fire")
    wait(function() return in_list() end, 3600, "the list after LEAVE")
    frames(30)
    for i = 1, 3 do press("down") quiet("after LEAVE, down " .. i) end
    press("up") quiet("after LEAVE, up")
end

local script = coroutine.create(body)
_G._sndh = emu.add_machine_frame_notifier(function()
    if coroutine.status(script) == "dead" then return end
    local ok, err = coroutine.resume(script)
    if not ok then print("ERROR: " .. tostring(err)) fails = fails + 1 end
    if coroutine.status(script) == "dead" then
        print(fails == 0 and "RESULT: PASS" or ("RESULT: FAIL (" .. fails .. ")"))
        manager.machine:exit()
    end
end)
