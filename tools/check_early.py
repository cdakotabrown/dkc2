#!/usr/bin/env python3
"""Less button delay (pc/src/early.c) against the same play without it: the game must not notice, and each picture must be the one the console
shows next.

  tools/check_early.py same  [--levels 3,7,new|kinds|all] [--seeds 1-2] [--frames 3000] [--replays 'build/lockstep/shop*.replay'] [--jobs 2] [--lines]
  tools/check_early.py press [--levels ...] [--replays ...] [--at 1700,1901]
  tools/check_early.py cost  [--levels ...]

same   three plays with the same buttons: without, with, and with a copy that goes on into the coming frame with the buttons held so far
       (EARLY=2, main.c). At every vertical blank:
         memory   the whole machine as in a saved state, sound CPU and chip included, and the sound made since the last one: must be equal
         picture  what is shown must be what the play without shows one blank later. If it is not, it is counted under its reason:
           "sending"  the coming frame's logic changes the picture while it is sent: EARLY=2 has the console's picture. The option leaves that out
           "buttons"  EARLY=2 has another one too, and the buttons did change in this very blank
           "sound"    EARLY=2 has another one too, because its logic waited in vain for the sound CPU, which does not answer a copy: no proof, only the reason
           "kept"     no copy could be made (one DMA from line 224 into the blank): the picture stays
           "WRONG"    none of these: the test fails
         Whatever the reason, the picture must look like the console's: in each of 16 x 14 blocks the mean brightness (0-255) must be within 16 of
         the console's next picture or of its present one (then the change comes when the console shows it, too); under "buttons" also of what
         EARLY=2 has, which is the console's next one had the button not been pressed. A copy that stopped too soon once showed "Game Over" black.
         old = the console did have a new picture where ours stayed; lag = blanks at which the frame's logic was not over, short ones, with the right picture
press  a button goes down at a certain reading of the pads: in which picture after it is the first difference (4 lines or more) to a play where it does not?
       It must be one picture sooner than without (or the first one, when the console shows it in the picture being sent). One exception, which is
       printed: Start in a level. The pause stops the frame's logic (or lets it go on), and what the console shows first is only that the lines
       which the logic rewrites while the picture is being sent (the sea of the decks) stand still or move again. A picture made ahead never has
       those lines rewritten (docs/frontend.md), so there is nothing to bring forward. If the console's first difference lies in lines measured
       as such in these very plays (all but 3 at most), the first difference in the other lines is what must be one picture sooner.
cost   processor time for each picture, without and with."""
import argparse, glob, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KINDS = [0, 1, 2, 3, 4, 7, 8, 9, 10, 11, 14, 16, 20, 21, 23, 24, 25, 27, 35, 36, 40, 45, 97, 98, 107, 108, 110, 128, 145, 159]       # one level for each upload program (docs/scene.md)
LEVELS = list(range(48)) + list(range(96, 100)) + list(range(104, 196))
ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
ap.add_argument("what", choices=["same", "press", "cost"])
ap.add_argument("--exe", default=os.path.join(HERE, "build/pc/dkc2_headless"))
ap.add_argument("--rom", default=os.path.join(HERE, "baserom/game.sfc"))
ap.add_argument("--levels", default="kinds")
ap.add_argument("--seeds", default="1")
ap.add_argument("--frames", type=int, default=3000)
ap.add_argument("--replays", default="")
ap.add_argument("--at", default="1700,1901,2102")
ap.add_argument("--buttons", default="8000,0100,0200,0080,4000,1000")
ap.add_argument("--jobs", type=int, default=2)
ap.add_argument("--timeout", type=int, default=900)
ap.add_argument("--lines", action="store_true", help="same: where in the picture the differences are")
args = ap.parse_args()


def numbers(s):
    if s == "kinds": return KINDS
    if s == "all": return LEVELS
    return [n for p in s.split(",") if p and p != "new" for n in (range(int(p.split("-")[0]), int(p.split("-")[1]) + 1) if "-" in p else [int(p)])]


