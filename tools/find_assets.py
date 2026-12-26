#!/usr/bin/env python3
"""Finds everything in the ROM that the program reads as data, and writes the catalogue of the asset files. After umihara-kawase/tools/find_assets.py (same author).

  tools/find_assets.py watch [--exe FILE] [--levels all] [--seeds 1-2] [--replays all] [--native] [--jobs 3]
                             plays and notes every read of ROM: build/romwatch.npz. Needs a build with PC_DEFS=-DPC_ROMWATCH (pc/src/assets_watch.c).
                             Adds to what earlier runs have seen; --fresh begins anew
  tools/find_assets.py colours [--exe FILE] [--levels all] [--seeds 1-2] ...
                             plays and notes which colours each tile is shown with: build/colourwatch.npz; the same build
  tools/find_assets.py       (without a word) writes cfg/assets.txt, pc/src/assets_table.h and pc/src/assets_colours.h from build/romwatch.npz, build/disasm.json and the formats the documents describe

cfg/assets.txt has addresses, sizes and names, no contents. What it says, and what the files are: docs/assets.md."""
import argparse, glob, hashlib, json, os, subprocess, sys, tempfile, zlib
from concurrent.futures import ThreadPoolExecutor
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game, unpack
from cover import LEVELS
from disasm import OPS, cpu_addr, rom_off

SIZE = 0x400000
WATCH = os.path.join(game.ROOT, "build/romwatch.npz")
DMA, CODE, CPU, C = 1, 2, 4, 8                               # who read: pc/src/assets_watch.c


# ---- plays: also used by tools/check_assets.py ----------------------------------------------------------------------------

def numbers(text):
    lo, _, hi = str(text).partition("-")
    return range(int(lo), int(hi or lo) + 1)


def numbers_list(text): return [int(x) for x in str(text).split(",") if x]


def plays(levels="all", seeds="1", replays="all", native=False, frames=4000, tours=""):
    """-> [(name, environment, arguments between program and ROM, arguments behind the ROM)]"""
    out = []
    for extra in numbers_list(tours):                        # the wide view's camera tours (tools/check_wide.py): they show what a play does not get to
        for l in LEVELS if levels == "all" else [int(x) for x in levels.split(",")]:
            out.append(("tour %d +%d" % (l, extra), dict(WIDE=str(extra), WIDE_TOUR="3", SEED="1", RIGHT="1", LEVEL=str(l), FRAMES="30000"), [], []))
    if tours: return out
    mode = ["--enhanced"] if native else ["--parity"]
    more = {"NATIVE": "1", "HASH_EVERY": "10"} if native else {}
    if levels:
        for s in numbers(seeds):
            for l in LEVELS if levels == "all" else [int(x) for x in levels.split(",")]:
                out.append(("%slevel %d seed %d" % ("C: " if native else "", l, s), dict(more, FRAMES=str(frames), LEVEL=str(l), SEED=str(s), RIGHT="1"), mode, []))
        if levels == "all": out.append(("%sattract" % ("C: " if native else ""), dict(more, FRAMES="9000"), mode, []))
    if replays and not native:
        for p in sorted(glob.glob(os.path.join(game.ROOT, "build/lockstep/*.replay"))):
            n = os.path.basename(p)[:-7]
            if replays == "all" or n in replays.split(","): out.append(("replay " + n, {}, mode, [p]))
    return out


def play(exe, job, rom, env=None, timeout=300):
    name, e, before, behind = job
    clean = {k: v for k, v in os.environ.items() if k not in ("FRAMES", "LEVEL", "SEED", "RIGHT", "NATIVE", "HASH_EVERY") and not k.startswith("WIDE")}
    return subprocess.run([exe] + before + [rom] + behind, env=dict(clean, **e, **(env or {})), capture_output=True, text=True, timeout=timeout)


def load_watch():
    if not os.path.exists(WATCH): return np.zeros(SIZE, np.uint8), np.zeros(SIZE, np.uint32), []
    z = np.load(WATCH)
    return z["who"], z["reader"], list(z["runs"])


def watch(a):
    who, reader, runs = load_watch()
    if a.fresh: who, reader, runs = np.zeros(SIZE, np.uint8), np.zeros(SIZE, np.uint32), []
    jobs = plays(a.levels, a.seeds, a.replays, a.native, a.frames, a.tours)

    def one(job):
        with tempfile.NamedTemporaryFile(dir=os.path.join(game.ROOT, "build"), prefix="romwatch") as f:
            try: p = play(a.exe, job, os.path.join(game.DIR, game.ROM), {"ROMWATCH": f.name})
            except subprocess.TimeoutExpired: return job[0], None, "time limit"
            return job[0], open(f.name).read(), p.stderr.strip()[:200] if p.returncode else ""
    with ThreadPoolExecutor(a.jobs) as ex:
        for name, text, err in ex.map(one, jobs):
            new = 0
            for line in (text or "").splitlines():
                at, n, w, pc = (int(x, 16) for x in line.split())
                old = who[at:at + n]
                fresh = old == 0
                new += int(fresh.sum())
                reader[at:at + n][fresh] = pc
                if w & CODE and (old & CODE == 0).any(): print("  %s: the interpreter took %06X, %d bytes, at %06X" % (name, at, n, pc))
                old |= np.uint8(w)
            if name not in runs: runs.append(name)
            if err or not text: print("  %s: %s" % (name, err or "nothing was written"))
            if new: print("  %s: %d bytes new" % (name, new), flush=True)
    np.savez_compressed(WATCH, who=who, reader=reader, runs=np.array(runs))
    print("%d plays, %d in all; bytes read so far: %d (%d by DMA, %d by the CPU, %d by readable C, %d as instructions by the interpreter)"
          % (len(jobs), len(runs), (who > 0).sum(), (who & DMA > 0).sum(), (who & CPU > 0).sum(), (who & C > 0).sum(), (who & CODE > 0).sum()))


