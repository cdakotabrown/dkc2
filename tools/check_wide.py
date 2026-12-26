#!/usr/bin/env python3
"""Tests of the wide view (pc/src/video_wide.h, docs/wide.md), with the headless program and, for rewind, the window program. Opens no window.

  tools/check_wide.py [--program build/pc/dkc2_headless] [--jobs 2] [--extra 43] [--out FOLDER] [memory|seams|hud|keep|states|rewind|tour|sides|faults|cost ...] [--levels 3,8|all] [--plays all|none|name,...]

memory   each play (each level with random buttons, and the recorded scenarios of build/lockstep) without and with the wide view: after every logic frame the whole machine as a
         saved state has it, sound CPU too, must be equal; every picture of the console must be equal; the middle of the wide picture must be that picture; beside the room's edge
         must be nothing. Left out of the middle: pixels where a counter stands or stood when the view is not in the middle (it has another place there), and column 255 in the
         levels with the lantern (upload program 18), which the console leaves dark at the edge of its own picture.
seams    in the same plays: is there a picture in which the join between the console's part and the sides is seen from top to bottom
hud      in plays with random buttons: the counters (bananas, lives: the sprites the game draws before the objects') that the console shows in a corner of its picture stand as far from
         the corner of what the view shows, and not where the console's picture has them. Judged where the rule is plain: in the four corners, 48 x 40 pixels each
keep     wide_keep(), frames of nonsense and wide_put_back() after each picture, as "less button delay" uses them: all wide pictures equal
early    with "less button delay" (pc/src/early.c): memory and sound as without both; the wide picture shown one frame ahead is, sides and middle, the wide picture that comes a
         frame later without it. Left out: pictures whose middle is not the coming one (tools/check_early.py says why for each), since there the sides cannot be, either
sprites  the same as "memory" with "no sprite limit" on, where more than 32 sprites meet; and the sides do not depend on that setting
files    the tours from the asset files alone, with a program built with PC_DEFS=-DPC_ROMWATCH (--strict), which stops at the first read of a byte that is in no file
states   a state is saved, 300 frames are played, the state is loaded and they are played again, with the wide view on: all memory equal
rewind   the window program with "Wide view = 16:9": holds the rewind key again and again; every frame played again is the frame it was, and the same as with 4:3
tour     a camera goes through the whole level. What comes to life in the wide part had a stand-in before, at the same place, with the same picture and colours; what the game lets go
         of there stays; the console's own 256 pixels are drawn a second time by the wide view's code and must be the console's. Exceptions are counted and listed by type.
sides    at many places of the tour two copies of the program move the camera until the console itself shows what was in the sides: each layer must be the same picture
faults   each test above with a fault planted in the program: it must notice
cost     processor time from picture to picture, without and with. Wants an idle machine
--tall 72: the view is so many lines higher above and below as well (WIDE_TALL; --extra 0 --tall 72 is a view that is only taller). Then
         memory, seams, hud, keep, early, states look at the whole taller picture (nothing outside the room above and below; the joins above and below; counters at the view's upper edge);
         sides moves the copies' camera up and down, too, until the console shows what was above and below: each layer the same picture, where the console has that line of the layer's map;
         tour counts the rows of backdrops drawn above and below that the console's picture never shows in the whole tour: 32 or more mean a backdrop that does not go on there;
         faults plants more faults: 17 runs.
hold     (with --tall) do the lines beyond an edge look like the lines a period before it, as the view draws them? The console's picture has the answer for its own lines: in a tour of
         the level its upper and lower 24 (then 40) lines are taken away, the rest is looked at as the view looks at the whole picture (do the lines repeat at its edges, where is the
         water), and each line taken away is drawn with the values the view would give it and with its own, without sprites: all 256 pixels must be equal. This is the check of what
         per-line effects (the honey's waves, the mine's mist, the water) do above and below; what the backdrops' maps hold there is "tour"'s count of rows, and the level's own layers "sides".
A play in which the camera hardly moves tests little: "memory" tells how far it went and lists the levels below 256 pixels.
Exit status 1 if anything fails. A play that does not come to its end is a failure."""
import argparse, collections, glob, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ap = argparse.ArgumentParser()
ap.add_argument("tests", nargs="*")
ap.add_argument("--program", default=os.path.join(HERE, "build/pc/dkc2_headless"))
ap.add_argument("--window", help="normally dkc2 beside the program")
ap.add_argument("--strict", help="for files: a headless program built with PC_DEFS=-DPC_ROMWATCH")
ap.add_argument("--rom", default=os.path.join(HERE, "baserom/game.sfc"))
ap.add_argument("--replays", default=os.path.join(HERE, "build/lockstep"))
ap.add_argument("--out", help="normally check_wide beside the program")
ap.add_argument("--jobs", type=int, default=2)
ap.add_argument("--hold-frames", type=int, default=30000, help="hold: the tour ends after so many frames at the latest")
ap.add_argument("--extra", default="43")
ap.add_argument("--set", default="", help="variables for every play, NAME=value,NAME=value: e.g. WIDE_WHOLE=1 (the console's own lines drawn by the view's code) or WIDE_SHIFT=2")
ap.add_argument("--tall", type=int, default=0, help="lines more above and below (WIDE_TALL), 0 to 72; with it the tests look at the lines above and below, too")
ap.add_argument("--levels", default="all")
ap.add_argument("--plays", default="all")
ap.add_argument("--frames", type=int, default=2500, help="of plays with random buttons")
ap.add_argument("--seeds", default="1", help="of plays with random buttons, for memory")
ap.add_argument("--shots", type=int, default=0, help="tour: a picture every so many frames of logic, into the folder of --out (pictures of the game: never into git)")
ap.add_argument("--timeout", type=int, default=1200)
args = ap.parse_args()
ALL = list(range(48)) + list(range(96, 100)) + list(range(104, 196))
LEVELS = ALL if args.levels == "all" else [int(x) for x in args.levels.split(",") if x]
EXTRA = [int(x) for x in args.extra.split(",")]
OUT = os.path.abspath(args.out or os.path.join(os.path.dirname(os.path.abspath(args.program)), "check_wide"))
WINDOW = os.path.abspath(args.window or os.path.join(os.path.dirname(os.path.abspath(args.program)), "dkc2"))
os.makedirs(OUT, exist_ok=True)
STEP = 201                      # between two places of the sides test
# What the tour may find. Things that appear by themselves in the middle of the picture, too: no stand-in can know when.
THROWN = {"1D0": "thrown out of the ground or the water", "1D4": "the splash or dust of $1D0", "130": "a shot", "014": "smoke", "2F4": "sparks at the wheels", "2E8": "what is thrown at the car"}


