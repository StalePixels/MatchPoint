-- A probe for look.sh: ends a match at once, to look at what comes after it.
--   MP_CHOICE  level mode sets controls
--   MP_END     end of side 0, the side that wins, games of side 0 and of side 1 (5 0: a set and
--              the match are won; 0 0: a game)
--   MP_SAVES   times after the last point, in seconds, for snapshots
local m = manager.machine
local mem = m.devices[":maincpu"].spaces["program"]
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
-- the places of the fields in game_t (src/rules/rules.h)
local FLAGS, END_OF, SERVER, HITTER, MISS, SCORE = 0, 5, 7, 10, 11, tonumber(os.getenv("MP_SCORE") or "82")
local choice, e, saves, done = numbers("MP_CHOICE"), numbers("MP_END"), numbers("MP_SAVES"), nil
MP_KEEP = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    if t < 16 then return end
    if t < 17.5 then
        for i = 1, 4 do mem:write_u8(at.choice + i - 1, choice[i] or 0) end
        return
    end
    if not done and mem:read_u8(at.people_on) == 1 and mem:read_u8(at.g + FLAGS) & 8 == 8 and t > (tonumber(os.getenv("MP_AT") or "27")) then
        done = t
        mem:write_u8(at.g + END_OF, e[1]); mem:write_u8(at.g + END_OF + 1, 1 - e[1])
        mem:write_u8(at.g + HITTER, e[2]); mem:write_u8(at.g + MISS, 0)
        for s = 0, 1 do
            mem:write_u8(at.g + SCORE + 3 * s, s == e[2] and 3 or 0)
            mem:write_u8(at.g + SCORE + 3 * s + 1, e[3 + s])
        end
        mem:write_u8(at.g + FLAGS, 0x10)
    end
    while done and saves[1] and t >= done + saves[1] do
        table.remove(saves, 1)
        m.video:snapshot()
    end
end)