# ---- colours: which 15 colours of the ROM is a tile shown with? ----------------------------------------------------------------

COLOURS = os.environ.get("DKC2_COLOURWATCH") or os.path.join(game.ROOT, "build/colourwatch.npz")       # another file: to make the table as it was before more plays were watched


def load_colours():
    if not os.path.exists(COLOURS): return {}, []
    z = np.load(COLOURS)
    return {tuple(int(x) for x in k): int(n) for k, n in zip(z["keys"], z["counts"])}, list(z["runs"])


def colours(a):
    seen, runs = ({}, []) if a.fresh else load_colours()
    jobs = [j for j in plays(a.levels, a.seeds, a.replays, a.native, a.frames, a.tours) if j[0] not in runs]      # a play that was watched already says nothing new

    def one(job):
        with tempfile.NamedTemporaryFile(dir=os.path.join(game.ROOT, "build"), prefix="colourwatch") as f:
            try: p = play(a.exe, job, os.path.join(game.DIR, game.ROM), {"COLOURWATCH": f.name})
            except subprocess.TimeoutExpired: return job[0], ""
            return job[0], open(f.name).read()
    with ThreadPoolExecutor(a.jobs) as ex:
        for name, text in ex.map(one, jobs):
            if not text: print("  %s: nothing was written" % name)
            if name in runs or not text: continue
            runs.append(name)
            for line in text.splitlines():
                t, bits, c, part, n = line.split()
                k = (int(t, 16), int(bits), int(c, 16), int(part))
                seen[k] = seen.get(k, 0) + int(n)
    np.savez_compressed(COLOURS, keys=np.array(list(seen), np.int64), counts=np.array(list(seen.values()), np.int64), runs=np.array(runs))
    print("%d plays in all, %d pairs of tile and colours" % (len(runs), len(seen)))


class Shown:
    """what the plays have shown, with the colours looked up in the ROM: of(tile, bits) -> {(address in $FD, part): how often}. Colours that are not in the ROM (darker, moving) are left out."""
    def __init__(self):
        at, self.by_tile, self.unknown = {}, {}, 0
        for o in range(0x3D0000, 0x3DFFE2): at.setdefault(zlib.crc32(rom[o:o + 30]), o & 0xFFFF)
        for (t, bits, c, part), n in load_colours()[0].items():
            if c not in at: self.unknown += 1; continue
            d = self.by_tile.setdefault((t, bits), {})
            d[at[c], part] = d.get((at[c], part), 0) + n
    def of(self, tile, bits=4): return self.by_tile.get((zlib.crc32(tile), bits), {})