def play(plan, **env):
    e = {k: v for k, v in os.environ.items() if k not in ("EARLY", "MEMORY", "PICTURES", "PRESS", "QUIET")}
    e.update({k: str(v) for k, v in {**plan["env"], **env}.items()})
    p = subprocess.run([args.exe, args.rom] + plan["replay"], capture_output=True, text=True, timeout=args.timeout, env=e)
    if p.returncode: raise RuntimeError("status %d: %s" % (p.returncode, p.stderr[-300:]))
    return p.stdout


def plans():
    out = []
    for f in sorted(x for g in args.replays.split(",") if g for x in glob.glob(g)):
        out.append(dict(name=os.path.basename(f)[:-7], replay=[f], env=dict(FRAMES=args.frames, STILL=1)))
    if "new" in args.levels.split(","):                 # title, file menu, players, story, map of the island: random buttons without a level
        for s in numbers(args.seeds): out.append(dict(name="new game seed %d" % s, replay=[], env=dict(FRAMES=args.frames, SEED=s)))
    if args.levels != "none":
        for l in numbers(args.levels):
            for s in numbers(args.seeds): out.append(dict(name="level %d seed %d" % (l, s), replay=[], env=dict(dict(RIGHT=1) if s % 2 else {}, FRAMES=args.frames, LEVEL=l, SEED=s)))      # odd seeds lean to the right, get further and die sooner
    return out


def spans(lines):
    out = []
    for y in sorted(lines):
        if out and out[-1][1] == y - 1: out[-1][1] = y
        else: out.append([y, y])
    return " ".join("%d-%d" % (a + 1, b + 1) for a, b in out[:6])


def same(plan):
    def read(early):
        text = play(plan, PICTURES=2 if args.lines else 1, MEMORY=1, EARLY=early) if early else play(plan, PICTURES=2 if args.lines else 1, MEMORY=1)
        pics, mem, pads, late, vain = [], [], {}, set(), set()
        stay.append(text.count("INLEVEL "))
        for l in text.split("\n"):
            if l.startswith("PIC "): pics.append(l.split()[1:])
            elif l.startswith("MEM "): mem.append(l)
            elif l.startswith("BUTTONS "): pads[l.split()[1]] = l.split()[2]
            elif l.startswith("LATE "): late.add(l.split()[1])
            elif l.startswith("NOANSWER "): vain.add(l.split()[1])
        return pics, mem, pads, late, vain
    stay = []                                        # blanks spent in the level itself
    usual, mem, pads, late, _ = read(0)
    inside = stay[0]
    early, mem1, *_ = read(1)
    going, mem2, *_, vain = read(2)
    n = len(usual) - 1
    differ = sum(a != b for a, b in zip(mem, mem1)) + abs(len(mem) - len(mem1))
    differ2 = sum(a != b for a, b in zip(mem, mem2)) + abs(len(mem) - len(mem2))
    count = dict(next=0, sending=0, buttons=0, sound=0, kept=0, WRONG=0)
    worst, looks, strange = 0, {}, []
    lagged = 0                                       # the logic was not over, in the middle of play: a blank or two between others
    lost, going_wrong, first, lines = 0, 0, {}, set()
    moved = 0
    for i in range(n):
        want = usual[i + 1][1]
        lagged += usual[i][0] in late and i > 2 and not (usual[i - 1][0] in late and usual[i - 2][0] in late) and early[i][1] == want
        moved += want != usual[i][1]
        going_wrong += going[i][1] not in (want, "same")
        if early[i][1] == "same":
            what = "kept"
            lost += want != usual[i][1]
        elif early[i][1] == want: what = "next"
        elif going[i][1] == want: what = "sending"
        elif usual[i][0] in vain: what = "sound"
        elif usual[i][0] in pads: what = "buttons"
        else: what = "WRONG"
        if what in ("sending", "buttons", "WRONG"):
            first.setdefault(what, usual[i][0])
            if args.lines: lines |= {y for y in range(224) if early[i][3][4 * y:4 * y + 4] != usual[i + 1][3][4 * y:4 * y + 4]}
        if what in ("sending", "buttons", "sound"):      # whatever the reason, it must look like the console's
            others = [usual[i + 1], usual[i]] + [going[i]] * (what == "buttons" and going[i][1] != "same")
            blocks = [[abs(x - y) for y in ys] for x, *ys in zip(*(bytes.fromhex(p[2]) for p in [early[i]] + others))]
            worst = max(worst, max(map(min, blocks)))
            if any(min(b) > 16 for b in blocks): looks[what] = looks.get(what, 0) + 1; strange.append(usual[i][0])
        count[what] += 1
    enough = n >= 200 and len(mem) == len(usual) == len(early) == len(going) and moved > 20
    changes, sets = sum(int(f) > 1400 for f in pads), len({b for f, b in pads.items() if int(f) > 1400})      # a level runs from about blank 1400 on
    enough = enough and (plan["replay"] or (changes >= (n - 1400) / 60 and sets >= 10 and (inside >= 250 or "level" not in plan["name"])))      # the buttons must not stand still: docs/TRAPS.md, 2026-12-24
    ok = enough and not differ and not differ2 and not count["WRONG"] and not looks
    text = "%-18s %d blanks (%d in the level), buttons changed %d times, %d sets: memory and sound %s; pictures %d (%d new): next %d, sending %d, buttons %d, sound %d, kept %d (%d of them old), WRONG %d%s; %d lag; going on: %d other%s" % (
        plan["name"], len(mem), inside, changes, sets, "equal" if not differ | differ2 else "DIFFER in %d, %d" % (differ, differ2), n, moved, count["next"], count["sending"], count["buttons"], count["sound"], count["kept"], lost, count["WRONG"],
        " " + str(first) if first else "", lagged, going_wrong, "; lines " + spans(lines) if lines else "")
    text += "; brightness of a block other by up to %d of 255" % worst
    if looks: text += "; LOOKS DIFFERENT %s at %s" % (looks, " ".join(strange[:8]))
    if not enough: text += " TOO LITTLE"
    return ok, text, dict(count, blanks=len(mem), inside=inside, changes=changes, old=lost, going=going_wrong, differ=differ + differ2, new=moved, lag=lagged)


