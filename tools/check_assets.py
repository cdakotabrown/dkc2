#!/usr/bin/env python3
"""Tests of the asset files (docs/assets.md). After umihara-kawase/tools/check_assets.py (same author).

  tools/check_assets.py plays [--levels all] [--seeds 1] [--replays all] [--native] [--part i/n]
        each play twice: from the ROM by the usual program, and from the asset files by the one that stops at the first read of ROM outside them
        (PC_DEFS=-DPC_ROMWATCH, ROMWATCH_HELD). Everything the program prints must be equal: the memory after each logic frame, and pictures (--shots).
  tools/check_assets.py catalogue     cfg/assets.txt, assets_table.h and the files made from them: each byte of the ROM accounted for once, no large piece of the ROM in one
                                      file, no code seen running in any file but those that say so; the share of each kind
  tools/check_assets.py player        the window program: first start, second start without the ROM, damaged, missing, swapped files, no room, the folder of older versions

Nothing opens a window. Exit status 1 if anything fails."""
import argparse, glob, hashlib, io, json, os, re, shutil, subprocess, struct, sys, tempfile, time, wave, zlib
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import find_assets, game
from find_assets import plays, play

ROOT, ROM = game.ROOT, os.path.join(game.DIR, game.ROM)
SIZE = 0x400000


class Failed(Exception): pass


def need(condition, text):
    if not condition: raise Failed(text)


def data(path): return open(path, "rb").read() if os.path.exists(path) else None


# ---- plays --------------------------------------------------------------------------------------------------------------------

def run_play(exe, job, rom, env, shots):
    with tempfile.TemporaryDirectory(dir=os.path.join(ROOT, "build"), prefix="shots") as d:
        if shots: env = dict(env, SHOT_DIR=d, SHOT_EVERY=str(shots))
        p = play(exe, job, rom, env)
        pictures = {f: zlib.crc32(data(os.path.join(d, f))) for f in sorted(os.listdir(d))}
    return p, pictures


def check_plays(a):
    folder = os.path.join(a.out, "assets")
    os.makedirs(a.out, exist_ok=True)
    p = subprocess.run([a.strict, "--import", ROM, folder], capture_output=True, text=True)
    need(p.returncode == 0, "the import failed: " + p.stderr)
    jobs = plays(a.levels, a.seeds, a.replays, a.native, a.frames)
    if a.part:
        i, n = (int(x) for x in a.part.split("/"))
        jobs = jobs[i - 1::n]
    whole = {} if a.native else {"HASH_EVERY": "1"}          # all memory after each logic frame; a replay does it by itself

    left_out = []

    def one(job):
        more = whole if not job[3] else {}
        try:
            real, pictures = run_play(a.exe, job, ROM, more, a.shots)
            mine, pictures2 = run_play(a.strict, job, folder, dict(more, ROMWATCH_HELD=ROM), a.shots)
        except subprocess.TimeoutExpired: return job[0], "time limit", 0, 0
        zeros = [int(l.split()[1]) for l in mine.stderr.splitlines() if l.startswith("ZEROS ")]     # reads of zeros that are not in the files: the same 0
        mine.stderr = "".join(l for l in mine.stderr.splitlines(True) if not l.startswith("ZEROS "))
        if zeros: left_out.append(job[0]); print("  %s: read %d times a zero that is not in the files (a stretch of zeros left out on purpose: the ROM has 0 there, and so has the program)" % (job[0], zeros[0]), flush=True)
        out = [l for l in mine.stdout.splitlines() if l.startswith("OUTSIDE")]
        if out: return job[0], out[0], 0, 0
        prints = [l for l in real.stdout.splitlines() if l.startswith("LS ")]           # "LS <logic frame> ...": with --native only every 10th frame has a line (HASH_EVERY=10, find_assets.py)
        frames = int(prints[-1].split()[1]) if prints else 0
        if (real.returncode, real.stderr) != (mine.returncode, mine.stderr): return job[0], "ends differently: %d %s | %d %s" % (real.returncode, real.stderr[-200:], mine.returncode, mine.stderr[-200:]), 0, 0
        for x, y in zip(real.stdout.splitlines(), mine.stdout.splitlines()):
            if x != y: return job[0], "differs: %s | %s" % (x[:120], y[:120]), 0, 0
        if real.stdout != mine.stdout: return job[0], "one of them printed more", 0, 0
        if pictures != pictures2: return job[0], "pictures differ: " + " ".join(f for f in pictures if pictures[f] != pictures2.get(f)), 0, 0
        if not frames or (a.shots and not pictures): return job[0], "nothing was compared", 0, 0
        return job[0], "stopped in both: " + real.stderr.strip()[:100] if real.returncode else "", frames, len(pictures)
    bad = frames = pictures = 0
    with ThreadPoolExecutor(a.jobs) as ex:
        for name, err, f, s in ex.map(one, jobs):
            frames += f; pictures += s
            if err.startswith("stopped in both"): print("  %s: %s" % (name, err))
            elif err: bad += 1; print("FAIL %s: %s" % (name, err), flush=True)
    if left_out: print("%d plays read zeros that the files leave out, and got the same 0: %s" % (len(left_out), ", ".join(left_out)))
    # the wording of the next line is read by tools/check_all.py
    print("%d of %d plays identical from the ROM and from the files, no read outside them; %d logic frames, %d pictures%s" % (len(jobs) - bad, len(jobs), frames, pictures,
          " (all memory compared at every 10th logic frame, as tools/playcheck.py does)" if a.native else ""))
    return bad == 0 and frames > 0


# ---- the forms ------------------------------------------------------------------------------------------------------------------

def check_image(a, folder, rom):
    """what the program makes of the files is the ROM at all the places that they have, and 0 everywhere else"""
    out = os.path.join(a.out, "image")
    p = subprocess.run([a.strict, "--image", folder, out], capture_output=True, text=True)
    need(p.returncode == 0, "the files cannot be read: " + p.stderr)
    image, there = data(out), bytearray(SIZE)
    os.unlink(out)
    for pieces in read_contents(folder).values():
        for x, n in pieces: there[x:x + n] = b"\1" * n
    bad = [i for i in range(SIZE) if image[i] != (rom[i] if there[i] else 0)]
    need(not bad, "%d bytes are not the ROM's, the first at %06X" % (len(bad), bad[0] if bad else 0))
    # nothing may be left out: the game reads its own code as data where an index runs past a table, so a byte that no file has is a fault waiting for the play that reads it
    holes = [i for i in range(SIZE) if not there[i]]
    need(not holes, "%d bytes of the ROM are in no file, %d of them not 0; the first at %06X" % (len(holes), sum(rom[i] != 0 for i in holes), holes[0] if holes else 0))
    need(image == rom, "what the program makes of the files is not the ROM")
    print("the files give %d bytes back: the ROM, byte for byte; none is in no file" % sum(there))
    return image


def form_bin(body, raw, name):
    need(body == raw, name + " is not what its list says")
    return 0