# Kinds of levels (upload programs) in which the view grows upward and downward although the console never shows 32 rows of the backdrops' maps: the reason, and what it rests on
ROWS_NEVER_SHOWN = {}      # none: the masts above the clouds (program 13), where the console never shows 32 rows of the two cloud layers, do not grow


# Layers whose look depends on where the camera is, so that two places of the camera cannot show the same. They are not left out: the sides may differ no more often than what both runs
# have inside the console's own picture.
BY_CAMERA = {(25, "bg1"): "beams of light: brightest in the middle of the picture, their slant follows the camera (docs/scene.md, beams)"}


def play(env, replay=None, timeout=None, program=None, rom=None):
    e = {k: v for k, v in os.environ.items() if not k.startswith(("WIDE", "DKC2", "SHOT", "SEED", "LEVEL", "FRAMES", "EARLY", "PICTURES", "MEMORY", "ROMWATCH", "ALL_SPRITES"))}
    e.update(SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", **{k: str(v) for k, v in env.items()})
    if "WIDE" in env and "WIDE_TALL" not in env: e["WIDE_TALL"] = str(args.tall)
    for pair in filter(None, args.set.split(",")): e[pair.split("=")[0]] = pair.split("=")[1]
    try: r = subprocess.run([program or args.program, rom or args.rom] + ([replay] if replay else []), env=e, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=timeout or args.timeout)
    except subprocess.TimeoutExpired as x: return None, (x.stdout or b"").decode("utf-8", "replace")
    return r.returncode, r.stdout.decode("utf-8", "replace")


def plays():
    """name -> (replay or None, settings)"""
    found = {os.path.basename(f)[:-len("_1.replay")]: f for f in sorted(glob.glob(os.path.join(args.replays, "*_1.replay")))}
    result = {}
    for n in LEVELS:
        for seed in args.seeds.split(","): result["level%d seed %s" % (n, seed)] = (None, dict(LEVEL=n, SEED=seed, RIGHT=1, FRAMES=args.frames))
    if args.plays != "none":
        for name in found:
            if not re.fullmatch(r"level\d+", name) and (args.plays == "all" or name in args.plays.split(",")): result[name] = (found[name], {})
    return result


def lines(text, word): return [l for l in text.split("\n") if l.startswith(word + " ")]
def number(text, name): m = re.search(r"%s (\d+)" % name, text); return int(m[1]) if m else 0


def original_stops(status, text):
    """Random buttons can lead to a `stp` of the original's own code (docs/TRAPS.md, "A run stops at the `stp` at $B4B31A"). Such a play is compared up to there, and must stop there
    with the same registers with the wide view. -> the message or None, the text without it (it is written into the middle of another line). Any other end is a failure."""
    m = re.search(r"cpu_fail: (stp executed at \$B4B31A .*)\n", text)
    return (m[1], text[:m.start()] + text[m.end():]) if status == 2 and m else (None, text)


def memory_one(name, replay, env, extra, fault=0):
    trouble, told = [], []
    status, plain = play(dict(env, WIDE=0, WIDE_TALL=0, WIDE_CHECK=1), replay)
    stop, plain = original_stops(status, plain)
    if status != 0 and not stop: return ["the play without the wide view ended with %s" % status], ""
    mem, pic = lines(plain, "MEM"), [l.split()[:3] for l in lines(plain, "PIC")]
    for e in extra:
        status, text = play(dict(env, WIDE=e, WIDE_CHECK=1, WIDE_FAULT=fault), replay)
        stop2, text = original_stops(status, text)
        if stop != stop2: trouble.append("+%d: ended with %s, %s, without the wide view: %s" % (e, status, stop2, stop)); continue
        if status != 0 and not stop: trouble.append("+%d: ended with %s" % (e, status)); continue
        mem2, pic2 = lines(text, "MEM"), [l.split() for l in lines(text, "PIC")]
        if not mem or len(mem) != len(mem2): trouble.append("+%d: %d logic frames, without %d" % (e, len(mem2), len(mem)))
        other = [a for a, b in zip(mem, mem2) if a != b]
        if other: trouble.append("+%d: memory differs in %d of %d frames, first: %s" % (e, len(other), len(mem), other[0]))
        if [p[:3] for p in pic2] != pic: trouble.append("+%d: the console's pictures differ" % e)
        middle = [p for p in pic2 if p[3] != "0"]
        if middle: trouble.append("+%d: the middle differs in %d pictures, first %s: %s pixels" % (e, len(middle), middle[0][1], middle[0][3]))
        beyond = lines(text, "BEYOND")
        if beyond: trouble.append("+%d: pixels beyond the room in %d pictures, first: %s" % (e, len(beyond), beyond[0]))
        behind = lines(text, "BEHIND")
        if behind: trouble.append("+%d: counters stayed behind in %d pictures, first: %s" % (e, len(behind), behind[0]))
        counts = "".join(lines(text, "COUNTS"))
        there = re.search(r"PLAYED level %s for (\d+) frames, the camera went (\d+)" % env.get("LEVEL", "x"), text)
        if "LEVEL" in env and not there: trouble.append("+%d: the level was never reached" % e)
        told.append("+%d: %scamera went %s, %d frames, %d pictures, %d wide, %d not in the middle, %d with counters moved, sprites not told apart in %d"
                    % (e, there[1] + " frames there, " if there else "", there[2] if there else "(not counted)", len(mem2), len(pic2), number(counts, "wide"), number(counts, "shifted"), sum(p[4] != "0" for p in pic2), number(counts, "unknown")))
    if stop: told.append("the original's own code stops this play: " + stop)
    return trouble, "; ".join(told)


def tour_one(level, extra, fault=0):
    """-> trouble, summary, counters"""
    more = {}
    if args.shots:
        more = dict(SHOT_DIR=os.path.join(OUT, "shots%d_%d" % (level, extra)), SHOT_EVERY=args.shots, WIDE_SHOTS=1)
        os.makedirs(more["SHOT_DIR"], exist_ok=True)
    status, text = play(dict(more, WIDE=extra, WIDE_TOUR=3, WIDE_TRACK=1, WIDE_REDRAW=1, WIDE_CHECK=2, SEED=1, RIGHT=1, LEVEL=level, FRAMES=30000, WIDE_FAULT=fault))
    open(os.path.join(OUT, "tour%d_%d.txt" % (level, extra)), "w").write("\n".join(l for l in text.split("\n") if l[:3] != "LS "))
    trouble, c = [], collections.Counter()
    if status != 0: return ["ended with %s" % status], "", c
    end = re.search(r"TOUR (.*)", text)
    went, places = re.search(r"PLAYED level %d for \d+ frames, the camera went (\d+)" % level, text), re.search(r"TOUR .*, (\d+) of (\d+) places", text)
    if not end: trouble.append("the tour did not come to its end")
    # (a room of exactly one screen has nothing at its sides, "wide 0", and its camera cannot move)
    elif int(places[2]) and int(places[1]) * 2 < int(places[2]) and (not went or int(went[1]) < 64) and number("".join(lines(text, "COUNTS")), "wide"): trouble.append("the camera stood still")
    c["lines"], c["lines that differ"] = number(text, "REDRAWN"), number(text, "lines,")
    if c["lines that differ"]: trouble.append("%d of %d lines of the console's picture come out otherwise" % (c["lines that differ"], c["lines"]))
    for word in ("BEYOND", "BEHIND"):
        if lines(text, word): trouble.append("%d x %s" % (len(lines(text, word)), lines(text, word)[0]))
    # Above and below: rows of a backdrop's map that the console's picture never shows in the whole tour. A backdrop that does not repeat downward has 32 such rows (256 less the 224 lines) and
    # the view may not grow there. test_tour() judges them over all levels of a kind: in a short level the backdrop moves less than the view grows.
    for l in lines(text, "ROWS"):
        m = re.search(r"program (\d+) (bg\d): (\d+) rows .*, (\d+) of them .* showed (\d+) of (\d+)\)", l)
        c["rows of backdrops drawn above and below"] += int(m[3]); c["of them never in the console's picture in this level"] += int(m[4])
        if int(m[4]) >= 32: c["rows never shown: program %s %s" % (m[1], m[2])] += int(m[4])
        if m[5] == m[6]: c["whole map shown: program %s %s" % (m[1], m[2])] = 1
    counts = "".join(lines(text, "COUNTS"))
    if number(counts, "other"): trouble.append("the lantern's light is not the console's in %d of %d lines" % (number(counts, "other"), number(counts, "cone")))
    middle = [l for l in lines(text, "PIC") if l.split()[3] != "0"]
    if middle: trouble.append("the middle differs in %d pictures, first %s" % (len(middle), middle[0]))
    for l in lines(text, "BORN"):
        f = l.split()
        kind = "born"
        if f[9] == "0": kind = "born without: thrown, or made in play" if f[2] in THROWN else "born without, partly in the console's picture" if f[7] != "0" else "BORN WITHOUT"
        c[kind] += 1
        if kind == "BORN WITHOUT": c["type " + f[2]] += 1
    for l in lines(text, "GONE"):
        f = l.split()
        c["gone" if f[9] == "1" else "gone in the console's picture, too" if f[7] != "0" else "GONE"] += 1
        if f[9] != "1" and f[7] == "0": c["gone type " + f[2]] += 1
    for l in lines(text, "VANISHED"): c["VANISHED"] += 1; c["vanished type " + l.split()[2]] += 1
    for l in lines(text, "THING"):
        f = l.split()
        c["things"] += 1
        if l.endswith("left behind"):          # it had gone away from its place and is begun anew by the game: it jumps back there
            c["begun anew by the game, from where it had been left"] += 1
            continue
        if f[5] != f[6]: c["another picture"] += 1; c["picture type " + f[2]] += 1
        if f[8] != f[9]: c["ANOTHER WAY ROUND"] += 1
        if abs(int(f[11])) > 9 or abs(int(f[13])) > 9: c["another place"] += 1; c["place type " + f[2]] += 1
    for l in lines(text, "COLORS"): c["other colours"] += 1; c["colours type " + l.split()[2]] += 1
    return trouble, (end[1] if end else "NO END, " + text[-200:].replace("\n", " | ")), c


def sides_one(level, extra, fault=0):
    status, text = play(dict(WIDE=extra, WIDE_TOUR=4, WIDE_SIDES=STEP, SEED=1, RIGHT=1, LEVEL=level, FRAMES=30000, WIDE_FAULT=fault))
    open(os.path.join(OUT, "sides%d_%d.txt" % (level, extra)), "w").write("\n".join(l for l in text.split("\n") if l[:3] != "LS "))
    if status != 0 or "badly" in text: return ["ended with %s" % status], collections.Counter(), {}
    c, layers = collections.Counter(), collections.defaultdict(lambda: [0] * 6)
    trouble, by_camera = [], [0] * 4
    for way, *m in re.findall(r"^SIDE \d+ (\w+) \d+ (bg\d) map (\w+) compared (\d+) differ (\d+) step (\d+) .* own (\d+) differ (\d+) restless (\d+)$", text, re.M):
        if way in ("up", "down"): c["beyond"] += int(m[2]); c["beyond differ"] += int(m[3])
        q = layers[m[0] + " " + m[1]]
        q[0] += int(m[2]); q[1] += int(m[3]); q[2] += 1; q[3] += int(m[3]) > 0
        c["compared"] += int(m[2]); c["differ"] += int(m[3]); q[4] += int(m[5]); q[5] += int(m[6])
        if (level, m[0]) in BY_CAMERA: by_camera = [a + int(b) for a, b in zip(by_camera, (m[2], m[3], m[5], m[6]))]
        else: c["judged"] += int(m[2]); c["wrong"] += int(m[3]) - int(m[7])
        c["one step"] += int(m[4]); c["own"] += int(m[5]); c["own differ"] += int(m[6]); c["restless"] += int(m[7])
    if c["wrong"] * 1000 > c["judged"]: trouble.append("too many")          # single pixels: something passes there in one of the two copies
    if by_camera[1] * by_camera[2] > by_camera[3] * by_camera[0]: trouble.append("a layer that depends on the camera differs more often than inside the console's picture")
    return trouble, c, layers


def each(function, items):
    with ThreadPoolExecutor(args.jobs) as pool: yield from zip(items, pool.map(function, items))       # in the items' order, as soon as each is done


def test_memory():
    bad, p, still = 0, plays(), []
    for name, (trouble, told) in each(lambda n: memory_one(n, p[n][0], p[n][1], EXTRA), list(p)):
        bad += bool(trouble)
        print("%s %s: %s" % ("FAIL" if trouble else "ok  ", name, "; ".join(trouble) or told), flush=True)
        if not trouble and name[:5] == "level" and number(told, "camera went") < 256: still.append(name[5:])
    print("memory: %d plays, %d failed; the camera went less than 256 pixels in %d plays of levels: %s" % (len(p), bad, len(still), ", ".join(still)))
    return not bad


def seams_one(name, replay, env, extra, fault=0):
    """In how many lines the colour jumps at the join, where it is seen (main_wide.c, WIDE_CHECK). An edge of the scenery can stand there, a wall or a stack of
    barrels (140 lines seen), so those are only listed. An effect that ends at the console's picture fills all 224."""
    status, text = play(dict(env, WIDE=extra, WIDE_CHECK=2, WIDE_FAULT=fault), replay)
    stop, text = original_stops(status, text)
    if status != 0 and not stop: return ["ended with %s" % status], ""
    seen, pictures = [l.split() for l in lines(text, "SEAM")], number("".join(lines(text, "COUNTS")), "wide")
    # (200 of the 224 lines of a join at the side; of a join above or below, as wide as the view, the same share of its columns)
    much = [s for s in seen if int(s[3]) >= (200 if s[2] in ("left", "right") else 200 * (256 + 2 * extra) // 224)]
    return ["%d pictures with the join seen in 200 lines or more (above and below: the same share of the columns), first: %s" % (len(much), " ".join(much[0]))] if much else [], "%d pictures wide, %d with a jump in the colours at the join%s" % (pictures, len(seen), "".join(", %s: %s lines %s" % (s[1], s[3], s[2]) for s in seen[:4]))


def test_seams():
    bad, p, pictures, seen = 0, plays(), 0, 0
    for (name, e), (trouble, told) in each(lambda j: seams_one(j[0], p[j[0]][0], p[j[0]][1], j[1]), [(n, e) for n in p for e in EXTRA]):
        bad += bool(trouble); pictures += int(told.split()[0]) if told else 0; seen += number(told, "wide,")
        print("%s %s +%d: %s" % ("FAIL" if trouble else "ok  ", name, e, "; ".join(trouble) or told), flush=True)
    print("seams: %d plays, %d failed; %d pictures wide, %d with a jump at the join" % (len(p) * len(EXTRA), bad, pictures, seen))
    return not bad


def hud_one(level, extra, fault=0):
    status, text = play(dict(WIDE=extra, WIDE_HUD=1, WIDE_CHECK=2, SEED=1, RIGHT=1, LEVEL=level, FRAMES=args.frames, WIDE_FAULT=fault))
    stop, text = original_stops(status, text)
    if status != 0 and not stop: return ["ended with %s" % status], "", collections.Counter()
    m = re.search(r"^HUD pictures in levels (\d+), with counters in a corner (\d+) \(of them (\d+) with 16 pixels or more beside the console's picture\), pixels judged (\d+), wrong (\d+); not judged: (\d+)", text, re.M)
    if not m: return ["no HUD line"], "", collections.Counter()
    c = collections.Counter(dict(zip(("pictures", "with", "far", "judged", "wrong", "sliding"), map(int, m.groups()))))
    bad, trouble = lines(text, "HUDBAD"), []
    if c["wrong"] or bad: trouble.append("%d of %d pixels of counters are not in the corner of the view, in %d pictures, first: %s" % (c["wrong"], c["judged"], len(bad), bad[0] if bad else "?"))
    for word in ("BEHIND", "BEYOND"):
        if lines(text, word): trouble.append("%d x %s" % (len(lines(text, word)), lines(text, word)[0]))
    middle = [l for l in lines(text, "PIC") if l.split()[3] != "0"]
    if middle: trouble.append("the middle differs in %d pictures, first %s" % (len(middle), middle[0]))
    return trouble, "%d pictures in the level, %d with counters in a corner, %d of them where the view shows 16 pixels or more beside the console's picture; %d pixels judged, %d wrong; %d pictures not judged while the edges slide" % (
        c["pictures"], c["with"], c["far"], c["judged"], c["wrong"], c["sliding"]), c


def test_hud():
    bad, total, jobs = 0, collections.Counter(), [(n, e) for n in LEVELS for e in EXTRA]
    for (n, e), (trouble, told, c) in each(lambda j: hud_one(*j), jobs):
        bad += bool(trouble); total += c
        print("%s level %d +%d: %s" % ("FAIL" if trouble else "ok  ", n, e, "; ".join(trouble) or told), flush=True)
    if not total["far"]: bad += 1; print("FAIL no picture with counters and a view larger than the console's picture: nothing was tested")
    print("hud: %d plays, %d failed; %d pictures with counters in a corner of a larger view, %d pixels judged, %d wrong" % (len(jobs), bad, total["far"], total["judged"], total["wrong"]))
    return not bad


def test_keep():
    """what "less button delay" needs: wide_keep(), frames of nonsense, wide_put_back() after each picture; all wide pictures and all memory as without"""
    bad = 0
    def one(j):
        return [play(dict(WIDE=j[1], WIDE_CHECK=1, WIDE_KEEP=k, SEED=1, RIGHT=1, LEVEL=j[0], FRAMES=args.frames)) for k in (0, 1)]
    jobs = [(n, e) for n in LEVELS for e in EXTRA]
    for (n, e), runs in each(one, jobs):
        a, b = [[l for l in t.split("\n") if l[:4] in ("ALL ", "MEM ", "PIC ")] for _, t in runs]
        ok = all(s == 0 for s, _ in runs) and len(a) > 1000 and a == b
        bad += not ok
        if not ok: print("FAIL level %d +%d: %d and %d lines, %d differ" % (n, e, len(a), len(b), sum(x != y for x, y in zip(a, b))))
    print("keep: %d plays, %d failed" % (len(jobs), bad))
    return not bad


def early_one(level, extra, fault=0):
    run = lambda **more: play(dict(more, SEED=1, RIGHT=1, LEVEL=level, FRAMES=args.frames, MEMORY=1, PICTURES=1, WIDE_FAULT=fault))
    plain, wide, both = run(WIDE=0, WIDE_TALL=0), run(WIDE=extra), run(WIDE=extra, EARLY=1)
    if any(s != 0 for s, _ in (plain, wide, both)): return ["ended with %s" % [s for s, _ in (plain, wide, both)]], ""
    memory = [lines(t, "MEM") for _, t in (plain, wide, both)]
    later, shown = [({int(l.split()[1]): l.split()[2] for l in lines(t, "PIC")}, {int(l.split()[1]): l.split()[2] for l in lines(t, "WIDE")}) for _, t in (wide, both)]
    same = [n for n in shown[1] if n + 1 in later[0] and shown[0][n] == later[0][n + 1]]
    other = [n for n in same if shown[1][n] != later[1].get(n + 1)]
    trouble = []
    if not (len(memory[0]) > 1000 and memory[0] == memory[1] == memory[2]): trouble.append("memory or sound differ")
    if len(same) < 500: trouble.append("only %d pictures to compare" % len(same))
    if len(other) * 500 > len(same): trouble.append("the sides are not of the same frame as the middle")       # (one of 2067 has been seen: 6 pixels of sea in a gap, none in the middle; the logic moves its lines while the picture is being sent, which the copy leaves out)
    return trouble, "%d blanks, %d of %d pictures ahead of time to compare, %d with other sides%s" % (len(memory[0]), len(same), len(shown[0]), len(other), " (%s)" % other[:4] if other else "")


def test_early():
    bad, jobs = 0, [(n, e) for n in LEVELS for e in EXTRA]
    for (n, e), (trouble, told) in each(lambda j: early_one(*j), jobs):
        bad += bool(trouble)
        print("%s level %d +%d: %s" % ("FAIL" if trouble else "ok  ", n, e, "; ".join(trouble + [told])), flush=True)
    print("early: %d plays, %d failed" % (len(jobs), bad))
    return not bad


def test_sprites():
    bad = dropped = 0
    for seed, level in ((1, 107), (4, 21), (1, 14)):
        env = dict(LEVEL=level, SEED=seed, RIGHT=1, FRAMES=max(args.frames, 3500))
        trouble, told = memory_one("level%d" % level, None, dict(env, ALL_SPRITES=1), EXTRA)
        for e in EXTRA:
            one, all_ = (play(dict(env, WIDE=e, WIDE_CHECK=1, ALL_SPRITES=k))[1] for k in (0, 1))
            dropped += sum(a.split()[2] != b.split()[2] for a, b in zip(lines(one, "PIC"), lines(all_, "PIC")))
            if len(lines(one, "SIDES")) < 1000 or lines(one, "SIDES") != lines(all_, "SIDES"): trouble.append("+%d: the sides depend on the sprite limit" % e)
        bad += bool(trouble)
        print("%s level %d: %s" % ("FAIL" if trouble else "ok  ", level, "; ".join(trouble) or told), flush=True)
    if not dropped: bad += 1
    print("sprites: %d failed, %d pictures show more than with the limit" % (bad, dropped))
    return not bad


def test_files():
    if not args.strict: print("files: NOT RUN, no --strict PROGRAM given"); return False
    folder, bad = os.path.join(OUT, "assets"), 0
    r = subprocess.run([args.strict, "--import", args.rom, folder], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if r.returncode: print("files: the import failed: %s" % r.stdout.decode("utf-8", "replace")); return False
    jobs = [(n, e) for n in LEVELS for e in EXTRA]
    def one(j):
        env = dict(WIDE=j[1], WIDE_TOUR=3, WIDE_CHECK=1, SEED=1, RIGHT=1, LEVEL=j[0], FRAMES=30000)
        return play(env), play(dict(env, ROMWATCH_HELD=1), program=args.strict, rom=folder)
    for (n, e), ((s, a), (t, b)) in each(one, jobs):
        outside = lines(b, "OUTSIDE")
        good = s == t == 0 and not outside and "TOUR" in b and a == b
        bad += not good
        print("%s level %d +%d: %s" % ("ok  " if good else "FAIL", n, e, outside[0] if outside else "%s, %s, %d lines, %s" % (s, t, a.count("\n"), "equal" if a == b else "NOT EQUAL")), flush=True)
    print("files: %d tours, %d failed" % (len(jobs), bad))
    return not bad


def test_states():
    bad = 0
    jobs = [(n, at, e) for n in LEVELS for at in (900, 1300) for e in EXTRA]
    def one(j): return play(dict(WIDE=j[2], WIDE_TRACK=1, STATE_TEST="%d,300" % j[1], SEED=2, RIGHT=1, LEVEL=j[0]))
    for (n, at, e), (status, text) in each(one, jobs):
        ok = status == 0 and "state test: OK over 300" in text
        bad += not ok
        if not ok: print("FAIL level %d, saved at %d, +%d: %s" % (n, at, e, text[-200:]))
    print("states: %d loads, %d failed" % (len(jobs), bad))
    return not bad


def test_rewind():
    env = {k: v for k, v in os.environ.items() if not k.startswith("DKC2")}
    env.update(SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software", DKC2_LOG="1", DKC2_FAST="1", DKC2_NO_DIALOG="1", DKC2_TRACE="1")
    bad = 0
    for level in [n for n in LEVELS if n < 20][:4]:
        seen = {}
        for view in ("4:3", "16:9"):
            folder = os.path.join(OUT, "rewind_%d_%s" % (level, view.replace(":", "_")))
            os.makedirs(folder, exist_ok=True)
            open(folder + "/dkc2.ini", "w").write("wide_view = %s\nwindow_width = 448\nwindow_height = 224\n" % view)
            actions, t = [], 1500
            for held, on in ((3, 60), (100, 200), (250, 10), (40, 60)):
                actions += ["%d:key+R" % t, "%d:key-R" % (t + held)]; t += held + on
            actions.append("%d:quit" % (t + 100))
            r = subprocess.run([WINDOW, "--folder", folder, args.rom], env=dict(env, DKC2_ACTIONS=",".join(actions), DKC2_RANDOM="1", DKC2_LEVEL=str(level)), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=args.timeout)
            text, again, newest, wrong = r.stdout.decode("utf-8", "replace"), 0, 0, 0
            for frame, h in re.findall(r"^CHECK (\d+) (\w+)", text, re.M):
                frame = int(frame)
                if frame < newest or view != "4:3": again += frame < newest; wrong += h not in seen.get(frame, ())       # (a video frame can hold two ends of logic: both count as "what it was")
                seen.setdefault(frame, set()).add(h)
                newest = max(newest, frame)
            ok = r.returncode == 0 and again > 200 and not wrong and "wrong 0" in text
            bad += not ok
            print("%s level %d, %s: %d frames played again, %d others than the first time or than with 4:3" % ("ok  " if ok else "FAIL", level, view, again, wrong), flush=True)
    print("rewind: %d failed" % bad)
    return not bad


def hold_one(level, extra, k, fault=0):
    """The console's upper and lower k lines drawn as the view draws lines beyond an edge (video_wide.c, hold_out()), in a tour of the level"""
    status, text = play(dict(WIDE=extra, WIDE_HOLD=k, WIDE_TOUR=3, SEED=1, RIGHT=1, LEVEL=level, FRAMES=args.hold_frames, WIDE_FAULT=fault))
    m = re.search(r"^HOLD \d+: (\d+) lines .*?, (\d+) pixels, (\d+) differ in (\d+) lines; (\d+) lines not drawn .*?, (\d+) times .*?; (\d+) pictures higher", text, re.M)
    if status != 0 or not m: return ["ended with %s" % status if status else "no HOLD line"], "", collections.Counter()
    c = collections.Counter(dict(zip(("lines", "pixels", "differ", "lines that differ", "lines not drawn", "last line apart", "pictures higher"), map(int, m.groups()))))
    trouble = []
    if c["differ"]: trouble.append("%d of %d pixels differ in %d lines, first: %s" % (c["differ"], c["pixels"], c["lines that differ"], (lines(text, "HELD") or ["?"])[0]))
    # (with 40 lines held out, the mine's mist, 128 lines a wave, has too few lines left to prove that it repeats: its lines are counted as not drawn)
    if c["pictures higher"] and not c["lines"] and not c["lines not drawn"]: trouble.append("the view is higher in %d pictures and no line was compared" % c["pictures higher"])
    return trouble, "%d lines, %d pixels, %d differ; %d lines not drawn, the last line apart %d times; %d pictures higher than the console's" % (
        c["lines"], c["pixels"], c["differ"], c["lines not drawn"], c["last line apart"], c["pictures higher"]), c
def test_hold():
    good = True
    for e in EXTRA:
        for k in (24, 40):
            total = collections.Counter()
            for level, (trouble, told, c) in each(lambda n: hold_one(n, e, k), LEVELS):
                total += c; good &= not trouble
                print("%s level %d +%d, %d lines held: %s" % ("FAIL" if trouble else "ok  ", level, e, k, "; ".join(trouble) or told), flush=True)
            print("hold +%d, above and below +%d, %d lines held out at each edge: %d levels, %d lines drawn as lines beyond an edge, %d pixels, %d differ; %d lines not drawn, the last line apart %d times; %d pictures higher than the console's" % (
                e, args.tall, k, len(LEVELS), total["lines"], total["pixels"], total["differ"], total["lines not drawn"], total["last line apart"], total["pictures higher"]))
    return good


def test_tour():
    good = True
    for e in EXTRA:
        total = collections.Counter()
        never = collections.defaultdict(list)
        for level, (trouble, told, c) in each(lambda n: tour_one(n, e), LEVELS):
            total += c
            good &= not trouble
            short = ", ".join("%s %d" % (k, v) for k, v in c.items() if k.upper() == k or k.startswith("type"))
            print("%s level %d +%d: %s; %s %s" % ("FAIL" if trouble else "ok  ", level, e, told, "; ".join(trouble), short), flush=True)
            for k in c:
                if k.startswith("rows never shown: "): never[k[len("rows never shown: "):]].append(level)
        # 32 rows or more of a backdrop that the console's picture did not show in a level's tour: fine if it shows the whole map in another level of the same kind (then the map repeats
        # downward and the level was only too short to see it), or if the kind is listed with its reason; else the view grows where it may not
        for kind, levels in sorted(never.items()):
            program = int(kind.split()[1])
            if total["whole map shown: " + kind]: print("ok   %s: rows the console's picture does not show in levels %s; it shows the whole map in other levels of this kind" % (kind, levels))
            elif program in ROWS_NEVER_SHOWN: print("ok   %s: rows the console's picture never shows, in levels %s. Allowed: %s" % (kind, levels, ROWS_NEVER_SHOWN[program]))
            else: good = False; print("FAIL %s: in levels %s the view shows 32 rows or more of a backdrop above and below that the console's picture shows in no level of this run" % (kind, levels))
        print("tour +%d, %d levels:" % (e, len(LEVELS)))
        for k, v in sorted(total.items(), key=lambda t: (" type " in " " + t[0], -t[1])): print("   %7d %s" % (v, k))
    return good


def test_sides():
    good = True
    for e in EXTRA:
        total, bad = collections.Counter(), 0
        for level, (trouble, c, layers) in each(lambda n: sides_one(n, e), LEVELS):
            total += c
            good &= not trouble
            print("%s level %d +%d: %d pixels, %d differ, of them %d where the console's picture moves by itself; of them above and below %d, %d differ%s" % ("FAIL" if trouble else "ok  ", level, e, c["compared"], c["differ"], c["restless"], c["beyond"], c["beyond differ"],
                  "".join("; %s: %d of %d in %d of %d, inside the console's picture %d of %d" % (k, q[1], q[0], q[3], q[2], q[5], q[4]) for k, q in sorted(layers.items()) if q[1])), flush=True)
        print("sides +%d, above and below +%d: %d levels, %d pixels compared, %d differ, of them %d where the console's picture moves by itself, %d one step of brightness away; inside the console's picture %d of %d differ; "
              "above and below the console's picture %d pixels compared, %d differ" % (e, args.tall, len(LEVELS), total["compared"], total["differ"], total["restless"], total["one step"], total["own differ"], total["own"], total["beyond"], total["beyond differ"]))
    return good


def test_faults():
    """1 memory, 2 middle, 3 tiles at the sides, 4 no stand-ins, 5 pixels beyond the room, 6 counters not taken along, 7 with less button delay the sides are a frame late, 8 the lantern's cone, 9 counters at their 4:3 places"""
    results = []
    for n, name, level in ((1, "memory changed", 2), (2, "a pixel of the middle", 2), (5, "beyond the room", 125)):      # 125: its room is narrower than the view
        trouble, _ = memory_one("", None, dict(LEVEL=level, SEED=1, RIGHT=1, FRAMES=3000), [43], n)
        results.append((name, bool(trouble), "; ".join(trouble)))
    a, b = ([l for l in play(dict(WIDE=43, WIDE_CHECK=1, WIDE_KEEP=k, SEED=1, RIGHT=1, LEVEL=2, FRAMES=2500))[1].split("\n") if l[:4] == "ALL "] for k in (0, 2))
    results.append(("not put back", a != b, "%d of %d wide pictures differ" % (sum(x != y for x, y in zip(a, b)), len(a))))
    trouble, told = early_one(3, 43, 7)
    results.append(("sides a frame late, with less button delay", bool(trouble), "; ".join(trouble + [told])))
    trouble, told = seams_one("", None, dict(LEVEL=130, SEED=1, RIGHT=1, FRAMES=3500), 43, 8)
    results.append(("an effect that ends at the console's picture", bool(trouble), "; ".join(trouble) or told))
    trouble = [t for n in (2, 125) for t in memory_one("", None, dict(LEVEL=n, SEED=1, RIGHT=1, FRAMES=3000), [43], 0)[0]]
    results.append(("(none planted)", not trouble, "; ".join(trouble) or "nothing noticed, as it should be"))
    _, good, _ = sides_one(3, 43); _, c, _ = sides_one(3, 43, 3)
    results.append(("tiles at the sides", c["differ"] > good["differ"] + 1000, "%d pixels differ, without the fault %d" % (c["differ"], good["differ"])))
    _, _, good = tour_one(3, 43); _, _, c = tour_one(3, 43, 4)
    results.append(("no stand-ins", c["BORN WITHOUT"] > good["BORN WITHOUT"] + 10, "%d without a stand-in, without the fault %d" % (c["BORN WITHOUT"], good["BORN WITHOUT"])))
    a, b = (number("".join(memory_one("level 3", None, dict(LEVEL=3, SEED=1, RIGHT=1, FRAMES=2500), [43], f)[1]), r"middle,") for f in (0, 6))
    results.append(("counters not moved", a > 100 and b == 0, "%d pictures with counters moved, with the fault %d" % (a, b)))
    good, _, _ = hud_one(3, 43); trouble, _, _ = hud_one(3, 43, 9)
    results.append(("counters at their places in the console's picture, as before", bool(trouble) and not good, "; ".join(trouble) or "NOT NOTICED"))
    if args.tall:                           # and above and below
        _, good, _ = sides_one(2, 43); _, c, _ = sides_one(2, 43, 3)
        results.append(("tiles above and below", c["beyond differ"] > good["beyond differ"] + 1000, "%d pixels differ above and below, without the fault %d" % (c["beyond differ"], good["beyond differ"])))
        for name, level, fault in (("lines above and below drawn like the first and last line, where the lines repeat (the honey's waves)", 2, 10),
                                   ("the view grows into the water", 10, 12),
                                   ("lines above drawn with the values of the line one further down than the right one", 2, 13),
                                   ("the same in the mine with mist", 35, 13),
                                   ("every line above the picture drawn with the values of the line one below the right one, in the function that draws the view's own lines", 2, 15),
                                   ("a line above or below drawn as the line below it", 150, 16)):
            good, _, _ = hold_one(level, 43, 24); trouble, _, _ = hold_one(level, 43, 24, fault)
            results.append((name, bool(trouble) and not good, "; ".join(trouble) or "NOT NOTICED"))
        # one level of each kind that grows: a backdrop a row of tiles off above and below
        for level in (2, 11, 36, 35, 45, 159, 150, 10, 143):
            good, _, _ = hold_one(level, 43, 24); trouble, _, _ = hold_one(level, 43, 24, 14)
            results.append(("layers that are not the level's map a row of tiles off above and below, level %d" % level, bool(trouble) and not good, "; ".join(trouble) or "NOT NOTICED"))
        _, _, good = tour_one(5, 43); _, _, c = tour_one(5, 43, 11)
        never = sum(v for k, v in c.items() if k.startswith("rows never shown")), sum(v for k, v in good.items() if k.startswith("rows never shown"))
        results.append(("the view grows up and down where the backdrop does not repeat (the deck)", never[0] >= 32 and not never[1],
                        "%d rows of a backdrop drawn above and below that the console's picture never shows, without the fault %d" % never))
        good, _, _ = hud_one(11, 0); trouble, _, _ = hud_one(11, 0, 9)
        results.append(("counters at their places in the console's picture, in a view that is only taller", bool(trouble) and not good, "; ".join(trouble) or "NOT NOTICED"))
        trouble, _ = memory_one("", None, dict(LEVEL=12, SEED=1, RIGHT=1, FRAMES=3000), [0], 5)
        results.append(("beyond the room, above and below", bool(trouble), "; ".join(trouble) or "NOT NOTICED"))
    for name, ok, told in results: print("%s %s: %s" % ("ok  " if ok else "FAIL", name, told))
    return all(r[1] for r in results)


def test_cost():
    for level in LEVELS if args.levels != "all" else (3, 24, 45, 109):
        for e in [0] + EXTRA:
            best = min((float(re.search(r"mean (\d+)", t)[1]), t[t.index("COST"):].split("\n")[0]) for _, t in (play(dict(WIDE=e, WIDE_COST=1, SEED=1, RIGHT=1, LEVEL=level, WIDE_TOUR=4, FRAMES=4000)) for _ in range(3)))
            print("level %d +%d: %s" % (level, e, best[1]), flush=True)
    return True


TESTS = dict(memory=test_memory, hold=test_hold, seams=test_seams, hud=test_hud, keep=test_keep, early=test_early, sprites=test_sprites, files=test_files, states=test_states, rewind=test_rewind, tour=test_tour, sides=test_sides, faults=test_faults, cost=test_cost)
wrong = [t for t in args.tests if t not in TESTS]
if wrong: sys.exit("no such test: " + ", ".join(wrong))
sys.exit(0 if all([TESTS[t]() for t in args.tests or ("memory", "seams", "hud", "keep", "early", "sprites", "files", "states", "rewind", "tour", "sides", "faults")]) else 1)
