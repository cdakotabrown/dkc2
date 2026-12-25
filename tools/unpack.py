#!/usr/bin/env python3
"""Unpacks the game's packed blocks. The format: docs/loader.md; made from reading $BB8D91 and compared with it.

  tools/unpack.py C2FAC9 [-o file]     the block at that address
  tools/unpack.py --set 1              a tile set of $BB80B0: every block, where it goes, its size
  tools/unpack.py --sets               all 62 of them
  tools/unpack.py --check calls.txt    compares with what the original left in memory. calls.txt: lines "U <address> <length> <crc32>"
                                       as tools/lua/unpack_probe.lua prints them
Output files are parts of the ROM: only into ignored folders (build/)."""
import argparse, os, sys, zlib
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game


def unpack(rom, address, limit=0x10000):
    """-> (data, number of packed bytes). `address`: CPU address in banks $C0-$FF."""
    base = address & 0x3FFFFF
    # head: 1 unused, 2 bytes for runs, 2 bytes, 1 word, 16 words; then nibbles, the high one of a byte first
    run_a, run_b, byte_a, byte_b = rom[base + 1:base + 5]
    word_a, table = rom[base + 5:base + 7], [rom[base + 7 + 2 * i:base + 9 + 2 * i] for i in range(16)]
    at, out = 2 * (base + 0x27), bytearray()

    def nibble():
        nonlocal at
        b = rom[at >> 1]
        at += 1
        return b & 15 if not at & 1 else b >> 4

    def number(n):
        v = 0
        for _ in range(n): v = v << 4 | nibble()
        return v

    def copy(n, distance):
        if not 0 < distance <= len(out): raise ValueError("distance %d at output %d" % (distance, len(out)))
        for _ in range(n): out.append(out[-distance])

    while len(out) <= limit:
        c = nibble()
        if c == 0:
            n = nibble()
            if n == 0: return bytes(out), ((at + 1) >> 1) - base
            for _ in range(n): out.append(number(2))
        elif c == 1: out.append(number(2))
        elif c == 2: out.append(number(2)); out.append(number(2))
        elif c == 3: n = nibble() + 3; out += bytes([number(2)]) * n
        elif c == 4: out += bytes([run_a]) * (nibble() + 3)
        elif c == 5: out += bytes([run_b]) * (nibble() + 3)
        elif c == 6: out += word_a
        elif c == 7: out.append(byte_a)
        elif c == 8: out.append(byte_b)
        elif c == 9:                                # a word at once: at distance 2 it is the last word again
            d = nibble() + 2
            copy(2, d)
        elif c == 10: n = nibble() + 3; copy(n, n + number(2))
        elif c == 11: n = nibble() + 3; copy(n, 0x103 + number(3))
        elif c == 12: n = nibble() + 3; copy(n, number(4))
        elif c == 13: copy(1, 1)
        elif c == 14: copy(2, 2)
        else: out += table[nibble()]
    raise ValueError("no end")


def tile_set(rom, number):
    """-> [(address, VRAM word address, size in VRAM, packed)]"""
    w = lambda a: rom[a] | rom[a + 1] << 8
    r = 0x3D819A + w(0x3D819A + 2 * number)
    out = []
    while rom[r]:
        out.append((rom[r] << 16 | w(r + 1), w(r + 3) & 0x7FFF, w(r + 5), rom[r + 4] >> 7))
        r += 7
    return out


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("address", nargs="?"); ap.add_argument("-o"); ap.add_argument("--set", type=int); ap.add_argument("--sets", action="store_true"); ap.add_argument("--check")
    a = ap.parse_args()
    rom = open(os.path.join(game.DIR, game.ROM), "rb").read()
    if a.address:
        data, packed = unpack(rom, int(a.address, 16))
        print("$%s: %d bytes from %d, crc %08X" % (a.address.upper(), len(data), packed, zlib.crc32(data)))
        if a.o: open(a.o, "wb").write(data)
    if a.set is not None or a.sets:
        for s in range(62) if a.sets else [a.set]:
            for addr, vram, size, packed in tile_set(rom, s):
                n = "%d bytes from %d" % (lambda d: (len(d[0]), d[1]))(unpack(rom, addr)) if packed else "not packed"
                print("set %2d  $%06X -> VRAM $%04X  %5d bytes  %s" % (s, addr, vram, size, n))
    if a.check:
        seen, bad = {}, 0
        for l in open(a.check):
            f = l.split()
            if len(f) == 4 and f[0] == "U": seen[int(f[1], 16)] = (int(f[2]), int(f[3], 16))
        for addr, (n, crc) in sorted(seen.items()):
            try: data = unpack(rom, addr)[0]
            except (ValueError, IndexError) as e: data = b""; print("  $%06X: %s" % (addr, e))
            if (len(data), zlib.crc32(data)) != (n, crc): bad += 1; print("  $%06X differs: %d bytes, the original has %d" % (addr, len(data), n))
        print("%d different blocks compared, %d differ" % (len(seen), bad))
        sys.exit(bad != 0 or not seen)


if __name__ == "__main__":
    main()