def animations():
    """-> for each animation the numbers of the object's own pictures in it (docs/anim.md). A script is followed from its beginning to its end or a jump."""
    size = {0x80: 0, 0x94: 0, 0x81: 3, 0x82: 3, 0x83: 3, 0x84: 3, 0x85: 6, 0x86: 10, 0x87: 8, 0x88: 5, 0x89: 6, 0x8A: 10, 0x8B: 8, 0x8C: 5, 0x8D: 8, 0x8E: 3, 0x8F: 5, 0x90: 5, 0x91: 4, 0x92: 2, 0x93: 3}
    out = []
    for n in range(0x340):
        at, own, there = w(0xF90000 + 4 * n), set(), set()
        while at and at < 0xD000 and at not in there:
            there.add(at)
            c = b(0xF90000 + at)
            if c < 0x80: own.add(w(0xF90000 + at + 1) // 4); at += 3; continue
            if c not in size: break
            if c in (0x85, 0x86, 0x87, 0x89, 0x8A, 0x8B, 0x8D): own.add(w(0xF90000 + at + 2) // 4)
            if c == 0x82: at = w(0xF90000 + at + 1); continue
            if not size[c]: break
            at += size[c]
        out.append(own)
    return out


def animation_scripts():
    """-> (bytes of bank $F9 from its beginning that the list of the animations and their scripts take, the places where a command begins that the list leads to). docs/anim.md"""
    size = {0x80: 1, 0x94: 1, 0x81: 3, 0x82: 3, 0x83: 3, 0x84: 3, 0x85: 6, 0x86: 10, 0x87: 8, 0x88: 5, 0x89: 6, 0x8A: 10, 0x8B: 8, 0x8C: 5, 0x8D: 8, 0x8E: 3, 0x8F: 5, 0x90: 5, 0x91: 4, 0x92: 2, 0x93: 3}
    first = min(w(0xF90000 + 4 * n) for n in range(0x340) if w(0xF90000 + 4 * n))
    todo, seen = [w(0xF90000 + 4 * n) for n in range(first // 4)], {}
    while todo:
        at = todo.pop()
        while at and at < 0xD000 and at not in seen:
            c = b(0xF90000 + at)
            n = 3 if c < 0x80 else size.get(c)
            if n is None: break
            seen[at] = n
            if c == 0x82: todo.append(w(0xF90000 + at + 1))
            if c == 0x8F: todo.append(w(0xF90000 + at + 3))
            if c == 0x91: todo.append(w(0xF90000 + at + 2))
            if c in (0x80, 0x94, 0x82, 0x90, 0x92): break
            at += n
    last = max(seen)
    end = last + seen[last]
    if b(0xF90000 + last) == 0x80 and not b(0xF90000 + end): end += 1           # the 00 behind `again`
    return end, seen


def spawn_scripts():
    """-> (where in bank $FF the last spawn script ends, {place: bytes} of the commands). The scripts are found from the list of 274 at $FF047E, from the kinds of things at $FBE800
    (words up to the first 0) and from the scripts that others include; a list's entry that does not read as a script up to its end is none. docs/loader.md, c/loader_spawn.c"""
    size = {0x80: 2, 0x81: 4, 0x83: 4, 0x84: 4, 0x8C: 4, 0x8D: 4, 0x85: 4, 0x86: 6, 0x87: 6, 0x88: 2, 0x89: 10, 0x8E: 10, 0x8A: 28, 0x8B: 4}
    todo, seen = [w(0xFF047E + 2 * i) for i in range(274)], {}
    k = 0
    while w(0xFBE800 + k): todo.append(w(0xFBE800 + k)); k += 2
    while todo:
        at, path = todo.pop(), []
        while at not in seen and at >= 0x047E and len(path) < 400:
            word = w(0xFF0000 + at)
            n = (4 if word < 0x80 else 0) if word < 0x8000 else size.get(word >> 8, 0) if not word & 0xFF else 0
            if not n or at + n > 0x10000: path = []; break
            path.append((at, n))
            if word == 0x8000: break
            at += n
        else:
            if at not in seen: path = []
        for at, n in path:
            seen[at] = n
            if w(0xFF0000 + at) == 0x8300: todo.append(w(0xFF0000 + at + 2))
    return max(at + n for at, n in seen.items()), seen


def picture_colours(shown, told=False):
    """-> for each picture the address of the colours that most of its tiles were seen with; else, if all pictures of an animation that were seen have the same colours, those, too, for its
    others: an animation belongs to one object. 0 = not known"""
    out = [0] * 3456
    for n, (a, head, tiles) in pictures().items():
        votes = {}
        for t in range(tiles):
            o = (a & 0x3FFFFF) + head + 32 * t
            for (c, _), k in shown.of(rom[o:o + 32]).items(): votes[c] = votes.get(c, 0) + 1 + k / 1e9     # tiles; how often decides between equals
        if votes:
            best = max(votes, key=votes.get)
            if votes[best] * 2 >= tiles: out[n] = best               # half of them at least: a plain tile that several pictures have says nothing
    number = pictures()
    first = {}
    for n in number: first[number[n][0]] = n
    seen, more = list(out), {}
    for own in animations():
        own = {first.get(l(0xBC8000 + 4 * n)) for n in own if n < 3456} - {None}
        c = {seen[n] for n in own if seen[n]}
        if len(c) == 1:
            for n in own:
                if not seen[n] and number[n][2]: more.setdefault(n, set()).update(c)
    for n, c in more.items():
        if len(c) == 1: out[n] = min(c)
    if told: print("colours: %d pictures seen, %d more by their animation" % (sum(1 for x in seen if x), sum(1 for x, y in zip(seen, out) if y and not x)))
    return out


def pictures():
    """the pictures of the objects by their (first) number -> (address, bytes of head and places, tiles). docs/level.md"""
    out, there = {}, set()
    for n in range(3456):
        a = l(0xBC8000 + 4 * n)
        if not a or a in there: continue
        there.add(a)
        brings, sprites = 4 * n >= 0x2C5, b(a) + b(a + 1) + b(a + 3)
        out[n] = (a, (8 if brings else 5) + 2 * sprites, b(a + 5) + (b(a + 7) & 15) if brings else 0)
    return out


def own_forms():
    """-> {file: [[offset, bytes]]} for the files that are more than plain pieces of the ROM, in the order in which pc/src/assets_forms.c wants the bytes"""
    out = {}
    for a, size, kind, file in known_formats():
        if "." in file and not kind.startswith("picture"): out.setdefault(file, []).append([a & 0x3FFFFF, size])
    for n, (a, head, tiles) in pictures().items():
        name = "sprites/pictures_%04d-%04d" % (n // 64 * 64, n // 64 * 64 + 63)
        out.setdefault(name + ".json", []).append([a & 0x3FFFFF, head])
        if tiles: out.setdefault(name + ".png", []).append([(a & 0x3FFFFF) + head, 32 * tiles])
    return out


def layer_colours():
    """-> [(CPU address, bytes)]"""
    sent = load_watch()[0][0x3D0000:0x3D5FEE] & DMA > 0
    starts = {w(0xB5BC2A + 2 * y) for y in range(21)} | {w(0xFD479E + 21 * i + 6) for i in range(51)} | {int(x) for x, _ in stretches(sent)}
    starts = sorted(x for x in starts if 0 < x < 0x5FEE)
    out = []
    for x, following in zip(starts, starts[1:] + [0x5FEE]):
        while x < following:
            n = 0
            while n < 256 and x + n + 2 <= following and sent[x + n:x + n + 2].all() and w(0xFD0000 + x + n) < 0x8000: n += 2
            if n >= 32: out.append((0xFD0000 + x, n))
            if n < 256: break
            x += n
    return out


def object_colours():
    """-> [(CPU address, bytes)]. $FD61C2-$FD79E1 is nothing but colours: no word has bit 15, and the table before it ends there. Cut where a palette begins that is not a multiple of 15
    colours away from the last cut, by the table, the spawn scripts and what a DMA sent."""
    FIRST, END = 0x61C2, 0x79E2
    if any(w(0xFD0000 + x) >= 0x8000 for x in range(FIRST, END, 2)): sys.exit("$FD61C2: not only colours")
    starts = {w(0xFD5FEE + 2 * i) for i in range((FIRST - 0x5FEE) // 2)} | {FIRST + int(x) for x, _ in stretches(load_watch()[0][0x3D0000 + FIRST:0x3D0000 + END] & DMA > 0)}
    cuts = [FIRST]
    for x in sorted(x for x in starts if FIRST < x < END):
        if (x - cuts[-1]) % 30: cuts.append(x)
    return [(0xFD0000 + x, min(480, y - x)) for a, y in zip(cuts, cuts[1:] + [END]) for x in range(a, y, 480)]


UNPACKER = (0xBB8D91, 0xBB91AF)                       # Unpack up to BuildNibbleTables (cfg/labels.d): whoever reads a byte of ROM from in there unpacks it


def screen_blocks(found=[]):
    """-> [(CPU address, packed bytes)] of the packed blocks that the game's code names itself (screens: title, menus, map, endings; docs/title.md) and no list of the ROM does. They are
    found by who read them in the watched plays: a stretch whose first reader is the unpacker begins behind a block's first byte, which nobody looks at (docs/loader.md,
    "Compression"). Blocks of the tile sets and of the layouts are left out: they have their lists. (The way of finding them: after ../dkc3/tools/assets_map.py, which notes the unpacker's calls.)"""
    if found: return found[0]
    who, reader, _ = load_watch()
    taken = {}                                            # a plain block is named by several sets with several sizes: the smallest is the block, the others send what lies behind it, too
    for n in range(62):
        for a, _, size, packed in unpack.tile_set(rom, n): taken[a & 0x3FFFFF] = min(unpack.unpack(rom, a)[1] if packed else size, taken.get(a & 0x3FFFFF, SIZE))
    for y in range(21):
        for a in (l(0xB5BAEF + 3 * y), l(0xB5BB2E + 3 * y)): taken[a & 0x3FFFFF] = unpack.unpack(rom, a)[1]
    taken = sorted(taken.items())
    r = reader.astype(np.int64) & 0xFFFFFF
    out, done = [], 0
    for a, _ in stretches((who != 0) & (r >= UNPACKER[0]) & (r < UNPACKER[1])):
        at = a - 1
        if at < done or any(t <= at < t + n for t, n in taken): continue
        try: data, used = unpack.unpack(rom, at | 0xC00000)
        except ValueError: continue
        if not data or len(data) & 1: continue
        out.append((at | 0xC00000, used)); done = at + used
    found.append(out)
    return out


def tile_blocks(shown=[None]):
    """-> {CPU address: (file, bytes in the ROM, packed, bits per dot, [(address of the colours or 0, which 4 of the 16, tiles)])} for the blocks of the tile sets that are tiles by what
    was seen: a tenth of those that are not empty at least, and no more than 16 lines of colours. The others (maps, pictures of 256 colours, never seen) stay as they are."""
    if shown[0] is None: shown[0] = Shown()
    out = {}
    blocks = [(a, size, packed, "tiles/set_%02d_%d.png" % (s, k), 0.1) for s in range(62) for k, (a, _, size, packed) in enumerate(unpack.tile_set(rom, s))]
    blocks += [(a, used, True, "screens/tiles_%06X.png" % a, 0.5) for a, used in screen_blocks()]      # a screen's tile map may hold a few numbers that look like a tile seen elsewhere
    if True:
        for a, size, packed, name, least in blocks:
            if a in out: continue
            data, size = unpack.unpack(rom, a) if packed else (rom[a & 0x3FFFFF:(a & 0x3FFFFF) + size], size)
            best = None
            for bits in (4, 2):
                tiles = [data[i:i + 8 * bits] for i in range(0, len(data), 8 * bits)]
                votes = [shown[0].of(t, bits) for t in tiles]
                full = sum(1 for t in tiles if any(t))
                share = sum(1 for v in votes if v) / max(full, 1)
                if share >= least and (best is None or share > best[0]): best = (share, bits, votes)
            out[a] = None
            if not best: continue
            total = {}
            for v in best[2]:
                for c, n in v.items(): total[c] = total.get(c, 0) + 1
            runs, last = [], (0, 0)
            for v in best[2]:
                c = max(v, key=lambda c: (total[c], v[c])) if v else (0, 0)
                if runs and runs[-1][0] == c: runs[-1][1] += 1
                else: runs.append([c, 1])
            if len({c[0] for c, _ in runs}) > 16: continue
            out[a] = (name, size, packed, best[1], [(c[0], c[1], n) for c, n in runs])
    return {a: b for a, b in out.items() if b}


# ---- what the formats say: every file, table or list that can be followed from its pointers ----------------------------------

ROM = np.fromfile(os.path.join(game.DIR, game.ROM), np.uint8)
rom = ROM.tobytes()
b = lambda a: rom[a & 0x3FFFFF]
w = lambda a: b(a) | b(a + 1) << 8
l = lambda a: w(a) | b(a + 2) << 16


def known_formats():
    """-> [(CPU address, bytes, kind, file)]. Two entries may share bytes (a block whose length is rounded up); the first in the list keeps them."""
    out = []
    add = lambda a, n, kind, file: out.append((a, n, kind, file)) if n > 0 else None

    # pictures of the objects (docs/level.md): in files of 64 numbers
    for n, (a, head, tiles) in pictures().items():
        name = "sprites/pictures_%04d-%04d" % (n // 64 * 64, n // 64 * 64 + 63)
        add(a, head, "picture head", name + ".json"); add(a + head, 32 * tiles, "picture", name + ".png")
    add(0xBC8000, 3456 * 4, "table", "sprites/picture_list.txt")
    add(0xBCB600, 3456 * 2, "table", "sprites/box_list.txt"); add(0xBCD100, 616 * 12, "table", "sprites/boxes.txt"); add(0xBCFA00, 15 * 8, "table", "sprites/boxes_by_number.txt")

    add(0xF90000, animation_scripts()[0], "animations", "objects/animations.txt")           # docs/anim.md: the list and the scripts, as text (pc/src/assets_scripts.c)

    # the things of the stages (docs/loader.md, docs/objects.md): 196 words, then the lists, one behind the other; each ends with a word whose kind is 0
    lists = sorted({w(0xFE0000 + 2 * i) for i in range(196)})
    end = lists[-1]
    while w(0xFE0000 + end) & 15: end += 8
    for first, following in zip(lists, lists[1:] + [end + 2]):               # they leave no room between them, or the file's places would be wrong
        at = first
        while w(0xFE0000 + at) & 15: at += 8
        if at + 2 != following: sys.exit("$FE%04X: the list of things does not end where the next begins" % first)
    add(0xFE0000, 2 * 196, "table", "levels/things.txt"); add(0xFE0000 + lists[0], end + 2 - lists[0], "things", "levels/things.txt")
    # the kinds of things: a word for each, the address of its spawn script in bank FF; up to the last that is not 0
    kinds = 2 + max(w(0xFE0000 + at + 6) for first, following in zip(lists, lists[1:] + [end + 2]) for at in range(first, following - 2, 8))      # the largest that a list names
    while w(0xFBE800 + kinds): kinds += 2                    # and those that only the game's code names: up to the first 0
    add(0xFBE800, kinds, "table", "objects/script_numbers.txt")
    # the demonstrations (docs/kernel.md): 4 words at $FE958E, the recordings behind them one after the other; the last one's end: the word in front of it says after how many bytes it is over,
    # and the entry behind that one is still read
    turns = [w(0xFE958E + 2 * i) for i in range(4)]
    last = max(turns)
    over = w(0xFE0000 + last)
    add(0xFE958E, last + 6 + 4 * ((over - 6 + 3) // 4) + 4 - 0x958E, "demonstrations", "levels/demonstrations.txt")

    # the stages (docs/loader.md): 206 words, and from the camera's sets ($FD470E, docs/map.md) over the looks to the end of the last description
    end = 0
    for n in range(206):
        at = 0xFD0000 + w(0xFD0000 + 2 * n)
        kind = w(at); at += 2
        if kind not in (4, 5):
            at += 4 if kind == 1 else 3
            while w(at): at += 3
            at += 6
            while b(at) != 0xFF: at += 5
            at += 1
            while not w(at) & 0x8000: at += 2
            at += 4
            while w(at) != 0xFFFF: at += 4
            at += 2
        end = max(end, at)
    add(0xFD0000, 2 * 206, "table", "levels/stages.txt"); add(0xFD470E, end - 0xFD470E, "stages", "levels/stages.txt")

    add(0xFF047E, spawn_scripts()[0] - 0x047E, "spawn scripts", "objects/spawn_scripts.txt")     # docs/loader.md: the list of 274 and the scripts up to the end of the last one, as text

    # tile sets (docs/loader.md)
    sets, end, there, known = 0xFD819A, 0, set(), tile_blocks()
    for s in range(62):
        for a, _, size, packed in unpack.tile_set(rom, s):
            if a not in there: add(a, unpack.unpack(rom, a)[1] if packed else size, "packed tiles" if packed else "tiles", known[a][0] if a in known else "tiles/set_%02d" % s)
            there.add(a)
        r = sets + w(sets + 2 * s)
        while b(r): r += 7
        end = max(end, r + 1)
    add(sets, end - sets, "table", "tiles/set_list.txt")
    for a, used in screen_blocks():                          # the screens' own packed blocks: tiles as PNG if a play showed them, else the unpacked words as text
        if a in known: add(a, used, "packed tiles", known[a][0])
        else: add(a, used, "packed words", "screens/words_%06X.txt" % a)

    # colours (docs/loader.md): those of the layers, 128 at a time, from where a layout or a stage's look says or a DMA began; those of the objects, 15 at a time
    for a, n in layer_colours(): add(a, n, "colours", "palettes/layers_%06X.png" % a)
    for a, n in object_colours(): add(a, n, "colours", "palettes/objects_%06X.png" % a)

    # register sets
    regs, end = 0xFD79E2, 0
    for s in range(58):
        r = regs + w(regs + 2 * s)
        while w(r): r += 4 if w(r) & 0x8000 else 3
        end = max(end, r + 2)
    add(regs, end - regs, "table", "tables/registers.txt")

    # the maps of the 21 layouts: map and blocks packed, the terrain of the blocks (docs/level.md)
    there = set()
    for y in range(21):
        for kind, a in (("packed map", l(0xB5BAEF + 3 * y)), ("packed blocks", l(0xB5BB2E + 3 * y)), ("terrain", l(0xB5BB97 + 3 * y))):
            if a in there or a < 0xC00000: continue
            there.add(a)
            add(a, 4 * w(0xB5BBD6 + 2 * y) if kind == "terrain" else unpack.unpack(rom, a)[1], kind, "levels/layout_%02d_%s.txt" % (y, kind.split()[-1]))

    # texts: bank $F7 is one after the other (docs/shop.md), up to its last byte that is not 0
    add(0xF70000, len(rom[0x370000:0x380000].rstrip(b"\0")) + 1, "text", "texts/talk.txt")
    add(0xB4D0B3, 0xB4E6D8 - 0xB4D0B3, "text", "texts/places.txt")           # the 120 places of the maps, with their names
    add(0xBAB3FE, 0xBAB48B - 0xBAB3FE, "text", "texts/bonus_rooms.txt")      # docs/anim.md, as the next
    add(0xBAB90B, 0xBAC0D2 - 0xBAB90B, "text", "texts/staff_roll.txt")
    add(0xBAD000, 0xBAEF87 - 0xBAD000, "text", "texts/menus.txt")

    # sound (docs/sound.md)
    block = lambda a: 4 + 2 * w(a + 2)
    def numbers_until_end(a):
        n = 0
        while w(a + n) != 0xFFFF: n += 2
        return n + 2
    add(0xEE0000, 0x88, "sound program", "sound/program"); add(0xEE0088, 0x67F * 2, "sound program", "sound/program")
    add(0xEE0D86, 219 * 3, "table", "sound/sample_list.txt"); add(0xEE1086, 40 * 6, "table", "sound/song_list.txt"); add(0xEE117B, 40 * 3, "table", "sound/song_effects.txt")
    add(0xEE11F9, numbers_until_end(0xEE11F9), "table", "sound/common_samples.txt")
    add(0xF2E730, block(0xF2E730), "effects", "sound/effects_F2E730.txt")
    there = set()
    for s in range(40):                                      # songs and effects as text: pc/src/assets_scripts.c
        for a, kind, file in ((l(0xEE1086 + 6 * s), "song", "sound/song_%02d.txt" % s), (l(0xEE1089 + 6 * s), "table", "sound/song_samples.txt"), (l(0xEE117B + 3 * s), "effects", "sound/effects_%06X.txt" % l(0xEE117B + 3 * s))):
            if a not in there: add(a, numbers_until_end(a) if kind == "table" else block(a), kind, file)
            there.add(a)
    for s in range(219):
        a = l(0xEE0D86 + 3 * s)
        if a not in there: add(a, 4 + w(a + 2), "sample", "sound/sample_%03d.wav" % s)
        there.add(a)
    return out


# ---- the program's own code -------------------------------------------------------------------------------------------------

# the start code, whole: the copy protections add it up or look at single instructions of it ($B5ED70, $B3C2F0, $B3DF66, $B6819C, $BBBA2E)
START_CODE = (0x8083F7, 0x8085E1)


def program_code():
    """-> by ROM offset: 0 no code, 1 an instruction that was seen running, 2 one that the disassembler only concluded; and what else reads code"""
    dis = json.load(open(os.path.join(game.ROOT, "build/disasm.json")))
    code = np.zeros(SIZE, np.uint8)
    for at, size, _, _, concluded in dis["insns"]: code[at:at + size] = 2 if concluded else 1
    # instructions never seen running that name an address in code which was: nobody could see them read
    readers = {"lda", "ldx", "ldy", "cmp", "cpx", "cpy", "adc", "sbc", "and", "ora", "eor", "bit"}
    named = []
    for at, size, _, _, concluded in dis["insns"]:
        name, mode = OPS[rom[at]]
        if not concluded or name not in readers: continue
        v = int.from_bytes(rom[at + 1:at + size], "little")
        if mode in ("abs", "absx", "absy") and v >= 0x8000: v |= cpu_addr(at) & 0xFF0000
        elif mode not in ("long", "longx"): continue
        off = rom_off(v)
        if off is not None and code[off] == 1: named.append((cpu_addr(at), v, 2 if mode in ("abs", "long") else 32))
    return code, named


# ---- the catalogue ----------------------------------------------------------------------------------------------------------

NAMED = [   # where the documents say what a stretch is, although its parts are not followed one by one. Only names: what was read decides the kind
    (0xED0000, 0xEDFFFF, "screens/pictures"), (0xF70000, 0xF7FFFF, "texts/talk"), (0xF90000, 0xF9CFFF, "objects/animations"), (0xFBE800, 0xFBFFFF, "objects/script_numbers"),
    (0xFD0000, 0xFD5FED, "levels/stages"), (0xFD5FEE, 0xFD79E1, "palettes/palettes"), (0xFE0000, 0xFE934F, "levels/things"), (0xFE9350, 0xFEB7FF, "levels/demonstrations"),
    (0xFF0000, 0xFFFFFF, "objects/scripts")]
HOLE = 16               # unread bytes between read ones that are still counted to the table around them
BLANK = 64              # zeros in a row that nobody was seen to read: not kept


def stretches(mask):
    e = np.flatnonzero(np.diff(np.concatenate(([0], mask.astype(np.int8), [0]))))
    return list(zip(e[::2].tolist(), e[1::2].tolist()))


def catalogue(a):
    who, reader, runs = load_watch()
    cdl = np.fromfile(os.path.join(game.DIR, game.CDL), np.uint8)
    read = (who & (DMA | CPU | C)) > 0
    code, named = program_code()
    NOTHING = -1
    kinds, files, owner = [], [], np.full(SIZE, NOTHING, np.int32)
    entries = []                                             # (offset, bytes, kind, file, remark)

    def take(at, n, kind, file, remark=""):
        """what is not taken yet of these bytes"""
        for x, y in stretches(owner[at:at + n] == NOTHING):
            owner[at + x:at + y] = len(entries)
            entries.append((at + x, y - x, kind, file, remark))

    lo, hi = (rom_off(x) for x in START_CODE)
    take(lo, hi - lo, "code as data", "program/start_code", "added up and looked at by the copy protections")
    for at, n, kind, file in known_formats():
        at &= 0x3FFFFF
        if (code[at:at + n] == 1).any(): sys.exit("%06X, %s, %s: runs into code" % (at, kind, file))
        take(at, n, kind, file)
    for x, y in stretches(read & (code == 1)): take(x, y - x, "code as data", "program/read_as_data", "read at $%06X" % reader[x])
    for pc, v, n in named:
        at = rom_off(v)
        for x, y in stretches(code[at:at + n] == 1): take(at + x, y - x, "code as data", "program/read_as_data", "$%06X would read it; never seen running" % pc)
    for at in range(0x398000, 0x39FFFB):                     # lda #routine, sta $3E,x
        if rom[at] == 0xA9 and rom[at + 3:at + 5] == b"\x95\x3E" and code[at]: take(at, 5, "code as data", "program/read_as_data", "is_animation_routine in c/objects.c looks for these")
    # code that the disassembler does not know and that the interpreter ran in a play; a hole of a few bytes in it is a branch not taken
    ran = (who & CODE > 0) & (code != 1)
    for x, y in stretches(ran):
        z = y + int(np.argmax(ran[y:y + HOLE])) if ran[y:y + HOLE].any() and not (code[y:y + HOLE] == 1).any() else y
        take(x, max(y, z) - x, "code not translated", "program/not_translated", "ran in the interpreter")
    for x, y in stretches((code == 2) & ~read): take(x, y - x, "code not seen", "program/not_seen_running")
    # Code that was seen running. The program has it as C and does not run these bytes, but the game reads its own code as data wherever an index goes past the end of a
    # table that code follows (the boxes at $BCFA00 beyond the 15th, $B3D221), and no play can show all such places: 229 tables have code within reach of their index
    # (build/scratch/as3/build/reach.py). So all of it is kept, and what the program makes of the files is the ROM, byte for byte.
    for x, y in stretches((code == 1) & (owner == NOTHING)): take(x, y - x, "code", "program/seen_running")

    # what plays read, with small holes; a hole never goes over code or anything known
    free = owner == NOTHING
    seen = (read | (cdl & 2 > 0)) & free
    joined = seen.copy()
    s = stretches(seen)
    for (_, x), (y, _) in zip(s, s[1:]):
        if y - x <= HOLE and free[x:y].all(): joined[x:y] = True

    def file_of(at, other):
        cpu = 0xC00000 | at
        for x, y, f in NAMED:
            if x <= cpu <= y: return f if other == "tables" else "unexplored/" + f.replace("/", "_")
        return "%s/bank_%02X" % (other, cpu_addr(at) >> 16)
    banks = lambda x, y: [(max(x, k << 16), min(y, k + 1 << 16)) for k in range(x >> 16, (y - 1 >> 16) + 1)]
    cuts = sorted({v & 0x3FFFFF for x, y, _ in NAMED for v in (x, y + 1)})
    for x, y in stretches(joined):
        for x, y in banks(x, y):
            for p, q in zip([x] + [c for c in cuts if x < c < y], [c for c in cuts if x < c < y] + [y]):
                unread = int((~seen[p:q]).sum())
                take(p, q - p, "sent by DMA" if (who[p:q] & (DMA | CPU | C) == DMA).all() else "read", file_of(p, "tables"), "%d of it not seen" % unread if unread else "")
    for x, y in stretches((ROM == 0) & (owner == NOTHING)):
        if y - x >= BLANK: take(x, y - x, "blank", "unexplored/empty")    # kept, too: then no read can ever fall beside the files
    for x, y in stretches(owner == NOTHING):
        for x, y in banks(x, y):
            for p, q in zip([x] + [c for c in cuts if x < c < y], [c for c in cuts if x < c < y] + [y]): take(p, q - p, "unexplored", file_of(p, "unexplored"))
    if (owner == NOTHING).any(): sys.exit("bytes without an entry")
    entries.sort()
    write_catalogue(entries, runs)
    write_table(entries)
    write_colour_table()
    total = {}
    for _, n, kind, file, _ in entries: total[kind] = total.get(kind, 0) + n
    kept = sum(total.values())
    print("%d entries in %d files, %d bytes of %d; of them %d bytes of code that was seen running, %d of zeros that nobody read" %
          (len(entries), len({e[3] for e in entries}), kept, SIZE, total.get("code", 0), total.get("blank", 0)))
    never = (owner >= 0) & ~read & ~(cdl & 2 > 0) & (code == 0) & (ROM != 0)
    print("data (no code, not 0) that no watched play read: %d bytes, all in files" % int(never.sum()))
    for k, n in sorted(total.items(), key=lambda t: -t[1]): print("  %-15s %8d  %5.2f %%" % (k, n, 100.0 * n / SIZE))


def write_catalogue(entries, runs):
    with open(os.path.join(game.ROOT, "cfg/assets.txt"), "w") as f:
        f.write("# What the program needs of the ROM besides its translated code. Written by tools/find_assets.py: addresses, sizes and names, no contents.\n"
                "# CPU address, bytes (decimal), kind, file in assets/ ; remark. The kinds: docs/assets.md. Reads were noted in %d plays.\n\n" % len(runs))
        lines = []
        for at, n, kind, file, remark in entries:            # neighbours of one kind and file share a line
            if lines and lines[-1][0] + lines[-1][1] == at and lines[-1][2:4] == [kind, file] and lines[-1][5] == remark: lines[-1][1] += n; lines[-1][4] += 1
            else: lines.append([at, n, kind, file, 1, remark])
        for at, n, kind, file, pieces, remark in lines:
            remark = ", ".join(([ "%d pieces" % pieces] if pieces > 1 else []) + ([remark] if remark else []))
            f.write("%06X %7d  %-14s  %s%s\n" % (cpu_addr(at), n, kind.replace(" ", "_"), file, " ; " + remark if remark else ""))


def write_table(entries):
    files = {}
    for at, n, kind, file, _ in entries:
        if "." in file: continue                             # below
        file += ".bin"
        pieces = files.setdefault(file, [])
        if pieces and pieces[-1][0] + pieces[-1][1] == at: pieces[-1][1] += n
        else: pieces.append([at, n])
    files.update(own_forms())                                # each holds its things whole, also a byte that it shares with a neighbour
    covered = np.zeros(SIZE, bool)
    for pieces in files.values():
        for at, n in pieces: covered[at:at + n] = True
    lost = [cpu_addr(at) for at, n, kind, _, _ in entries if not covered[at:at + n].all()]
    if not covered.all(): sys.exit("%d bytes of the ROM are in no file" % int((~covered).sum()))
    if lost: sys.exit("in no file: " + " ".join("%06X" % x for x in lost[:20]))
    out = ["/* Written by tools/find_assets.py: do not edit. The files of assets/, the places in the ROM that each is made of (offset, bytes), and a checksum of its contents:",
           " * the first 8 bytes of their SHA-1. No contents. What they are: cfg/assets.txt, docs/assets.md */", "static const AssetPiece asset_pieces[] = {"]
    line, n, rows = "   ", 0, []
    for name in sorted(files):
        body = b"".join(rom[at:at + size] for at, size in files[name])
        rows.append('    { "%s", %d, %d, %d, 0x%sull },' % (name, n, len(files[name]), len(body), hashlib.sha1(body).hexdigest()[:16]))
        n += len(files[name])
        for at, size in files[name]:
            item = " {0x%X,%d}," % (at, size)
            if len(line) + len(item) > 170: out.append(line); line = "   "
            line += item
    out += [line, "};", "static const AssetFile asset_files[] = {"] + rows + ["};", ""]
    with open(os.path.join(game.ROOT, "pc/src/assets_table.h"), "w") as f: f.write("\n".join(out))


def write_colour_table():
    """for the PNG files; the game itself never looks here"""
    shown = Shown()
    table = picture_colours(shown, True)
    blocks = sorted(tile_blocks().values())
    out = ["/* Written by tools/find_assets.py: do not edit. Which colours the pictures of the objects have, for the PNG files (docs/assets.md): address in bank $FD, 0 = not known.",
           " * The game does not need this. */", "static const unsigned short picture_colours[3456] = {"]
    for i in range(0, 3456, 24): out.append("    " + " ".join("0x%04X," % x if x else "0," for x in table[i:i + 24]))
    out += ["};", "/* tiles/: bits per dot, packed in the ROM or not, and the tiles in runs of the same colours (part: which 4 of the 16, for tiles of 2 bits) */",
            "typedef struct { unsigned short colours, count; unsigned char part; } TileRun;", "typedef struct { const char *name; unsigned char bits, packed; int first, runs; } TileSheet;",
            "static const TileRun tile_runs[] = {"]
    line = "   "
    for _, _, _, _, runs in blocks:
        for c, part, n in runs:
            line += " {0x%X,%d,%d}," % (c, n, part)
            if len(line) > 150: out.append(line); line = "   "
    out += [line, "};", "static const TileSheet tile_sheets[] = {"]
    first = 0
    for name, _, packed, bits, runs in blocks:
        out.append('    { "%s", %d, %d, %d, %d },' % (name, bits, packed, first, len(runs)))
        first += len(runs)
    with open(os.path.join(game.ROOT, "pc/src/assets_colours.h"), "w") as f: f.write("\n".join(out + ["};", ""]))
    sizes = [len(unpack.unpack(rom, a)[0]) if b[2] else b[1] for a, b in tile_blocks().items()]
    print("tiles: %d blocks of the sets, %d bytes unpacked, in %d runs of colours; %d tiles of them in grey" % (len(blocks), sum(sizes), first, sum(n for b in blocks for c, _, n in b[4] if not c)))
    there = {n: t for n, (_, _, t) in pictures().items() if t}
    print("colours: %d of %d pictures with tiles have colours" % (sum(1 for n in there if table[n]), len(there)))


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("what", nargs="?", default="catalogue", choices=["watch", "colours", "catalogue"])
    ap.add_argument("--exe", default=os.path.join(game.ROOT, "build/watch/dkc2_headless")); ap.add_argument("--levels", default="all"); ap.add_argument("--seeds", default="1")
    ap.add_argument("--replays", default="all"); ap.add_argument("--native", action="store_true"); ap.add_argument("--frames", type=int, default=4000)
    ap.add_argument("--jobs", type=int, default=3); ap.add_argument("--fresh", action="store_true")
    ap.add_argument("--tours", default="", help="watch: camera tours of the wide view instead of plays, with so many pixels more on each side: 71 or 43,71")
    a = ap.parse_args()
    {"watch": watch, "colours": colours, "catalogue": catalogue}[a.what](a)


if __name__ == "__main__":
    main()
