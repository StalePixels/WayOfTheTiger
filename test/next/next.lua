-- A probe for pinesy-harness: starts an event from the menu, presses keys, and logs each pass.
-- WOTT_MAP is the link map, WOTT_LOG the log, WOTT_FIELDS "name offset size;" for game_t.
-- WOTT_EVENT is 1 to 3, or 0 to press nothing. WOTT_FLAGS: w for full inner force, 6 for 60 Hz,
-- s for the speaker and the AY.
-- WOTT_KEYS and WOTT_POKES are as in test/rules/plan.h. WOTT_PASSES ends the run.
-- WOTT_SHOTS: "PASS+FRAMES PASS+FRAMES" saves the screen, WOTT_STATE "NAME PASS VALUE;" sets a field.
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("WOTT_LOG"), "w"))
local rfile = assert(io.open(os.getenv("WOTT_LOG") .. ".r", "wb"))
local PASSES, EVENT = tonumber(os.getenv("WOTT_PASSES") or "300"), tonumber(os.getenv("WOTT_EVENT") or "1")
local FLAGS = os.getenv("WOTT_FLAGS") or ""

local address = {}
for l in io.lines(os.getenv("WOTT_MAP")) do
    local n, a = l:match("^(_[%w_]+)%s*= %$(%x+)")
    if n then address[n:sub(2)] = tonumber(a, 16) & 0xFFFF end
end
local game, field, order = assert(address.game), {}, {}
for n, o, s in os.getenv("WOTT_FIELDS"):gmatch("([%w_]+) (%d+) (%d+);") do field[n] = { game + tonumber(o), tonumber(s) } end
local function g(n) return mem:read_u8(field[n][1]) end
local function set(n, v) mem:write_u8(field[n][1], v) end
local function t() return math.floor(m.time:as_double() * 3500000 + .5) end

