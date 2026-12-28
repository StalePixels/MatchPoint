-- A probe for pinesy-harness: plays a match on the Next with the keys of test/rules/rules.py,
-- and logs the state at each picture.
--   MP_MAP    the link map      MP_LOG    the log, one line for each picture
--   MP_KEYS   the file of keys: a byte for each picture, player 1, then player 2
--   MP_CHOICE level mode sets controls, as the menu numbers them
--   MP_START  the random start, then games and sets
--   MP_60     1: the display has 60 frames a second
--   MP_SHOTS  pictures to save: "NUMBER NUMBER"
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("MP_LOG"), "w"))

local at = {}
for l in io.lines(os.getenv("MP_MAP")) do
    local n, a = l:match("^_([%w_]+)%s*= %$(%x+)")
    if n then at[n] = tonumber(a, 16) & 0xFFFF end
end
local function numbers(name)
    local t = {}
    for v in (os.getenv(name) or ""):gmatch("%S+") do t[#t + 1] = tonumber(v) end
    return t
end
local f = assert(io.open(os.getenv("MP_KEYS"), "rb"))
local keys = f:read("a")
f:close()
local count = #keys // 2
local choice, start, shots = numbers("MP_CHOICE"), numbers("MP_START"), {}
for _, n in ipairs(numbers("MP_SHOTS")) do shots[n] = true end
local G, SCORE = tonumber(os.getenv("MP_SIZE")), tonumber(os.getenv("MP_SCORE"))

local shows, reads, done, frames = -2, 0, false, 0     -- the court shows each player once before the match
MP_KEEP = {}
local function finish()
    if done then return end
    done = true
    out:close()
    m:exit()
end

-- show() writes to_x of a player: that is a picture.
local MENU = 16         -- seconds: the menu is there, and what the machine did before is not the game's
local function picture(offset)
    if done or m.time.seconds < MENU then return end
    shows = shows + 1
    if shows == 0 then
        for i = 0, 3 do mem:write_u8(at.seed + i, start[1] >> (8 * i) & 255) end
        for s = 0, 1 do
            mem:write_u8(at.g + SCORE + s * 3 + 1, start[2 + s])
            mem:write_u8(at.g + SCORE + s * 3 + 2, start[4 + s])
        end
        frames = 0
        return
    end
    if shows < 1 then return end
    reads = 0
    local s = {}
    for i = 0, G - 1 do s[#s + 1] = string.format("%02x", mem:read_u8(at.g + i)) end
    for i = 3, 0, -1 do s[#s + 1] = string.format("%02x", mem:read_u8(at.seed + i)) end
    out:write(string.format("%d %d %s\n", frames, offset < at.actors + 7 and 0 or 1, table.concat(s)))
    if shots[shows] then m.video:snapshot() end
    if shows == count then finish() end
end
for e = 0, 1 do
    local a = at.actors + e * 7 + 4
    MP_KEEP[#MP_KEEP + 1] = mem:install_write_tap(a, a, "show" .. e, function(o) picture(o) end)
end

-- During the match the keyboard has the keys of the file: 1 to 5 and 6 to 0.
MP_KEEP[#MP_KEEP + 1] = ports:install_read_tap(0, 0xFFFF, "keys", function(o, data)
    if o & 0xFF ~= 0xFE or shows < 0 then return end
    local n = math.max(shows, 0)
    local one, two = keys:byte(n + 1) or 0, keys:byte(count + n + 1) or 0
    if frames_idle and frames_idle > 12 then one, two = one & 15, two & ~1 end
    local v = 0x1F
    if o & 0x0800 == 0 then v = v & ~one end
    if o & 0x1000 == 0 then
        v = v & ~((two & 1) << 4 | (two & 2) << 2 | two & 4 | (two & 8) >> 2 | (two & 16) >> 4)
    end
    return data & 0xE0 | v
end)

local last, sixty = 0, os.getenv("MP_60") == "1"
MP_KEEP[#MP_KEEP + 1] = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if sixty and m.time.seconds >= 8 then         -- before the game asks how many frames the display has
        sixty = false
        ports:write_u8(0x243B, 5)
        ports:write_u8(0x253B, ports:read_u8(0x253B) | 4)
    end
    if shows ~= last then last, frames_idle = shows, 0 else frames_idle = (frames_idle or 0) + 1 end
    if shows < -1 and m.time.seconds >= MENU then
        for i = 1, 4 do mem:write_u8(at.choice + i - 1, choice[i] or 0) end
    end
end)
