-- longframe.lua -- which bank is mapped when a frame runs long?
-- The VSYNC write is the program's own frame boundary; the bank select's tap
-- (k36.lua) says who was doing the work. Not $1F0E, which names the kernel's
-- bank while the picture is drawn.
if os.getenv("DRIVE_LUA") then dofile(os.getenv("DRIVE_LUA")) end
local K36 = dofile((os.getenv("A2600_EMU") or ".") .. "/k36.lua")
local sp = manager.machine.devices[":maincpu"].spaces["program"]
K36.bank()
local FRAME, LINE = 1/59.92, (1/59.92)/262
local last, tally = nil, {}
_G._lf = sp:install_write_tap(0x00, 0x00, "vsync", function(off, data, mask)
    if data ~= 2 then return end
    local t = manager.machine.time:as_double()
    if last then
        local lines = math.floor((t - last) / LINE + 0.5)
        if lines ~= 262 then
            local bnk = K36.bank()
            local ent = sp:readv_u8(0xA5)
            local what = string.format("bank %d ent %02X -> %d lines", bnk, ent, lines)
            tally[what] = (tally[what] or 0) + 1
        end
    end
    last = t
end)
_G._stop_longframe = emu.add_machine_stop_notifier(function()
    local ks = {}
    for k in pairs(tally) do ks[#ks+1] = k end
    table.sort(ks)
    for _, k in ipairs(ks) do print(string.format("LONG %-34s x%d", k, tally[k])) end
end)