local keys, pokes, shots, states = {}, {}, {}, {}
for f, to, r, k in (os.getenv("WOTT_KEYS") or ""):gmatch("(%d+) (%d+) (%d+) (%d+);") do
    keys[#keys + 1] = { tonumber(f), tonumber(to), tonumber(r), tonumber(k) }
end
local PLACE = { [0x5B00] = "endurance", [0x5B01] = "force", [1] = "foe_force", [2] = "seed", [3] = "falls" }
for p, a, v in (os.getenv("WOTT_POKES") or ""):gmatch("(%d+) (%d+) (%d+);") do
    p = tonumber(p)
    pokes[p] = pokes[p] or {}
    table.insert(pokes[p], { PLACE[tonumber(a)], tonumber(v) })
end
for n, p, v in (os.getenv("WOTT_STATE") or ""):gmatch("([%w_]+) (%d+) (%d+);") do
    p = tonumber(p)
    pokes[p] = pokes[p] or {}
    table.insert(pokes[p], { n, tonumber(v) })
end
for p, f in (os.getenv("WOTT_SHOTS") or ""):gmatch("(%d+)%+(%d+)") do shots[#shots + 1] = { tonumber(p), tonumber(f) } end

local pass, since, stopped, playing, press = 0, 0, false, false, nil
local function down(row)
    if not playing then return press and press[1] == row and press[2] or 0 end
    local v = 0
    for _, k in ipairs(keys) do
        if k[3] == row and pass >= k[1] and pass < k[2] then v = v | (row == 8 and k[4] or 1 << k[4]) end
    end
    return v
end
local function finish()
    if stopped then return end
    stopped = true
    out:close()
    rfile:close()
    m:exit()
end

local NAMES = { { "move", "x" }, { "step", "x" }, { "frame", "x" }, { "x", "x" }, { "y", "x" }, { "foe_forced", "x", "fforced" }, { "endurance", "x", "end" },
    { "force", "x" }, { "kills", "d" }, { "damage", "d", "dmg" }, { "type", "d" }, { "state", "x" }, { "delay", "d" }, { "foe_move", "x", "fmove" },
    { "foe_step", "x", "fstep" }, { "foe_frame", "x", "fframe" }, { "foe_y", "x", "fy" }, { "foe_endurance", "x", "fend" }, { "foe_force", "x", "fforce" },
    { "foe_damage", "d", "fdmg" }, { "near", "x" }, { "first", "d" }, { "tone", "x" } }
local function line()
    local s = {}
    for _, n in ipairs(NAMES) do s[#s + 1] = string.format(n[2] == "x" and "%s=%02x" or "%s=%d", n[3] or n[1], g(n[1])) end
    return string.format("P %d %s hits=%02x%02x gentle=%02x clash=%02x seed=%02x tiles=%d time=%d\n", pass, table.concat(s, " "), g("hit_player"), g("hit_foe"),
        g("gentle"), g("clash"), g("seed"), mem:read_u8(address.tile_count), t())
end

taps = {}
local function started()
    playing = true
    taps[#taps + 1] = mem:install_write_tap(address.pass, address.pass, "pass", function(_, v)
        if stopped then return end
        pass = pass + 1
        since = 0
        local n = mem:read_u8(address.item_count)
        for i = 0, n - 1 do
            local a = (mem:read_u8(address.items) | mem:read_u8(address.items + 1) << 8) + i * 15
            local x = mem:read_u8(a + 5) | mem:read_u8(a + 6) << 8
            if x > 32767 then x = x - 65536 end
            out:write(string.format("D %d %d %d %d\n", mem:read_u8(a), mem:read_u8(a + 1) >> 7, x, mem:read_u8(a + 3)))
        end
        out:write(line())
    end)
    taps[#taps + 1] = mem:install_write_tap(address.item_count, address.item_count, "end of a pass", function(_, v)
        -- 0: the pass is over. The changes come before the next one, as in test/rules
        if stopped or v ~= 0 or pass == 0 then return end
        out:write("Q ", pass, " tiles=", mem:read_u8(address.tile_count), " time=", t(), "\n")
        if pass >= PASSES then return finish() end
        for _, p in ipairs(pokes[pass] or {}) do set(p[1], p[2]) end
    end)
    taps[#taps + 1] = mem:install_write_tap(address.r_last, address.r_last, "R", function(_, v) if not stopped then rfile:write(string.char(v)) end end)
end

taps[1] = ports:install_read_tap(0x00FE, 0xFFFE, "keys", function(a, v)
    if a & 0xFF ~= 0xFE then return end
    local d = 0
    for row = 0, 7 do
        if (a >> 8) & (1 << row) == 0 then d = d | down(row) end
    end
    return v & ~d
end)
if FLAGS:find("s") then
    taps[#taps + 1] = ports:install_write_tap(0x00FE, 0xFFFE, "speaker", function(a, v)
        if a & 0xFF == 0xFE and not stopped then out:write("O ", v, " time=", t(), "\n") end
    end)
    taps[#taps + 1] = ports:install_write_tap(0xFFFD, 0xFFFD, "register", function(_, v) register = v end)
    taps[#taps + 1] = ports:install_write_tap(0xBFFD, 0xBFFD, "ay", function(_, v)
        if not stopped then out:write("A ", register, " ", v, " time=", t(), "\n") end
    end)
end

-- The way to the event: some key ends the loading screen and the text after it, 5 takes the
-- keyboard, the event's key, and a key for the text with its name.
local wait, stage = 0, 0
local STEPS = { { nil, 40 }, { { 7, 2 }, 6 }, { nil, 12 }, { { 7, 2 }, 6 }, { nil, 12 }, { { 3, 16 }, 6 }, { nil, 12 }, { { 3, 1 << EVENT }, 6 }, { nil, 0 } }
done = emu.add_machine_frame_notifier(function()
    since = since + 1
    for _, s in ipairs(shots) do
        if not s.done and pass >= s[1] and since >= s[2] then
            s.done = true
            m.video:snapshot()
            if not stopped then out:write("SHOT ", s[1], "+", s[2], "\n") end
        end
    end
    if FLAGS:find("6") and not sixty and m.time:as_double() > 7.5 then      -- NextReg 5, bit 2
        sixty = true
        local old = ports:read_u8(0x243B)
        ports:write_u8(0x243B, 5)
        ports:write_u8(0x253B, ports:read_u8(0x253B) | 4)
        ports:write_u8(0x243B, old)
    end
    if stopped or playing or m.time:as_double() < 8 then return end
    local v = mem:read_u8(address.frame_time) | mem:read_u8(address.frame_time + 1) << 8
    if v < 900 or v > 1130 then return end
    if EVENT == 0 then return end
    wait = wait + 1
    if STEPS[stage + 1] then
        if wait >= STEPS[stage + 1][2] and STEPS[stage + 1][2] > 0 then
            wait = 0
            stage = stage + 1
            press = STEPS[stage + 1] and STEPS[stage + 1][1]
            out:write("STEP ", stage, " frame=", v, " time=", t(), "\n")
        end
        -- the last step: press a key until the event starts
        if stage == #STEPS - 1 then press = wait % 60 > 30 and { 7, 2 } or nil end
    end
    if g("event") == EVENT and g("endurance") > 0 and mem:read_u8(address.frame_time) > 0 and g("result") == 0xFE then
        started()
        if FLAGS:find("w") then set("force", 64) end
    end
end)
