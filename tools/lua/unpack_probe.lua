-- Every block that the original's unpacker ($BB8D91, $BB8D9E) unpacks: "U <address> <length> <crc32 of what it leaves in bank $7F>", each block once.
-- For tools/unpack.py --check. LEVEL=n goes to a stage (random_input.lua).
local W, S = emu.memType.snesWorkRam, emu.memType.snesMemory
local r = function(a) return emu.read(a, W, false) | emu.read(a + 1, W, false) << 8 end
local crcs = {}
for i = 0, 255 do
  local c = i
  for _ = 1, 8 do c = (c & 1 == 1) and (c >> 1 ~ 0xEDB88320) or c >> 1 end
  crcs[i] = c
end
local seen, open, target = {}, nil, 0
local function on(address, fn) emu.addMemoryCallback(fn, emu.callbackType.exec, address, address, emu.cpuType.snes, S) end
on(0xBB8DAE, function() open = (r(0x36) & 0xFF) << 16 | r(0x34); target = r(0x38) end)       -- both entries come together here
on(0xBB8E44, function()                                                                       -- the end: X = behind the last byte
  if not open or seen[open] then return end
  seen[open] = true
  local n, c = (emu.getState()["cpu.x"] - target) & 0xFFFF, 0xFFFFFFFF
  for i = 0, n - 1 do c = c >> 8 ~ crcs[(c ~ emu.read(0x10000 + ((target + i) & 0xFFFF), W, false)) & 0xFF] end
  print(string.format("U %06X %d %08X", open, n, c ~ 0xFFFFFFFF))
  open = nil
end)