WHERE = {"B681": "logos", "93B8": "start", "B461": "title", "A86C": "file menu", "99C3": "players", "8CE9": "island map", "8CED": "falling", "8CF1": "world map"}      # FrameRoutine, docs/kernel.md
def press(plan):
    def shown(at, buttons, early):
        text = play(plan, QUIET=at - 60, PRESS="%d:%s" % (at, buttons), PICTURES=2, FRAMES=args.frames, **(dict(EARLY=1) if early else {}))
        k = text.find("PRESSED ")
        if k < 0: return None
        pics = []
        for l in re.findall(r"^PIC \d+ (.*)", text, re.M): pics.append(pics[-1] if l == "same" else l.split()[2])
        return text[:k].count("PIC "), pics, WHERE.get(text[k:].split("\n")[0].split()[2], "playing")
    # fewer than 4 lines are no effect of the button: on the console single lines of the sea depend on how long the logic took (level 3)
    def lines(a, b): return sum(a[i:i + 4] != b[i:i + 4] for i in range(0, 896, 4))
    def rows(a, b): return {i // 4 for i in range(0, 896, 4) if a[i:i + 4] != b[i:i + 4]}
    def sent(plain, early):
        """the lines that the coming frame's logic rewrites while the picture is sent, measured in a pair of plays with the same buttons: where the
        picture made ahead differs from the console's next one and from its present one, too (docs/frontend.md, "sending")"""
        (n0, p0), (n1, p1), found = plain[:2], early[:2], set()
        for i in range(min(23, len(p0) - n0 - 1, len(p1) - n1)): found |= rows(p1[n1 + i], p0[n0 + i + 1]) & rows(p1[n1 + i], p0[n0 + i])
        return found
    def good(seen): return not (seen[0] and seen[1] != max(seen[0] - 1, 1)) and not (not seen[0] and 0 < seen[1] < 23)
    out, ok, total = [], True, {}
    for at in numbers(args.at):
        plain = [shown(at, "0", early) for early in (0, 1)]
        if None in plain: out.append("%d: not that many readings" % at); continue
        for b in args.buttons.split(","):
            seen, pairs, pressed = [], [], []
            for early in (0, 1):
                (n, p, where), (m, q, _) = plain[early], shown(at, b, early)
                if n != m or p[:n] != q[:n]: raise RuntimeError("differs before the press")
                pairs.append(list(zip(p[n:n + 23], q[n:n + 23]))); pressed.append((m, q))
                seen.append(next((i + 1 for i, (x, y) in enumerate(pairs[-1]) if lines(x, y) >= 4), 0))
            word = "%s->%s" % tuple(x or "-" for x in seen)
            # 1: the console shows it in the very picture that is being sent. The first picture after the press is as soon as it goes
            if not good(seen):
                # The exception (Start in a level: the pause stops the frame's logic, or lets it go on). What the console shows first is then only
                # that the lines which the logic rewrites WHILE the picture is sent (the sea of the decks) stand still, or move again. A picture
                # made ahead never has those lines rewritten (docs/frontend.md, the table of exceptions), so there is nothing to bring forward.
                # Evidence asked for: all but 3 of the lines of the console's first difference are lines measured as such in these very plays
                # (without and with the press). Then the first difference outside them is what must come one picture sooner.
                # Printed, with the number of lines left out.
                k = seen[0]
                first = rows(*pairs[0][k - 1]) if k else set()
                late = sent(plain[0], plain[1]) | sent(pressed[0], pressed[1])
                rest = [next((i + 1 for i, (x, y) in enumerate(pp) if len(rows(x, y) - late) >= 4), 0) for pp in pairs]
                if k and len(first - late) < 4 and rest[0] > k and good(rest):
                    word += " in %d of the %d lines rewritten while the picture is sent, elsewhere %s->%s" % (len(first & late), len(late), rest[0], rest[1] or "-")
                else: ok = False
            key = word.split(" in ")[0] + (" (lines rewritten while sent)" if " in " in word else "")
            total[key] = total.get(key, 0) + 1
            out.append("%d %s:%s %s" % (at, where, b, word))
    return ok, "%-18s %s" % (plan["name"], "  ".join(out)), total


def cost(plan):
    """each way three times, in turns; the quickest counts, since other programs can only make it slower"""
    best, words = {}, []
    for early in (0, 1, 2) * 3:
        m = re.search(r"COST (\d+) blanks: mean (\d+), median (\d+), 99 % below (\d+), most (\d+)", play(plan, COST=1, **(dict(EARLY=early) if early else {})))
        t = tuple(int(x) for x in m.groups()[1:])
        best[early] = min(best.get(early, t), t)
    for early, name in enumerate(("without", "with", "going on")): words.append("%s: mean %d, median %d, 99 %% below %d, most %d" % ((name,) + best[early]))
    return True, "%-18s microseconds a picture; %s" % (plan["name"], "; ".join(words)), {}


work = {"same": same, "press": press, "cost": cost}[args.what]


def one(plan):
    try: return work(plan)
    except (RuntimeError, subprocess.TimeoutExpired) as e: return False, "%-18s BROKEN: %s" % (plan["name"], str(e)[:300]), {}


total, bad, n = {}, 0, 0
with ThreadPoolExecutor(args.jobs) as pool:
    for ok, text, numbers_ in pool.map(one, plans()):
        n += 1; bad += not ok
        print("ok    " if ok else "FAILED", text, flush=True)
        for k, v in numbers_.items(): total[k] = total.get(k, 0) + v
print("together:", ", ".join("%s %d" % x for x in total.items()))
print("%d of %d runs ok" % (n - bad, n))
sys.exit(bad != 0 or n == 0)