def form_wav(body, raw, name):
    """the sound, worked out here once more from the ROM by docs/sound.md, is the one that Python's wave module finds in the file"""
    w = wave.open(io.BytesIO(body))
    need((w.getnchannels(), w.getsampwidth(), w.getframerate()) == (1, 2, 32000), name + ": the kind of WAV")
    old = older = 0
    out, at = [], 4
    clip16 = lambda v: max(-32768, min(32767, v))
    while at + 9 <= len(raw):
        head = raw[at]; at += 9
        for i in range(16):
            v = raw[at - 8 + i // 2] >> (0 if i & 1 else 4) & 15
            v = (v ^ 8) - 8
            v = (v << (head >> 4)) >> 1 if head >> 4 <= 12 else -2048 if v < 0 else 0
            f = head >> 2 & 3
            v += [0, old + (-old >> 4), 2 * old + (-3 * old >> 5) - older + (older >> 4), 2 * old + (-13 * old >> 6) - older + (3 * older >> 4)][f]
            v = (clip16(v) * 2 + 32768 & 0xFFFF) - 32768                         # 15 bits, and the rest is lost
            old, older = v >> 1, old
            out.append(v)
        if head & 1: break
    need(w.readframes(1 << 24) == struct.pack("<%dh" % len(out), *out), name + ": the sound is not the ROM's")
    need(body[-len(raw) - (len(raw) & 1) - 8:].startswith(b"brr "), name + ": no chunk at the end")
    return len(raw)


def png(body, name):
    """-> (width, height, dots, colours, own chunk), read with Python's zlib: so other programs can read them, too"""
    need(body[:8] == b"\x89PNG\r\n\x1a\n", name + " is no PNG")
    at, c = 8, {}
    while at < len(body):
        n, tag = struct.unpack(">I4s", body[at:at + 8])
        need(zlib.crc32(body[at + 4:at + 8 + n]) == struct.unpack(">I", body[at + 8 + n:at + 12 + n])[0], name + ": the checksum of " + repr(tag))
        c[tag] = body[at + 8:at + 8 + n]; at += 12 + n
    width, height, depth, kind, _, _, lace = struct.unpack(">IIBBBBB", c[b"IHDR"])
    rows = zlib.decompress(c[b"IDAT"])
    need((depth, kind, lace) == (8, 3, 0) and len(rows) == (width + 1) * height and not any(rows[::width + 1]) and list(c)[-1] == b"IEND", name + ": the kind of PNG")
    dots = np.frombuffer(rows, np.uint8).reshape(height, width + 1)[:, 1:]
    need(dots.max() < len(c[b"PLTE"]) // 3, name + ": a dot without a colour")
    return width, height, dots, np.frombuffer(c[b"PLTE"], np.uint8).reshape(-1, 3), c.get(b"snES", b"")


def tiles_of(data, bits):
    """-> array [tile, row, column] of the dots"""
    b8 = np.unpackbits(np.frombuffer(data, np.uint8).reshape(-1, 8 * bits)[:, :, None], axis=2)
    return sum(b8[:, p // 2 * 16 + p % 2:p // 2 * 16 + 16:2] << p for p in range(bits))


def rom_colours(at, count):
    """-> the colours at that place in bank $FD as a PNG has them"""
    v = np.frombuffer(find_assets.rom[0x3D0000 + at:0x3D0000 + at + 2 * count], "<u2").astype(np.uint32)
    five = np.stack([v >> 5 * k & 31 for k in range(3)], 1)
    return (five << 3 | five >> 2).astype(np.uint8)


def form_png(body, raw, name):
    """drawn here once more from the ROM by the documents and by the tables of the tool, not by those of the program"""
    width, height, dots, colours, own = png(body, name)
    if name.startswith("palettes/"):
        n = len(raw) // 2
        across = 15 if "objects" in name else 16
        want = np.array([[min(y // 8 * across + x // 8, n) for x in range(width)] for y in range(height)])
        need(len(colours) == n and (colours == rom_colours(int(name[-8:-4], 16), n)).all() and (np.where(want < n, dots, 0) == np.where(want < n, want, 0)).all(), name + ": the colours")
        return 0
    if name.startswith("tiles/") or name.startswith("screens/tiles_"):
        file, size, packed, bits, runs = blocks_by_file()[name]
        block = find_assets.unpack.unpack(raw, 0)[0] if packed else raw
        whole = block + bytes(-len(block) % (8 * bits))
        t = tiles_of(whole, bits)
        t = np.concatenate([t, np.zeros((-len(t) % 16, 8, 8), t.dtype)])
        mask = 3 if bits == 2 else 15
        need(width == 128 and (dots & mask == t.reshape(-1, 16, 8, 8).swapaxes(1, 2).reshape(-1, 128)).all(), name + ": the tiles")
        i = 0
        for c, part, n in runs:                              # and each in the colours it was seen with
            for k in range(i, i + n):
                line = int(dots[k // 16 * 8, k % 16 * 8]) >> 4
                if c: need((colours[16 * line + 1:16 * line + 16] == rom_colours(c, 15)).all(), name + ": the colours of tile %d" % k)
                if bits == 2: need(int(dots[k // 16 * 8, k % 16 * 8]) >> 2 & 3 == part, name + ": the part of the colours of tile %d" % k)
            i += n
        return len(own)
    lines = json.loads(data(os.path.join(FOLDER[0], name[:-4] + ".json")))["pictures"]
    drawn = np.zeros_like(dots)
    table = picture_table()
    for p in lines:
        n = p["number"]
        a, head, count = find_assets.pictures()[n] if n not in PICTURES else PICTURES[n]
        PICTURES[n] = (a, head, count)
        if not count: continue
        x0, y0, w, h = p["sheet"]
        t = tiles_of(find_assets.rom[(a & 0x3FFFFF) + head:(a & 0x3FFFFF) + head + 32 * count], 4)
        first, at, more = p["tiles"]
        where = {i: i for i in range(first)}; where.update({at + i: first + i for i in range(more & 15)})
        cells, k = [], 0
        for x, y in p["large"]:
            cells += [(x, y, k), (x + 8, y, k + 1), (x, y + 8, k + 16), (x + 8, y + 8, k + 17)]
            k += 2 + (16 if k & 15 == 14 else 0)
        for key in ("small", "small2"): cells += [(x, y, p[key + "_tile"] + i) for i, (x, y) in enumerate(p[key])]
        cells = [(x, y, where[k]) for x, y, k in cells if k in where]
        left, top = min(x for x, _, _ in cells), min(y for _, y, _ in cells)
        need((w, h) == (max(x for x, _, _ in cells) + 8 - left, max(y for _, y, _ in cells) + 8 - top), "%s: the size of picture %d" % (name, n))
        for x, y, k in reversed(cells):
            c = drawn[y0 + y - top:y0 + y - top + 8, x0 + x - left:x0 + x - left + 8]
            c[t[k] > 0] = t[k][t[k] > 0]
        here = dots[y0:y0 + h, x0:x0 + w]
        c = table[n]
        need(("colours" in p) == (c > 0), "%s: picture %d says something else about its colours" % (name, n))
        if here.any() and c: need((colours[int(here[here > 0][0]) & 0xF0 | 1:][:15] == rom_colours(c, 15)).all(), "%s: the colours of picture %d" % (name, n))
    need((dots & 15 == drawn).all(), name + ": the drawings")
    return 0


FOLDER, PICTURES, TABLES = [None], {}, {}


def blocks_by_file():
    if "blocks" not in TABLES: TABLES["blocks"] = {b[0]: b for b in find_assets.tile_blocks().values()}
    return TABLES["blocks"]


def picture_table():
    if "pictures" not in TABLES: TABLES["pictures"] = find_assets.picture_colours(find_assets.Shown())
    return TABLES["pictures"]


def form_json(body, raw, name):
    """the heads of the pictures, put together from what Python's json module finds"""
    out = b""
    for p in json.loads(body)["pictures"]:
        out += bytes([len(p["large"]), len(p["small"]), p["small_tile"], len(p["small2"]), p["small2_tile"]] + p.get("tiles", []))
        out += b"".join(bytes([x + 128, y + 128]) for x, y in p["large"] + p["small"] + p["small2"])
    need(out == raw, name + ": the heads")
    return 0


def form_txt(body, raw, name):
    text, own = body.decode("ascii"), 0
    if "\npacked:" in text:
        text, how = text.split("\npacked:")
        own, raw = len(how), find_assets.unpack.unpack(raw, 0)[0]
    out = b""
    for line in text.splitlines():
        if line.startswith("#"): continue
        for letters, remark, label, number in re.findall(r'"([^"]*)"|(#.*)|(\w+):|([0-9A-F]+)', line):      # a remark may follow the numbers of a line
            if number: out += bytes.fromhex(number)[::-1]
            elif not label and not remark: out += letters.encode("ascii")
    need(out == raw, name + ": the numbers or letters")
    if name in ("levels/things.txt", "levels/stages.txt", "levels/demonstrations.txt") or name.startswith("screens/words_"): lines_as_the_game_reads(text, name)
    return own


def lines_as_the_game_reads(text, name):
    """The bytes are right however the lines are cut. That they are cut where the game's own pointers say (docs/loader.md) is looked at here: each list of things, and each stage's
    description, begins at a line with its place in front, and ends as such a thing ends"""
    lines = [re.sub(r"\s*#.*", "", l) for l in text.splitlines()]
    lines = [l for l in lines if l.strip()]
    words = lambda l: [x for x in l.split() if not x.endswith(":")]
    place = lambda l: int(l.split()[0][:-1], 16) if re.match(r"[0-9A-F]{4}:", l) else None
    if name.startswith("screens/words_"):               # as wide as a map of the picture chip, so that a line of the file is a line of the screen
        rows = [words(l) for l in lines]
        need(all(len(x) == 4 for r in rows for x in r) and all(len(r) == 32 for r in rows[:-1]) and 0 < len(rows[-1]) <= 32, name + ": not 32 words in a line")
        return
    if name == "levels/demonstrations.txt":
        turns = [int(words(l)[0], 16) for l in lines[:4]]
        need([place(l) for l in lines[4:] if place(l) is not None] == sorted(set(turns)), name + ": the recordings do not begin where the list says")
        at = 0x958E + 8
        for l in lines[4:]:
            need(place(l) in (None, at) and (len(words(l)) == 3 if place(l) else len(words(l)) in (1, 2, 3)), "%s: %04X: not a line of a recording: %s" % (name, at, l))
            at += sum(len(x) // 2 for x in words(l))
        return
    if name == "levels/things.txt":
        table = [int(words(l)[0], 16) for l in lines[:196]]
        need([l.split()[0] for l in lines[:196]] == ["%d:" % i for i in range(196)], name + ": the first 196 lines are not the list of the stages")
        begins, things, i = set(), 0, 196
        while i < len(lines):
            need(place(lines[i]) is not None, "%s: a list begins without its place: %s" % (name, lines[i]))
            begins.add(place(lines[i]))
            while True:
                w = words(lines[i]); i += 1
                need(len(w) in (1, 4) and all(len(x) == 4 for x in w), "%s: not a thing: %s" % (name, lines[i - 1]))
                if len(w) == 1: need(int(w[0], 16) & 15 == 0, "%s: a list ends with %s" % (name, w[0])); break
                need(int(w[0], 16) & 15, "%s: a thing of kind 0 with a place: %s" % (name, lines[i - 1])); things += 1
                need(i < len(lines) and place(lines[i]) is None, "%s: a list without an end before %s" % (name, lines[min(i, len(lines) - 1)]))
        need(begins == set(table), "%s: %d lists begin where no stage says, %d stages have no list" % (name, len(begins - set(table)), len(set(table) - begins)))
        need(things > 4000, name + ": %d things" % things)
        return
    need("numbers:" in lines and "looks:" in lines and "descriptions:" in lines, name + ": not cut into numbers, looks and descriptions (the program wrote it byte by byte: a description did not read as one)")
    at = lines.index("numbers:")
    table = [int(words(l)[0], 16) for l in lines[at + 1:at + 207]]
    looks, described, used, i = set(), set(), set(), lines.index("looks:") + 1
    while lines[i] != "descriptions:":
        need(place(lines[i]) is not None and [len(x) for x in words(lines[i])] == [4] * 6 + [2, 2, 4, 4, 2, 4], "%s: not a look: %s" % (name, lines[i]))
        looks.add(place(lines[i])); i += 1
    i += 1
    while i < len(lines):
        need(place(lines[i]) is not None and not words(lines[i]), "%s: a description begins without its place: %s" % (name, lines[i]))
        described.add(place(lines[i])); i += 1
        kind = int(words(lines[i])[0], 16)
        need(kind <= 6 and len(words(lines[i])) == (2 if kind == 1 else 1), "%s: the kind in %s" % (name, lines[i])); i += 1
        if kind in (4, 5): continue
        used.add(int(words(lines[i])[0], 16)); i += 1
        while i < len(lines) and place(lines[i]) is None: last = words(lines[i]); i += 1
        need(last == ["FFFF"], "%s: a description ends with %s" % (name, last))
    need(described == set(table), "%s: %d descriptions begin where no number says, %d numbers have none" % (name, len(described - set(table)), len(set(table) - described)))
    need(used <= looks and len(looks) >= 51, "%s: %d looks, %d of the stages' are not among them" % (name, len(looks), len(used - looks)))


# the scripts (docs/assets.md, "Scripts"): name -> (the command's byte or None, bytes of the whole command), written here once more from the documents of the areas
SCRIPTS = {"objects/animations.txt": {     # docs/anim.md
    "show": (None, 3), "again": (0x80, 1), "call": (0x81, 3), "go_to": (0x82, 3), "wait_for": (0x83, 3), "each_frame": (0x84, 3), "rider": (0x85, 6), "rider_at": (0x86, 10), "ride_at": (0x87, 8),
    "ride_place": (0x88, 5), "holder": (0x89, 6), "holder_at": (0x8A, 10), "hold_at": (0x8B, 8), "hold_place": (0x8C, 5), "partner": (0x8D, 8), "sound": (0x8E, 3), "if": (0x8F, 5),
    "call_and_start": (0x90, 5), "gosub": (0x91, 4), "return": (0x92, 2), "sound_if_near": (0x93, 3), "again_94": (0x94, 1)}}


# docs/sound.md: the commands of songs and effects; a note ($80 rest, $81-$DF, $E0, $E1) has a length of 0, 1 or 2 bytes behind it (None)
SOUND = {"block": (None, 4), "tune": (None, 18), "tune_at": (None, 2), "effects": (None, 2), "effect_at": (None, 2), "rest": (0x80, None), "kept_1": (0xE0, None), "kept_2": (0xE1, None)}
for code, word, more in ((0, "end", 0), (1, "sample", 1), (2, "volume", 2), (3, "go_to", 2), (4, "call_times", 3), (5, "return", 0), (6, "length_for_all", 1), (7, "length_each", 0), (8, "slide_up", 5),
                         (9, "slide_down", 5), (0xA, "slide_off", 0), (0xB, "tempo", 1), (0xC, "tempo_add", 1), (0xD, "vibrato", 3), (0xE, "vibrato_off", 0), (0xF, "vibrato_later", 4), (0x10, "envelope", 2),
                         (0x12, "fine_tune", 1), (0x13, "transpose", 1), (0x14, "transpose_add", 1), (0x15, "echo", 3), (0x16, "echo_on", 0), (0x17, "echo_off", 0), (0x18, "echo_filter", 8),
                         (0x19, "noise_clock", 1), (0x1A, "noise_on", 0), (0x1B, "noise_off", 0), (0x1C, "keep_1", 1), (0x1D, "keep_2", 1), (0x1E, "volume_pairs", 4), (0x1F, "echo_length", 1),
                         (0x20, "volume_pair_1", 0), (0x21, "call", 2), (0x22, "voice", 7), (0x23, "volume_both", 1), (0x24, "volume_of_tune", 1), (0x26, "bend_up", 4), (0x27, "bend_down", 4),
                         (0x2B, "long_lengths", 0), (0x2C, "short_lengths", 0), (0x30, "echo_off_30", 0), (0x31, "volume_pair_2", 0), (0x32, "echo_off_32", 0)):
    SOUND[word] = (code, 1 + more)
for i in range(0x81, 0xE0): SOUND["c-c#d-d#e-f-f#g-g#a-a#b-"[(i - 0x81) % 12 * 2:][:2] + str((i - 0x81) // 12)] = (i, None)


# docs/loader.md: the spawn scripts. A command is a word; `set` is a field below 80 and its value
SPAWN = {"set": (None, 4), "end": (0x8000, 2), "animation": (0x8100, 4), "include": (0x8300, 4), "colours": (0x8400, 4), "flips": (0x8500, 4), "beside": (0x8600, 6), "set_mirrored": (0x8700, 6),
         "where_touched": (0x8800, 2), "shared_tiles": (0x8900, 10), "fields": (0x8A00, 28), "flips_stage": (0x8B00, 4), "colours_8c": (0x8C00, 4), "colours_number": (0x8D00, 4), "shared_tiles_number": (0x8E00, 10)}
SCRIPTS["objects/spawn_scripts.txt"] = SPAWN


def script_kind(name):
    if name in SCRIPTS: return SCRIPTS[name]
    if re.fullmatch(r"sound/(song_\d\d|effects_[0-9A-F]{6})\.txt", name): return SOUND
    return None


def form_script(body, raw, name):
    """a command in each line: its name gives its byte, the numbers behind it the others, and the line is as long as the command; the place in front is the place"""
    out, commands, scripts, base = b"", script_kind(name), False, 0
    places, targets = {}, []                                 # where a line is and whether it is a command; the places that commands and lists name
    PLACES = {"go_to": [-2], "if": [-2], "gosub": [-2], "call_times": [-2], "tune": range(0, 16, 2), "tune_at": [0], "effect_at": [0], "include": [-2]}
    if commands is SOUND: PLACES["call"] = [-2]
    if commands is SPAWN: base = 0x047E                      # bank FF from there on
    listed = []
    for line in body.decode("ascii").splitlines():
        words = re.split(r"(?:^|\s)#", line)[0].split()
        if not words: continue
        here = b""
        place = int(words[0][:-1], 16) if re.fullmatch("[0-9A-F]+:", words[0]) else None
        words = [x for x in words if not x.endswith(":")]
        if words and words[0] in commands:
            code, length = commands[words[0]]
            here = b"" if code is None else code.to_bytes(2, "little") if code > 0xFF else bytes([code])
            here += b"".join(bytes.fromhex(x)[::-1] for x in words[1:])
            need(len(here) == length if length else 1 <= len(here) <= 3 and all(len(x) == 2 for x in words[1:]), "%s: %s is not as long as that command" % (name, line))
            if words[0] == "show": need(here[0] < 0x80, "%s: %s: a time of 80 or more is a command" % (name, line))
            if words[0] == "set": need(int.from_bytes(here[:2], "little") < 0x80, "%s: %s: no field of an object" % (name, line))
            if words[0] == "block": base, scripts = int(words[1], 16) - 4, True          # the places of a block are those in the sound chip's memory
        else:
            need(all(re.fullmatch("[0-9A-F]+", x) for x in words), "%s: %s: no command of that name" % (name, line))
            here = b"".join(bytes.fromhex(x)[::-1] for x in words)
        if place is not None and scripts: need(place == base + len(out), "%s: %s is at %X" % (name, line, base + len(out)))
        if scripts and here: places[base + len(out)] = bool(words and words[0] in commands)
        elif here and commands is SPAWN: listed.append(int.from_bytes(here[:2], "little"))                         # the list of 274: not every entry is a script
        elif here and commands is not SOUND: targets.append((int.from_bytes(here[:2], "little"), line))           # the list of the animations
        if words and words[0] in commands and words[0] in PLACES and (commands is SOUND or words[0] != "call"):
            for k in PLACES[words[0]]: targets.append((int.from_bytes(here[k:][:2], "little"), line))
        scripts = scripts or line.startswith("scripts:")
        out += here
    need(out == raw, name + ": the commands")
    # The bytes are right however the lines are cut. That they are cut as the game reads them: every place that a list or a command names inside the file is the beginning of a line with a command
    first, end = (base + 4, base + len(out)) if commands is SOUND else (min(places), base + len(out))
    if commands is SPAWN:                                    # the kinds of things name scripts, too: read from their own file
        kinds = data(os.path.join(FOLDER[0], "objects/script_numbers.txt")).decode()
        targets += [(int(x, 16), "objects/script_numbers.txt, " + l) for l in kinds.splitlines() if not l.startswith("#") for x in l.split()[1:2]]
        no_script = [t for t in listed if first <= t < end and not places.get(t)]
        need(len(listed) == 274 and len(no_script) <= 8, "%s: %d entries of the list name a place where no command begins" % (name, len(no_script)))
    inside = [(t, line) for t, line in targets if first <= t < end]
    for t, line in inside: need(places.get(t), "%s: %s names %04X, where no command begins" % (name, line.strip(), t))
    need(len(raw) <= 4 or inside, name + ": no command names a place")
    return 0


def form_txt_or_script(body, raw, name): return form_script(body, raw, name) if script_kind(name) else form_txt(body, raw, name)


FORMS = {"bin": form_bin, "wav": form_wav, "png": form_png, "json": form_json, "txt": form_txt_or_script}


# ---- the catalogue --------------------------------------------------------------------------------------------------------------

def read_contents(folder):
    """-> {file: [(offset, bytes)]}"""
    files, name = {}, None
    for line in open(os.path.join(folder, "contents.txt")).read().splitlines()[1:]:
        if line.startswith("#") or line.startswith("end "): continue
        if line.startswith(" "): files[name] += [tuple(int(x, 16) for x in p.split("+")) for p in line.split()]
        else: name = line.split()[0]; files[name] = []
    return files


def check_catalogue(a):
    from disasm import rom_off
    rom, folder = data(ROM), os.path.join(a.out, "assets")
    os.makedirs(a.out, exist_ok=True)
    p = subprocess.run([a.strict, "--import", ROM, folder], capture_output=True, text=True)
    need(p.returncode == 0, "the import failed: " + p.stderr)
    code = bytearray(SIZE)
    for at, size, _, _, concluded in json.load(open(os.path.join(ROOT, "build/disasm.json")))["insns"]:
        if not concluded: code[at:at + size] = b"\1" * size
    seen, kinds, entries = bytearray(SIZE), {}, 0
    for line in open(os.path.join(ROOT, "cfg/assets.txt")):
        f = line.split(";")[0].split()
        if len(f) != 4 or line[0] == "#": continue
        at, n = rom_off(int(f[0], 16)), int(f[1])
        need(not any(seen[at:at + n]), "%s is in the catalogue twice" % f[0])
        seen[at:at + n] = b"\1" * n
        kinds[f[2]] = kinds.get(f[2], 0) + n; entries += 1
        if f[2] == "blank": need(not any(rom[at:at + n]) and f[3] == "unexplored/empty", f[0] + " is not blank")
        elif f[2] == "code": need(all(code[at:at + n]) and f[3] == "program/seen_running", "%s, %s: not the code that was seen running, or in another file" % (f[0], f[3]))
        elif f[2] != "code_as_data": need(not any(code[at:at + n]), "%s, %s: has code in it that was seen running" % (f[0], f[3]))
    rest = sum(1 for i in range(SIZE) if not seen[i])
    need(rest == 0, "%d bytes of the ROM are not in the catalogue" % rest)
    print("catalogue: %d entries; every byte of the ROM is in it once (code that was seen running: %d bytes, in program/seen_running and, where it is read as data, program/read_as_data)" % (entries, sum(code)))
    image = check_image(a, folder, rom)
    FOLDER[0] = folder
    files = read_contents(folder)
    largest, total, forms = [], 0, {}
    for name, pieces in files.items():
        body, raw = data(os.path.join(folder, name)), b"".join(rom[x:x + n] for x, n in pieces)
        form = name.rsplit(".", 1)[1]
        share = FORMS[form](body, raw, name)                                  # read here without the program's help; -> bytes that are only in a chunk of our own
        f = forms.setdefault(form, [0, 0, 0, 0]); f[0] += 1; f[1] += len(raw); f[2] += len(body); f[3] += share
        total += len(body); largest.append((len(raw), name, max(n for _, n in pieces)))
    on_disk = {os.path.relpath(os.path.join(d, f), folder) for d, _, fs in os.walk(folder) for f in fs}
    need(on_disk == set(files) | {"contents.txt"}, "other files than those of the list: %s" % (on_disk ^ set(files)))
    largest.sort(reverse=True)
    print("%d files, %d bytes. The largest: %s" % (len(files), total, "; ".join("%s with %d bytes of the ROM (%.1f %%, longest stretch %d)" % (n, s, 100 * s / SIZE, p) for s, n, p in largest[:4])))
    need(largest[0][0] < SIZE // 20, "a file has more than a twentieth of the ROM")
    for k, (n, r, d, own) in sorted(forms.items()): print("  .%-5s %4d files, %8d bytes of the ROM (%5.2f %%) as %8d bytes; %d of these in a chunk of our own" % (k, n, r, 100 * r / SIZE, d, own))
    for k, n in sorted(kinds.items(), key=lambda t: -t[1]): print("  %-15s %8d bytes  %5.2f %%" % (k, n, 100 * n / SIZE))
    return True


# ---- the player ------------------------------------------------------------------------------------------------------------------

def window(a, folder, script, *extra, env=(), code=0, program=None):
    """the window program with a scripted player, see tools/check_window.py"""
    e = {k: v for k, v in os.environ.items() if not k.startswith("DKC2_")}
    e.update(SDL_VIDEODRIVER="dummy" if a.wine else "offscreen", SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software", DKC2_LOG="1", DKC2_NO_DIALOG="1", DKC2_FAST="1", DKC2_NEW="1", DKC2_ACTIONS=script)       # DKC2_NEW: "go on with the last game?" is not asked
    e.update(dict(env))
    command = [program or a.program]
    if a.wine:
        e.pop("DISPLAY", None); e.pop("WAYLAND_DISPLAY", None)
        e.update(WINEPREFIX=a.prefix, WINEDEBUG="-all")
        command = [a.wine] + command
        extra = ["Z:" + x.replace("/", "\\") if x.startswith("/") else x for x in extra]
        if folder: folder = "Z:" + folder.replace("/", "\\")
    command += (["--folder", folder] if folder else []) + list(extra)
    p = subprocess.run(command, env=e, capture_output=True, timeout=300, cwd=a.out)
    text = p.stdout.decode("utf-8", "replace").replace("\r", "") + p.stderr.decode("utf-8", "replace")
    need(code is None or p.returncode == code, "exit status %d\n%s" % (p.returncode, text[-1500:]))
    need("Sanitizer" not in text and "runtime error" not in text, "a sanitizer complains:\n" + text[-3000:])
    return text


def tree(folder):
    """name: checksum. A state made during a start holds the time of day (bytes 24-31) and a checksum that covers it (16-19): two starts of the same program
    differ there, and only there"""
    def content(path):
        b = data(path)
        return b[:16] + b[20:24] + b[32:] if os.path.basename(path) in ("before-loading.state", "when-you-quit.state") else b
    return {os.path.relpath(os.path.join(d, f), folder): hashlib.sha1(content(os.path.join(d, f))).hexdigest() for d, _, fs in os.walk(folder) for f in fs}


def memory(text): return re.findall(r"memory: (\w+), frame (\d+)", text)


def no_rom_in(folder):
    """no file there is the ROM or a large part of it: none holds a twentieth of it. (Which places of the ROM a file holds: the test "catalogue". Pieces of 32 KiB and more in a row do
    occur: samples, scripts and pictures lie like that in the ROM, too.) A plain file is as long as its piece of the ROM. A text is several times longer than the bytes it stands for
    (the animations: 36787 bytes of the ROM as 236528 bytes of text), so for the files with a form the list's number of bytes in the ROM counts, and the size only up to a quarter of the ROM"""
    in_rom = {}
    for line in open(os.path.join(folder, "contents.txt")).read().splitlines()[1:]:
        f = line.split()
        if len(f) == 4 and not line.startswith((" ", "#")): in_rom[f[0]] = int(f[3])
    for d, _, fs in os.walk(folder):
        for f in fs:
            name, size = os.path.relpath(os.path.join(d, f), folder), os.path.getsize(os.path.join(d, f))
            if name == "contents.txt": continue
            need(name in in_rom, "%s is not in the list" % name)
            need(in_rom[name] < SIZE // 20, "%s holds %d bytes of the ROM" % (name, in_rom[name]))
            need(size < (SIZE // 20 if name.endswith(".bin") else SIZE // 4), "%s has %d bytes" % (name, size))


def fresh(a, name):
    folder = os.path.join(a.out, "players", name)
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder)
    return folder


class Home:
    """the system's usual folder for the player's files: `user`. On Linux in a home of its own. Wine asks its registry and not the environment, so there it is the one of the prefix: what lies in it
    is put aside and comes back afterwards"""
    def __init__(self, a, name):
        self.home, self.wine = fresh(a, name), a.wine
        self.env = {} if a.wine else {"HOME": self.home, "XDG_DATA_HOME": self.home + "/data"}
        self.user = self.home + "/data/dkc2"
        if a.wine:
            roaming = glob.glob(os.path.join(a.prefix, "drive_c/users/*/AppData/Roaming"))
            roaming = [r for r in roaming if "/Public/" not in r]
            need(len(roaming) == 1, "which user folder of Wine's? %s" % roaming)
            self.user, self.aside = roaming[0] + "/dkc2", roaming[0] + "/dkc2.aside"
            need(not os.path.exists(self.aside), self.aside + " is there: a test was interrupted")
    def __enter__(self):
        if self.wine and os.path.exists(self.user): os.rename(self.user, self.aside)
        return self
    def __exit__(self, *_):
        if self.wine:
            shutil.rmtree(self.user, ignore_errors=True)
            if os.path.exists(self.aside): os.rename(self.aside, self.user)


LEVEL = {"DKC2_RANDOM": "3", "DKC2_LEVEL": "3"}
PLAY = "1600:memory,1601:quit"


def first_start(a):
    """an empty folder with a space and an accent; the program in it; the ROM once, then gone; a level is played, the same both times"""
    folder = fresh(a, "Mein Spiél 1")
    program = shutil.copy(a.program, folder)
    rom = shutil.copy(ROM, os.path.join(a.out, "players", "my rom.smc"))
    with Home(a, "home of first_start") as h:
        env = dict(LEVEL, **h.env)
        one = window(a, None, PLAY, rom, env=env, program=program)
        need("assets: written" in one, "nothing was written:\n" + one[-800:])
        need(data(rom) == data(ROM), "the player's ROM was touched")
        os.unlink(rom)
        two = window(a, None, PLAY, env=env, program=program)
        need(not os.path.exists(h.user), "something is in the usual folder, too")
    need("assets: read" in two and "start screen" not in two, "the second start asked:\n" + two[-800:])
    need(memory(one) and memory(one) == memory(two), "not the same play: %s %s" % (memory(one), memory(two)))
    need(set(os.listdir(folder)) - {"dkc2.srm", "dkc2.srm.bak", "states"} == {"assets", "dkc2.ini", os.path.basename(program)}, "in the folder: %s" % os.listdir(folder))
    no_rom_in(folder + "/assets")
    return "memory %s at frame %s both times; %d files" % (memory(two)[0] + (len(tree(folder + "/assets")),))


def damaged(a):
    """each kind of damage is refused with the file's name, the program asks, and with the ROM all is right again"""
    folder = fresh(a, "damaged")
    window(a, folder, "5:quit", ROM)
    good, assets = tree(folder + "/assets"), folder + "/assets/"
    names = sorted(n for n in good if n != "contents.txt")
    keep = os.path.join(a.out, "players", "keep")
    shutil.rmtree(keep, ignore_errors=True); shutil.copytree(folder + "/assets", keep)
    def flip(name, at):
        def do(): b = bytearray(data(assets + name)); b[at % len(b)] ^= 1; open(assets + name, "wb").write(b)
        return do
    def swap(x, y):
        def do(): os.rename(assets + x, assets + "t"); os.rename(assets + y, assets + x); os.rename(assets + "t", assets + y)
        return do
    def cut(name, n):
        def do(): b = data(assets + name); open(assets + name, "wb").write(b[:len(b) - n])
        return do
    def edit_list(change):                                                   # with the right checksum: a folder that somebody made up
        def do():
            t = data(assets + "contents.txt").decode(); t = change(t[:t.rindex("end ")]).encode()
            open(assets + "contents.txt", "wb").write(t + b"end %08x\n" % zlib.crc32(t))
        return do
    same_size = [(x, y) for i, x in enumerate(names) for y in names[i + 1:] if os.path.getsize(assets + x) == os.path.getsize(assets + y) and good[x] != good[y]]
    song, start = "sound/program.bin", "program/start_code.bin"           # two plain files (`song`: it was one until the songs became text)
    def forged():                                                            # other contents, and the list says it is right
        old = data(assets + start); new = bytes([old[0] ^ 1]) + old[1:]
        open(assets + start, "wb").write(new)
        edit_list(lambda t: t.replace("%s %d %08x" % (start, len(old), zlib.crc32(old)), "%s %d %08x" % (start, len(new), zlib.crc32(new))))()
    def disguised(ending):                                                   # a file that is not plain: its visible part is changed
        def do():
            name = next(x for x in names if x.endswith(ending))
            old = data(assets + name); new = bytearray(old)
            at = len(old) // 3                                               # in a text: a digit of a number that the game gets; remarks and places in the sheet are only to look at
            if ending == ".txt": at = re.compile(rb" [0-9A-F]*([0-9A-F])\b").search(old, at).start(1)
            if ending == ".json": at = re.compile(rb'"small": \[\[-?(\d)').search(old, at).start(1)
            new[at] ^= 1
            open(assets + name, "wb").write(new)
            edit_list(lambda t: t.replace("%s %d %08x" % (name, len(old), zlib.crc32(old)), "%s %d %08x" % (name, len(new), zlib.crc32(new))))()
        return do
    def renamed(name, change):                                               # a readable file with another number or another command in it, and the list made to fit
        def do():
            old = data(assets + name); new = change(old)
            need(new != old, "the test did not change %s" % name)
            open(assets + name, "wb").write(new)
            edit_list(lambda t: t.replace("%s %d %08x" % (name, len(old), zlib.crc32(old)), "%s %d %08x" % (name, len(new), zlib.crc32(new))))()
        return do
    first = names[0]
    cases = [("a bit in " + n, flip(n, 12345), n) for n in names[::9]] + [
        ("cut", cut(song, 1), song), ("empty", cut(start, os.path.getsize(assets + start)), start), ("longer", lambda: open(assets + song, "ab").write(b"x"), song),
        ("missing", lambda: os.unlink(assets + song), song), ("an empty folder instead", lambda: (os.unlink(assets + song), os.mkdir(assets + song)), song),
        ("the list is missing", lambda: os.unlink(assets + "contents.txt"), "contents.txt"), ("the list, a bit", flip("contents.txt", 5000), "contents.txt"),
        ("the list, cut", cut("contents.txt", 700), "contents.txt"), ("the list, empty", cut("contents.txt", os.path.getsize(assets + "contents.txt")), "contents.txt"),
        ("swapped", swap(song, "program/not_translated.bin"), "program/not_translated.bin"), ("forged", forged, start),     # the one that the list has first is named
        *[("a number changed in %s, with the right checksum in the list" % n, renamed(n, lambda old: re.sub(rb"(\n[0-9A-F]{4}: [a-z_#0-9-]+ [0-9A-F]*)([0-9A-F])\b", lambda m: m.group(1) + (b"1" if m.group(2) == b"0" else b"0"), old, count=1)), n)
          for n in ("objects/animations.txt", "sound/song_03.txt", "sound/effects_F2E730.txt", "objects/spawn_scripts.txt") if n in names],
        *[("a number changed in %s, with the right checksum in the list" % n, renamed(n, lambda old, x=x, y=y: old.replace(x, y, 1)), n)
          for n, x, y in (("levels/things.txt", b"\n 0001 0289 ", b"\n 0001 0288 "), ("levels/stages.txt", b"\n 0000    # kind 0", b"\n 0001    # kind 0")) if n in names],
        *[("another command of the same length in %s, with the right checksum in the list" % n, renamed(n, lambda old, x=x, y=y: old.replace(x, y, 1)), n)
          for n, x, y in (("objects/animations.txt", b": call ", b": sound "), ("sound/song_03.txt", b": sample ", b": tempo "), ("sound/song_03.txt", b": c-2 ", b": c#2 "),
                          ("objects/spawn_scripts.txt", b": colours_number ", b": animation ")) if n in names],
        *[("other contents with the right checksum in the list, " + e, disguised(e), next(x for x in names if x.endswith(e))) for e in sorted({os.path.splitext(x)[1] for x in names} - {".bin"})],
        ("the list names a file outside", edit_list(lambda t: t.replace(first + " ", "../" + first + " ")), "contents.txt"),
        ("the list: a place outside the ROM", edit_list(lambda t: re.sub(r"\n  [0-9a-f]+\+", "\n  3ffffff+", t, count=1)), "contents.txt"),
        ("the list: a line gone", edit_list(lambda t: re.sub(r"sound/program\.bin.*\n(  .*\n)+", "", t)), song),
        ("the list: another version", edit_list(lambda t: t.replace("dkc2 assets 2", "dkc2 assets 3", 1)), "version")]
    if same_size: cases.append(("swapped, of equal size", swap(*same_size[0]), same_size[0][0]))
    for what, do, wanted in cases:
        do()
        text = window(a, folder, "5:key=Escape,400:quit")
        trouble = re.findall(r"trouble: (.*)", text)
        need(trouble and wanted in trouble[0] and "ROM once more" in trouble[0], "%s: expected a sentence about %s, got %s" % (what, wanted, trouble or text[-500:]))
        need(not memory(text) and "state:" not in text, what + ": the game was started")
        text = window(a, folder, "5:drop=%s,300:memory,301:quit" % ("Z:" + ROM.replace("/", "\\") if a.wine else ROM))
        need(memory(text), "%s: with the ROM it does not start:\n%s" % (what, text[-800:]))
        need(tree(folder + "/assets") == good, what + ": the files are not whole again")
        need(not [f for f in os.listdir(folder) if f.startswith("assets.")], "%s: left over: %s" % (what, os.listdir(folder)))
    return "%d kinds of damage" % len(cases)


def interrupted(a):
    """killed at moments of the import: never half a folder; the next start asks or goes on, and what is left over goes away"""
    if a.wine: return "not under Wine"
    there, before = 0, time.time()
    window(a, fresh(a, "interrupted"), "5:quit", ROM)
    whole_run = time.time() - before                                         # start, import, end
    for k in range(1, 25):
        ms = 1000 * whole_run * k / 22
        folder = fresh(a, "interrupted")
        e = dict(os.environ, SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software", DKC2_LOG="1", DKC2_NO_DIALOG="1", DKC2_FAST="1", DKC2_ACTIONS="900:quit")
        subprocess.run(["timeout", "-s", "KILL", "%.3f" % (ms / 1000), a.program, "--folder", folder, ROM], env=e, capture_output=True)
        whole = os.path.isdir(folder + "/assets")
        there += whole
        text = window(a, folder, "5:key=Escape,400:quit")
        need(("assets: read" in text) == whole and ("start screen" in text) != whole, "after %d ms: %s" % (ms, text[-500:]))
        text = window(a, folder, "300:memory,301:quit", ROM)
        need(memory(text) and not [f for f in os.listdir(folder) if f.startswith("assets.")], "after %d ms: %s" % (ms, os.listdir(folder)))
    return "24 moments, %d of them after the end" % there


def no_room(a):
    """a full disk, a folder that cannot be written: said so, the game runs from the ROM this once, nothing half is left"""
    if a.wine: return "not under Wine"
    folder = fresh(a, "no room")
    text = subprocess.run(["bash", "-c", "trap '' XFSZ; ulimit -f 40; exec \"$0\" \"$@\"", a.program, "--folder", folder, ROM], capture_output=True, text=True, timeout=120, env=dict(os.environ, SDL_VIDEODRIVER="offscreen",
                          SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software", DKC2_LOG="1", DKC2_NO_DIALOG="1", DKC2_FAST="1", DKC2_ACTIONS="300:memory,301:quit")).stdout
    need(memory(text) and "cannot be written" in text and not os.path.exists(folder + "/assets") and not os.path.exists(folder + "/assets.new"), "no room: %s %s" % (text[-600:], os.listdir(folder)))
    folder = fresh(a, "locked")
    os.chmod(folder, 0o555)
    try: text = window(a, folder, "300:memory,301:quit", ROM)
    finally: os.chmod(folder, 0o755)
    need(memory(text) and "ask for the ROM again" in text and not os.listdir(folder), "locked: " + text[-600:])
    return ""


def upgrade(a):
    """a user folder as the version of 2026-12-24 leaves it: ROM copy, settings, battery memory, a state. All move to the program (docs/frontend.md) and are as before, but the copy,
    whose name the player's own ROM has there: it stays behind, goes, and the usual folder with it; a ROM anywhere else stays, too"""
    need(a.old, "--old PROGRAM: the version without asset files, to make the folder with")
    settings = lambda ini: {re.sub(r"\s*#.*", "", l) for l in ini.decode().splitlines() if "=" in l.split("#")[0]}
    beside, keep = fresh(a, "program of upgrade"), fresh(a, "user folder of upgrade") + "/dkc2"
    start = "560:key=F7,570:memory,580:quit"
    with Home(a, "home of upgrade") as h:
        user, env = h.user, h.env
        text = window(a, None, "1500:battery=9,1540:key=F5,1560:memory,1600:quit", ROM, env=dict(env, **LEVEL), program=a.old)
        need("assets: " not in text, "--old has to be a program from before there were asset files (it keeps a copy of the ROM); %s writes asset files itself" % a.old)
        need("Saved" in text and memory(text) and data(user + "/dkc2.sfc") == data(ROM), "the old program left no copy: %s\n%s" % (os.path.isdir(user) and os.listdir(user), text[-600:]))
        ini = data(user + "/dkc2.ini").decode()
        changed = re.sub(r"^volume = \d+", "volume = 37", ini, flags=re.M)
        need(changed != ini, "no volume in dkc2.ini")
        open(user + "/dkc2.ini", "w", newline="").write(changed)
        before = tree(user)
        shutil.copytree(user, keep)
        old_settings = settings(data(user + "/dkc2.ini"))
        # what a program makes of this folder with the same script: the game itself writes, too. The old one has another front end by now, so other states and settings: --twin has the same
        old = window(a, None, start, env=env, program=a.twin or a.old)
        expected = {f: h for f, h in tree(user).items() if not f.startswith("assets/")}
        twin_settings = settings(data(user + "/dkc2.ini"))
        shutil.rmtree(user); shutil.copytree(keep, user)
        program = shutil.copy(a.program, beside); shutil.copy(ROM, beside + "/dkc2.sfc")          # the player's own ROM, with the very name
        text = window(a, None, start, env=env, program=program)
        after = tree(beside)
        need("assets: written" in text and "old copy of the ROM is removed" in text and "are beside the program now" in text, text[-900:])
        need(data(beside + "/dkc2.sfc") == data(ROM), "the wrong ROM is gone")
        need(not os.path.exists(user), "the usual folder is still there: %s" % (os.path.isdir(user) and os.listdir(user)))
        need(not os.path.exists(beside + "/dkc2-moving"), "dkc2-moving is left beside the program")
        for f in expected:
            need(f in after or f == "dkc2.sfc", f + " is missing")
            # dkc2.ini: every line the twin writes must be there; the program may write more (settings that came after the twin was built: zoom_follows and room_end of
            # 2026-12-25, which made the whole file differ). The other files byte for byte.
            if f == "dkc2.ini": need(twin_settings <= settings(data(beside + "/dkc2.ini")), "dkc2.ini lacks or changes lines of the twin's: %s" % sorted(twin_settings - settings(data(beside + "/dkc2.ini"))))
            elif f != "dkc2.sfc": need(after[f] == expected[f], f + " is not what %s leaves after the same start" % ("the twin" if a.twin else "the old program"))
        need(all(f in after for f in before if f != "dkc2.sfc"), "a file is gone: %s" % sorted(set(before) - set(after)))
        lost = old_settings - settings(data(beside + "/dkc2.ini"))
        need(len(old_settings) > 20 and not lost, "dkc2.ini has lost or changed: %s" % sorted(lost))
        need("volume = 37" in data(beside + "/dkc2.ini").decode(), "the settings are lost")
        need("Loaded" in text and int(memory(text)[0][1]) > 1400 and memory(text) == memory(old), "the state was not loaded, or not as by the old program: " + text[-900:])
        text = window(a, None, "40:memory,41:quit", env=env, program=program)
        need("assets: read" in text and memory(text), "the start after it: " + text[-600:])
        need(not os.path.exists(user), "the start after it made the usual folder again")
        os.makedirs(user); open(user + "/dkc2.sfc", "wb").write(bytes(SIZE))  # a file of that name that is something else is left alone, and so is the folder: the files beside the program count
        window(a, None, "40:memory,41:quit", env=env, program=program)
        need(data(user + "/dkc2.sfc") == bytes(SIZE), "a foreign file was removed")
    return "kept: " + " ".join(sorted(f for f in before if f != "dkc2.sfc"))


def lacks_code(a, importer, name, is_older):
    """a folder made by an earlier version, which left out the code that was seen running: the bytes are not there and not in the program, so the program names a file it lacks and asks
    for the ROM once more, and does not start the game; with the ROM the folder is made anew; with the ROM lying beside the program it does that without asking"""
    folder = fresh(a, name)
    subprocess.run([importer, "--import", ROM, folder + "/assets"], check=True)
    need(is_older(folder + "/assets"), "not a folder of that version")
    text = window(a, folder, "400:memory,401:quit")
    trouble = re.findall(r"trouble: (.*)", text)
    need(trouble and "lacks a part of the game that this one needs (program/" in trouble[0] and "another version" in trouble[0] and "ROM once more" in trouble[0],
         "expected a sentence about the missing part, got %s" % (trouble or text[-500:]))
    need("assets: read" not in text and "assets: written" not in text and "start screen" in text, "the game was started from a folder that lacks a part: " + text[-500:])
    now = window(a, folder, "5:drop=%s,%s" % ("Z:" + ROM.replace("/", "\\") if a.wine else ROM, PLAY.replace("1600", "1900").replace("1601", "1901")), env=LEVEL)
    whole = fresh(a, name + ", new")
    window(a, whole, "5:quit", ROM)
    need(memory(now) and tree(folder + "/assets") == tree(whole + "/assets"), "with the ROM the folder is not what a fresh import makes: %s" % now[-500:])
    need(not [f for f in os.listdir(folder) if f.startswith("assets.")], "left over: %s" % os.listdir(folder))
    text = window(a, folder, "40:memory,41:quit")
    need("assets: read" in text and memory(text), "the start after it: " + text[-500:])
    beside = fresh(a, name + ", ROM beside")                                 # as on the player's desktop: program, ROM and the older folder together
    program = shutil.copy(a.program, beside); shutil.copy(ROM, beside + "/dkc2.sfc")
    subprocess.run([importer, "--import", ROM, beside + "/assets"], check=True)
    with Home(a, "home of " + name) as h:
        text = window(a, None, "40:memory,41:quit", env=h.env, program=program)
    need("assets: written" in text and memory(text) and "start screen" not in text and tree(beside + "/assets") == tree(whole + "/assets"), "with the ROM beside the program: " + text[-600:])
    return "the sentence: " + trouble[0][:210]


def older_files(a):
    """a folder with the plain files of the version before the readable ones ("dkc2 assets 1"). Until 2026-12-24 it was read and written again in today's forms without a ROM;
    it has no code that was seen running, so since 2026-12-25 the ROM is needed once more"""
    need(a.plain, "--plain PROGRAM: a headless program of the version with plain files only")
    return lacks_code(a, a.plain, "older files", lambda d: b"dkc2 assets 1" in data(d + "/contents.txt")[:20])


def earlier_table(a):
    """a folder of the readable files published on 2026-12-24 (step 3)"""
    need(a.step3, "--step3 PROGRAM: a headless program of the step 3 published on 2026-12-24")
    return lacks_code(a, a.step3, "earlier table", lambda d: b"dkc2 assets 2" in data(d + "/contents.txt")[:20] and not os.path.exists(d + "/program/seen_running.bin"))


def published_table(a):
    """a folder of the files as they were published on 2026-12-25 before more of them became text (animations and the others as plain files): it has every byte, so the game
    starts from it without the ROM, the same play as from a fresh folder, and the folder is written anew in the forms of today"""
    need(a.published, "--published PROGRAM: a headless program with the asset table published on 2026-12-25 (animations still a plain file)")
    folder, whole = fresh(a, "published table"), fresh(a, "published table, new")
    subprocess.run([a.published, "--import", ROM, folder + "/assets"], check=True)
    need(os.path.exists(folder + "/assets/program/seen_running.bin") and os.path.exists(folder + "/assets/objects/scripts.bin"), "not a folder of that version")
    before = tree(folder + "/assets")
    fresh_play = window(a, whole, PLAY, ROM, env=LEVEL)
    text = window(a, folder, PLAY, env=LEVEL)                                # no ROM
    need("assets: read" in text and "assets: written anew" in text and "start screen" not in text and "trouble" not in text, "not read and written anew without the ROM: " + text[-600:])
    need(memory(text) and memory(text) == memory(fresh_play), "not the same play as from a fresh folder: %s %s" % (memory(text), memory(fresh_play)))
    after = tree(folder + "/assets")
    need(after == tree(whole + "/assets") and after != before, "the folder is not what a fresh import makes")
    need(not [f for f in os.listdir(folder) if f.startswith("assets.")], "left over: %s" % os.listdir(folder))
    text = window(a, folder, "40:memory,41:quit")
    need("assets: read" in text and "written" not in text and memory(text), "the start after it: " + text[-500:])
    return "read without the ROM and written anew: %d files before, %d now, %d of them new or changed; memory %s at frame %s as from a fresh folder" % (
        (len(before), len(after), sum(1 for f in after if before.get(f) != after[f])) + memory(fresh_play)[0])


def folders(a):
    """beside the program if one can write there; else the user's folder; a finished folder beside a program one cannot write to; files in the user's folder move to the program as
    soon as one can write there (more on that: tools/check_window.py, files_moved and the tests after it)"""
    if a.wine: return "not under Wine"
    home, beside = fresh(a, "home of folders"), fresh(a, "program of folders")
    env, user = {"HOME": home, "XDG_DATA_HOME": home + "/data"}, home + "/data/dkc2"
    program = shutil.copy(a.program, beside)
    window(a, None, "5:quit", ROM, env=env, program=program)
    need(os.path.isdir(beside + "/assets") and not os.path.exists(user), "1: %s, %s" % (os.listdir(beside), os.path.exists(user) and os.listdir(user)))
    os.unlink(beside + "/dkc2.ini"); os.chmod(beside, 0o555)
    try: text = window(a, None, "40:memory,41:quit", env=env, program=program)
    finally: os.chmod(beside, 0o755)
    need("assets: read" in text and memory(text) and os.listdir(user) == ["dkc2.ini"], "2: %s\n%s" % (os.listdir(user), text[-500:]))
    shutil.rmtree(beside + "/assets")
    os.chmod(beside, 0o555)
    try: text = window(a, None, "40:quit", ROM, env=env, program=program)    # nothing can be written beside the program: the files are made in the user's folder
    finally: os.chmod(beside, 0o755)
    need(os.path.isdir(user + "/assets") and not os.path.exists(beside + "/assets"), "3: %s %s" % (os.listdir(beside), os.listdir(user)))
    text = window(a, None, "40:memory,41:quit", env=env, program=program)    # now one can write there: they move
    need("are beside the program now" in text and "assets: read" in text and memory(text), "4: " + text[-500:])
    need(os.path.isdir(beside + "/assets") and os.path.exists(beside + "/dkc2.ini") and not os.path.exists(user), "4: %s %s" % (os.listdir(beside), os.path.exists(user) and os.listdir(user)))
    return ""


PLAYER = [first_start, damaged, interrupted, no_room, upgrade, older_files, earlier_table, published_table, folders]


def check_player(a):
    os.makedirs(os.path.join(a.out, "players"), exist_ok=True)
    bad = 0
    for test in PLAYER:
        if a.names and test.__name__ not in a.names: continue
        try: print("ok   %s: %s" % (test.__name__, test(a) or test.__doc__.split(";")[0].split(":")[0]), flush=True)
        except Failed as e: bad += 1; print("FAIL %s: %s" % (test.__name__, e), flush=True)
    return bad == 0


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("what", choices=["plays", "catalogue", "player"]); ap.add_argument("names", nargs="*", help="player: only these tests")
    ap.add_argument("--exe", default=os.path.join(ROOT, "build/pc/dkc2_headless"), help="the usual headless program")
    ap.add_argument("--strict", default=os.path.join(ROOT, "build/watch/dkc2_headless"), help="the one that watches the reads of ROM")
    ap.add_argument("--program", default=os.path.join(ROOT, "build/pc/dkc2")); ap.add_argument("--old", help="for upgrade: the window program from before there were asset files")
    ap.add_argument("--twin", help="for upgrade: a window program with the same front end and asset files done in another way; without it --old has to have the same front end")
    ap.add_argument("--plain", help="for older_files: a headless program that writes the plain files of 2026-12-24")
    ap.add_argument("--step3", help="for earlier_table: a headless program of the step 3 published on 2026-12-24, whose files lack the code that was seen running")
    ap.add_argument("--published", help="for published_table: a headless program with the asset table published on 2026-12-25, before animations, songs and the others became text")
    ap.add_argument("--wine", help="the wine to run --program (a .exe) with"); ap.add_argument("--prefix", default=os.path.join(ROOT, "build/wine"), help="Wine's folder (WINEPREFIX)"); ap.add_argument("--out", default=os.path.join(ROOT, "build/check_assets"))
    ap.add_argument("--levels", default="all"); ap.add_argument("--seeds", default="1"); ap.add_argument("--replays", default="all"); ap.add_argument("--native", action="store_true")
    ap.add_argument("--frames", type=int, default=4000); ap.add_argument("--shots", type=int, default=100, help="a picture every so many logic frames"); ap.add_argument("--jobs", type=int, default=2)
    ap.add_argument("--part", help="i/n: only every n-th play")
    a = ap.parse_args()
    for k in ("exe", "strict", "program", "old", "plain", "step3", "twin", "published", "out", "prefix"): setattr(a, k, getattr(a, k) and os.path.abspath(getattr(a, k)))
    try: ok = {"plays": check_plays, "catalogue": check_catalogue, "player": check_player}[a.what](a)
    except Failed as e: print("FAIL", e); ok = False
    sys.exit(not ok)


if __name__ == "__main__":
    main()
