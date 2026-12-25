-- What a forced level does (LEVEL=n): the programs it chose ($94 upload, $96 frame), whether it is still running, how far the camera got.
local W = emu.memType.snesWorkRam
local r = function(a) return emu.read(a, W, false) | emu.read(a + 1, W, false) << 8 end
local last, started = "", nil
onFrame(function()
  local k = string.format("D3=%02X 24=%04X 94=%02X 96=%02X", r(0xD3), r(0x24), r(0x94), r(0x96))
  if k ~= last then print("MODE " .. frame .. " " .. k); last = k end
  if frame == FRAMES then print("END " .. k .. string.format(" kong x %04X y %04X", r(0x0DE8), r(0x0DEC))) end
end)
