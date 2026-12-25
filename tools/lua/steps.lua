-- A scenario as a list of steps (cfg/scenarios.json "STEPS", joined with ";"), run behind lockstep.lua, one look at it after each logic frame:
--   wait N | until COND [max]             let time pass (max: logic frames, default 3000; then the scenario has failed)
--   press BTNS | hold BTNS N | hold BTNS COND [max] | mash BTNS COND [max]          buttons joined with +, "2:" before them = pad 2
--   poke A=V ... | keep A=V ... | free    write to WRAM now (A|V: set bits, A~V: clear them) | after every logic frame | stop that
--   random N | randomright N | randomright COND [max]      pads as random_input.lua makes them
--   leave EXIT                            out of a level: what the goal does (EXIT 0000), a bonus barrel (0001 ...) or a lost life (FFFF)
--   win [EVENT]                           what the goal tells the Kongs ($0A82, default 0027), sent by the last object slot, which holds exit 0
--   tour N | tour COND [max]              from place to place by itself: enters what the map offers, leaves levels by their goal, talks its way
--                                         through the other screens; "AT <frame> ..." for each new place
--   want COND | say TEXT | show A ...     must be true now | a place that was reached | print words
--   @name                                 the steps of another scenario (tools/pclockstep.py puts them in)
-- A: hex offset in WRAM. V: 2 hex digits a byte, 4 a word. COND: A=V A!=V A<V A>V, A/M=V with a mask first, joined with &.
-- Writes are printed as "LP <logic frame> <address> <byte>": the program does the same after the same frame's fingerprint. "STEPS DONE" is the last
-- line of a scenario that got to its end, with "SRAMEND <hex>": the battery memory for a scenario that starts from it (SRAM_HEX).
local W, SR, S = emu.memType.snesWorkRam, emu.memType.snesSaveRam, emu.memType.snesMemory
local n, k, t, steps, kept = 0, 1, 0, {}, {}
local pads = {{}, {}}
for s in string.gmatch(STEPS, "[^;]+") do
  local w = {}
  for x in string.gmatch(s, "%S+") do w[#w + 1] = x end
  if #w > 0 then w.text = s; steps[#steps + 1] = w end
end
local function peek(a, size) local v = emu.read(a, W, false); if size == 2 then v = v | emu.read(a + 1, W, false) << 8 end; return v end
local function cond(c)
  for one in string.gmatch(c, "[^&]+") do
    local a, m, op, v = string.match(one, "^(%x+)/?(%x*)([!<>=]+)(%x+)$")
    if not a then error("condition: " .. one) end
    local x, y = peek(tonumber(a, 16), #v > 2 and 2 or 1), tonumber(v, 16)
    if m ~= "" then x = x & tonumber(m, 16) end
    if not ((op == "=" and x == y) or (op == "!=" and x ~= y) or (op == "<" and x < y) or (op == ">" and x > y)) then return false end
  end
  return true
end
local function poke(kv)
  local a, op, v = string.match(kv, "^(%x+)([=|~])(%x+)$")
  if not a or #v > 4 then error("poke: " .. kv) end
  a = tonumber(a, 16)
  for i = 1, #v > 2 and 2 or 1 do
    local b = tonumber(v, 16) >> (8 * (i - 1)) & 0xFF
    if op == "|" then b = peek(a + i - 1, 1) | b elseif op == "~" then b = peek(a + i - 1, 1) & ~b end
    emu.write(a + i - 1, b, W)
    print(string.format("LP %d %05X %02X", n, a + i - 1, b))
  end
end
local function buttons(s)
  local p, r = 1, {}
  if string.sub(s, 1, 2) == "2:" then p = 2; s = string.sub(s, 3) end
  for b in string.gmatch(s, "[^+]+") do r[b] = true end
  pads = {{}, {}}; pads[p] = r
end
local rs = SEED
local function rnd() rs = (rs * 1103515245 + 12345) % 2147483648; return rs >> 8 end
local left = 0
local function random(right)
  if left <= 0 then
    local h = {}
    for _, b in ipairs({"a", "b", "x", "y", "up", "down", "left", "right"}) do if rnd() % 4 == 0 then h[b] = true end end
    if h.up and h.down then h.down = nil end
    if h.left and h.right then h.right = nil end
    if right and rnd() % 4 ~= 0 then h.left = nil; h.right = true; h.y = true end
    pads = {h, h}; left = 4 + rnd() % 30                -- both pads: in a game of two the one whose turn it is counts
  end
  left = left - 1
end
local function leave(exit)
  poke("0512=810F"); poke("059D=" .. exit); poke("08C2|0002")
end
-- $20: the frame routine: $8CE9, $8CF1 map; $8608 with $24 = $8819 a level; $D3 level, $06B1 which map, $06AB place on it, $0512 brightness
local was, calm, visits, entered, ways, way, talk = "", 0, {}, {}, {}, "a", 0
local function tour()
  local r, level = peek(0x20, 2), peek(0x24, 2) == 0x8819
  local map = r == 0x8CE9 or r == 0x8CF1
  local now = map and string.format("map %X place %X", peek(0x6B1, 2), peek(0x6AB, 2)) or (r == 0x8608 and level) and string.format("level %X", peek(0xD3, 2))
    or string.format("screen %04X %04X step %04X", r, peek(0x24, 2), peek(0x67D, 2))
  pads = {{}, {}}
  if now ~= was then print("AT " .. n .. " " .. now); was = now; calm = 0 end
  if peek(0x512, 2) ~= 0x0F then calm = 0; return end
  calm = calm + 1
  if string.sub(now, 1, 5) == "level" then
    if calm == 30 then
      local d, t = peek(0xD3, 2), {}
      for i = 0, 7 do t[#t + 1] = string.format("%04X", peek(0x53D + 2 * i, 2)) end
      visits[d] = (visits[d] or -1) + 1
      print("AT " .. n .. " exits " .. table.concat(t, " ") .. " takes " .. visits[d] % 5)
      leave(string.format("%04X", visits[d] % 5)); calm = 0
    end
    return
  end
  if calm < 40 then return end
  local c, p = (calm - 40) % 60, (calm - 40) // 60
  if not map then                                 -- a screen: to the left is the way out as long as nobody talks; the last line of a menu
    if c == 0 then talk = talk % 6 + 1 end
    local b = ({"left", "b", "down", "down", "b", "start"})[talk]
    if c < (b == "down" and 56 or 4) then pads = {{[b] = true}, {}} end
  elseif c == 0 then
    if p % 7 == 6 or not entered[now] then entered[now] = true; way = "a"
    else ways[now] = (ways[now] or 0) + 1; way = ({"right", "up", "left", "down"})[ways[now] % 4 + 1] end
  end
  if map and c < 4 then pads = {{[way] = true}, {}} end
end
local function finish(text) print(text); emu.stop(0) end
local over = false
local function one()                               -- true: the step is done
  local w = steps[k]
  local v, max = w[1], 3000
  if v == "wait" then return t >= tonumber(w[2]) end
  if v == "until" then max = tonumber(w[3] or max); if cond(w[2]) then return true end
  elseif v == "press" then buttons(w[2]); if t >= 3 then pads = {{}, {}} end; return t >= 6
  elseif v == "hold" then
    buttons(w[2]); max = tonumber(w[4] or max)
    if tonumber(w[3]) and not string.find(w[3], "[=<>]") then if t >= tonumber(w[3]) then return true end; max = 1e9
    elseif cond(w[3]) then return true end
  elseif v == "mash" then
    buttons(w[2]); if t % 8 >= 3 then pads = {{}, {}} end; max = tonumber(w[4] or max)
    if cond(w[3]) then return true end
  elseif v == "poke" then for i = 2, #w do poke(w[i]) end; return true
  elseif v == "keep" then for i = 2, #w do kept[#kept + 1] = w[i] end; return true
  elseif v == "free" then kept = {}; return true
  elseif v == "random" or v == "randomright" then
    random(v == "randomright"); max = tonumber(w[3] or max)
    if tonumber(w[2]) then if t >= tonumber(w[2]) then return true end; max = 1e9 elseif cond(w[2]) then return true end
  elseif v == "leave" then leave(w[2]); return true
  elseif v == "win" then poke("1696=0000"); poke("1698=0000"); poke("0A84=1654"); poke("0A82=" .. (w[2] or "0027")); return true
  elseif v == "tour" then 
    if not tonumber(w[2]) then max = tonumber(w[3] or 20000); if cond(w[2]) then return true end elseif t >= tonumber(w[2]) then return true else max = 1e9 end
    tour()
  elseif v == "want" then if cond(w[2]) then return true end; max = -1
  elseif v == "say" then print("SAY " .. n .. " " .. w.text); return true
  elseif v == "show" then
    local r = {}
    for i = 2, #w do r[#r + 1] = string.format("%s:%04X", w[i], peek(tonumber(w[i], 16), 2)) end
    print("SHOW " .. n .. " " .. table.concat(r, " ")); return true
  else error("step: " .. w.text) end
  if t > max then over = true; finish(string.format("STEPFAIL %d step %d:%s", n, k, " " .. w.text)) end
  return false
end
local function step()
  n = n + 1
  if over then return end
  local ok, err = pcall(function()
    for _, kv in ipairs(kept) do poke(kv) end
    while one() do
      pads = {{}, {}}
      k = k + 1; t = 0
      if k > #steps then
        over = true
        local h = {}
        for i = 0, 0x7FF do h[#h + 1] = string.format("%02X", emu.read(i, SR, false)) end
        print("SRAMEND " .. table.concat(h))
        finish("STEPS DONE " .. n)
        return
      end
    end
    t = t + 1
  end)
  if not ok then over = true; finish("STEPFAIL " .. n .. " " .. tostring(err)) end
end
for a in string.gmatch(WAITS, "%x+") do
  a = tonumber(a, 16)
  emu.addMemoryCallback(step, emu.callbackType.exec, a, a, emu.cpuType.snes, S)
end
-- the Mesen built here takes the port from the third argument (LuaApi::SetInput pads three to four and reads from the end)
emu.addEventCallback(function() emu.setInput(pads[1], 0, 0); if PADS == 2 then emu.setInput(pads[2], 0, 1) end end, emu.eventType.inputPolled)
-- What the game really reads from port 2: emu.read's peek at $421A gives the upper byte twice (Mesen2, InternalRegisters::Peek), so the second
-- number of lockstep.lua's JOY lines cannot be used. tools/pclockstep.py puts this one in its place.
if PADS == 2 then
  local low = 0
  for _, b in ipairs({0, 0x800000}) do
    emu.addMemoryCallback(function(_, v) low = v & 0xFF end, emu.callbackType.read, b + 0x421A, b + 0x421A, emu.cpuType.snes, S)
    emu.addMemoryCallback(function(_, v) print(string.format("JOY2 %04X", low | (v & 0xFF) << 8)) end, emu.callbackType.read, b + 0x421B, b + 0x421B, emu.cpuType.snes, S)
  end
end
if SRAM_HEX then
  emu.addMemoryCallback(function()
    for i = 0, 0x7FF do emu.write(i, tonumber(string.sub(SRAM_HEX, i * 2 + 1, i * 2 + 2), 16), SR) end
  end, emu.callbackType.exec, 0x0083F7, 0x0083F7, emu.cpuType.snes, S)
end
