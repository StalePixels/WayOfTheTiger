-- A probe for pinesy-harness: the way through the menu and all events.
-- WOTT_WAY: win (the whole game, each enemy dies at once), lose (the player dies in event 1),
-- leave (CAPS SHIFT and SPACE), demo (practice, leave, then no key until the demonstration).
-- It logs each start and end of an event and each text, and saves the screen at each text.
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("WOTT_LOG"), "w"))
local WAY = os.getenv("WOTT_WAY")
local address, field = {}, {}
for l in io.lines(os.getenv("WOTT_MAP")) do
    local n, a = l:match("^(_[%w_]+)%s*= %$(%x+)")
    if n then address[n:sub(2)] = tonumber(a, 16) & 0xFFFF end
end
for n, o in os.getenv("WOTT_FIELDS"):gmatch("([%w_]+) (%d+) %d+;") do field[n] = address.game + tonumber(o) end
local function g(n) return mem:read_u8(field[n]) end
local function set(n, v) mem:write_u8(field[n], v) end
local function log(...) out:write(string.format("%.2f ", m.time:as_double()), table.concat({ ... }, " "), "\n") out:flush() end

local press, frames, step, was, still, calm = nil, 0, 0, "", 0, false
taps = { ports:install_read_tap(0x00FE, 0xFFFE, "keys", function(a, v)
    if a & 0xFF ~= 0xFE or not press then return end
    local d = 0
    for _, k in ipairs(press) do if (a >> 8) & (1 << k[1]) == 0 then d = d | k[2] end end
    return v & ~d
end) }

local SPACE = { { 7, 2 } }
local first = { { { 3, 16 } }, WAY == "demo" and { { 3, 2 } } or { { 3, 1 } } }     -- 5, then 2 or 1
local events, menu = 0, false
done = emu.add_machine_frame_notifier(function()
    if m.time:as_double() < 8 then return end
    local ft = mem:read_u8(address.frame_time) | mem:read_u8(address.frame_time + 1) << 8
    if ft < 900 or ft > 1130 then return end
    frames = frames + 1
    local result, event = g("result"), g("event")
    local now = result == 0xFE and "plays " .. event .. (g("demo") ~= 0 and " demo" or "") or "result " .. result
    if now ~= was then
        log(now, "kills=" .. g("kills"), "force=" .. g("force"))
        was, still, frames = now, 0, 0
        if result == 0xFE then events = events + 1 end
    end
    press = nil
    if result == 0xFE then                      -- an event
        if g("demo") ~= 0 then
            if frames == 200 then m.video:snapshot() log("SHOT demo") end
            return
        end
        if WAY == "win" and g("state") == 0xFF and g("foe_falls") == 0 and frames > 100 then
            set("foe_endurance", 1) set("foe_force", 1) set("foe_damage", 1) set("force", 64)
            set("falls", 0)
        elseif WAY == "win" then
            set("force", 64)
            set("falls", 0)
            -- some enemies wait until he comes: walk towards them
            if event == 1 then press = { { 1, g("state") == 3 and g("foe_x") < 0x47 and 1 or 4 } } end
        elseif WAY == "lose" and frames > 150 and g("lost") == 0 and g("move") ~= 0x97 then
            set("endurance", 1) set("force", 1) set("damage", 1)
        elseif (WAY == "leave" or WAY == "demo") and frames > 200 then
            press = { { 7, 1 }, { 0, 1 } }
        end
        return
    end
    -- outside: each text shows for a while, then a key
    if frames % 90 == 80 then m.video:snapshot() log("SHOT outside", events) end
    if events == 0 then
        if frames > 40 and frames < 46 then press = SPACE end            -- the loading screen
        if frames > 130 and frames < 136 then press = SPACE end          -- press any key
        if frames > 180 and frames < 186 then press = first[1] end       -- the keyboard
        if frames > 230 and frames < 236 then press = first[2] end
        if frames > 236 and frames % 90 > 82 then press = SPACE end
    elseif frames % 90 > 82 and not (WAY ~= "win" and frames > 300) then
        press = SPACE
    end
end)
