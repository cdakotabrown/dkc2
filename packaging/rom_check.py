#!/usr/bin/env python3
"""Does a file or package contain anything of the ROM?   packaging/rom_check.py rom file...

Fails if 32 bytes in a row of any file inside the archives (or of the plain files) also occur in the ROM. Files are also
looked at as if their bytes were spread out to 16 or 32 bits (a table of the ROM as C ints). Runs that are blank but for
fewer than 8 bytes, a few repeated bytes or patterns, or count up or down in even steps (with at most two places where the
step breaks: see BREAKS) are nobody's data and are allowed.
Compressed or converted data would not be recognised by this, so make_packages.py also has a list of the files that may be
in a package, and audit.py looks for tables written as text.

After umihara-kawase/packaging/rom_check.py (same author, MIT). New here: with numpy the 4 MiB of this ROM are looked up by a
checksum of each run first (a set of all runs would take half a gigabyte); every hit is then compared byte for byte, so
the result is the same as without numpy."""
import functools, sys, tarfile, zipfile, zlib
try:
    import numpy as np
except ImportError:
    np = None

RUN = 32
BLANK = 8            # fewer bytes than this that differ from the commonest one: as good as blank (zeros between two numbers)
PLAIN = 10           # deflates to this or less: FF 00 FF 00..., 4 4 4 4 5 5 5 5... (half of the ROM's runs need 32 or more)
BREAKS = 2           # a ramp may break its step this often: 0 2 4 ... 252 255, or 16-bit numbers whose low byte carries. Met in the programs:
                     # SDL2's lookup_7 (0, 2 ... 252, 255; the ROM has the same table at offset $E1F4), the exe's relocation table (AD60 AD70 ...
                     # AED0: the ROM has pointers in such steps at $3AAD30), gcc's constant 1, 2 ... 31, 0 for a loop in video_beam.c
PIECE = 4 << 20


@functools.lru_cache(maxsize=1 << 18)                 # programs are full of the same few runs: zeros, padding
def trivial(run):
    if len(run) - max(map(run.count, set(run))) < BLANK or len(zlib.compress(run, 9)) - 8 <= PLAIN:
        return True
    for k in (1, 2, 4):                               # ramps of bytes, words...: every lane counts in even steps,
        breaks = 0                                    # but for at most BREAKS places in all (a carry, a wrap, a limit)
        for start in range(k):
            lane = run[start::k]
            steps = [(b - a) & 0xFF for a, b in zip(lane, lane[1:])]
            breaks += len(steps) - max(map(steps.count, set(steps)))
        if breaks <= BREAKS:
            return True
    return False


def sums(data):
    """a 64-bit checksum of each run of RUN bytes"""
    a = np.frombuffer(data, dtype=np.uint8)
    words = np.zeros(len(a) - 7, dtype=np.uint64)
    for k in range(8):
        words |= a[k:k + len(words)].astype(np.uint64) << np.uint64(8 * k)
    n = len(a) - RUN + 1
    h = words[:n].copy()
    for k in (8, 16, 24):
        h *= np.uint64(0x9E3779B97F4A7C15)
        h ^= h >> np.uint64(29)
        h += words[k:k + n]
    return h


class Rom:
    def __init__(self, data):
        self.data = data
        if np is None:
            self.runs = {data[i:i + RUN] for i in range(len(data) - RUN + 1)}
        else:
            self.sums = np.unique(np.concatenate([sums(data[i:i + PIECE + RUN - 1]) for i in range(0, len(data) - RUN + 1, PIECE)]))

    def places(self, data):
        """where a run of data may be one of the ROM, in rising order"""
        if np is None:
            runs = self.runs
            return (i for i in range(len(data) - RUN + 1) if data[i:i + RUN] in runs)
        def some():
            for start in range(0, len(data) - RUN + 1, PIECE):
                h = sums(data[start:start + PIECE + RUN - 1])
                at = np.searchsorted(self.sums, h)
                at[at == len(self.sums)] = 0
                for i in np.nonzero(self.sums[at] == h)[0]:
                    yield start + int(i)
        return some()

    def find(self, data, spread=False):
        """offsets (in data, in the ROM, length) of common runs that count"""
        found, end = [], 0
        for i in self.places(data):
            if i < end:
                continue
            run = bytes(data[i:i + RUN])
            if trivial(run) or spread and not run.strip(b"\x00\xff"):
                continue                              # every 4th byte of machine code: the top bytes of jump distances are 00 or FF, 32 of them are 32
                                                      # bits and met a striped stretch of the ROM by chance (dkc2_headless $511E73, ROM $332400, 2026-12-25).
                                                      # Only in the spread-out views, only these two values; whole such runs of the ROM are not anybody's table
            at = self.data.find(run)
            if at < 0:                                # two runs with one checksum
                continue
            end = i + RUN
            while end < len(data) and data[i:end + 1] == self.data[at:at + end + 1 - i]:
                end += 1
            found.append((i, at, end - i))
        return found


def views(data):
    yield "", data
    for phase in range(2):
        yield " (every 2nd byte from %d)" % phase, data[phase::2]
    for phase in range(4):
        yield " (every 4th byte from %d)" % phase, data[phase::4]
    for phase in range(0, 4, 2):
        n = len(data[phase + 1::4])
        words = bytearray(2 * n)
        words[0::2], words[1::2] = data[phase::4][:n], data[phase + 1::4]
        yield " (every 2nd word from %d)" % phase, bytes(words)


def contents(path):
    if path.endswith(".zip"):
        with zipfile.ZipFile(path) as z:
            for n in z.namelist():
                if not n.endswith("/"):
                    yield path + ":" + n, z.read(n)
    elif path.endswith((".tar.gz", ".tgz")):
        with tarfile.open(path) as t:
            for m in t:
                if m.isfile():
                    yield path + ":" + m.name, t.extractfile(m).read()
    else:
        yield path, open(path, "rb").read()


def check_bytes(rom, name, data, tell=print):
    ok = True
    for how, view in views(data):
        if len(view) < RUN:
            continue
        for a, b, n in rom.find(view, spread=bool(how))[:20]:
            ok = False
            tell("ROM DATA in %s%s: %d bytes at $%X are ROM offset $%X: %s..." % (name, how, n, a, b, view[a:a + 16].hex(" ")))
    return ok


def check(rom, paths, tell=print):
    ok = True
    for path in paths:
        for name, data in contents(path):
            ok &= check_bytes(rom, name, data, tell)
    return ok


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    good = check(Rom(open(sys.argv[1], "rb").read()), sys.argv[2:])
    print("no ROM data found" if good else "ROM data found")
    sys.exit(0 if good else 1)
