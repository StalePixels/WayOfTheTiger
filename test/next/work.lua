-- A probe for test/next/work.py: next.lua, and a log of the frames in which the sprites changed.
-- "W time shown copied" for each frame of the display: 1 when all attributes were sent in it, and
-- how many microseconds after its start the copy of the scrolling lines had ended.
local here = os.getenv("WOTT_NEXT")
local chunk = assert(loadfile(here .. "/next.lua"))
chunk(...)
local m = manager.machine
local ports = m.devices[":maincpu"].spaces["io"]
local work = assert(io.open(os.getenv("WOTT_LOG") .. ".work", "w"))
local shown, line, began = 0, 0, 0
sprites = ports:install_write_tap(0x303B, 0x303B, "sprites", function(_, v) if v == 0 then shown = 1 end end)
-- `moved` is 1 when lines have to be copied, and 0 right after the copy
local moved
for l in io.lines(os.getenv("WOTT_MAP")) do moved = moved or tonumber(l:match("^_moved%s*= %$(%x+)") or "", 16) end
moved = moved & 0xFFFF
local mem = m.devices[":maincpu"].spaces["program"]
last = mem:install_write_tap(moved, moved, "moved", function(_, v)
    if v == 0 and mem:read_u8(moved) ~= 0 then line = math.floor((m.time:as_double() - began) * 1000000) end
end)
frames = emu.add_machine_frame_notifier(function()
    work:write("W ", m.time:as_double(), " ", shown, " ", line, "\n")
    work:flush()
    shown, line, began = 0, 0, m.time:as_double()
end)
