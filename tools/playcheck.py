#!/usr/bin/env python3
"""Whole play with the readable C in place (NATIVE=1) against the same play by the original's code (NATIVE=0): same input, no console timing.
Every 10th logic frame a fingerprint of all of WRAM, VRAM, CGRAM, OAM and SRAM must be equal (HASH_EVERY).

  tools/playcheck.py [--exe build/pc/dkc2_headless] [--only area] [--levels spread|all|3,10] [--seeds 1] [--frames 4000] [--jobs 3]

Registers and flags that the C does not name as results are filled with random values after each call (NATIVE_POISON), so that a forgotten result shows.
Input and length count the waits for a frame (`wai`), so both plays must have the same number of fingerprints. A level that was asked for and never ran a frame ($808819) is a FAIL: until
2026-12-24 01:20 the pads froze in the file menu and no play got further than that; results from before are worth nothing for levels.
Not compared: $2C/$2D, the count of NMIs, which differs with the length of loads (evidence: docs/kernel.md), and the stack page below what is in use is the only memory where C and original may differ ($0100-$01FF is left out: the C pushes no return
addresses, and nothing reads them again; tools/ccheck.py compares the stack pointer after each call)."""
import argparse, os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
from cover import LEVELS
from ccheck import SPREAD, only


def main():
    ap = argparse.ArgumentParser(formatter_class=argparse.RawDescriptionHelpFormatter, description=__doc__)
    ap.add_argument("--exe", default="build/pc/dkc2_headless"); ap.add_argument("--only"); ap.add_argument("--levels", default="spread"); ap.add_argument("--seeds", default="1")
    ap.add_argument("--frames", type=int, default=4000); ap.add_argument("--jobs", type=int, default=3)
    a = ap.parse_args()
    lo, _, hi = a.seeds.partition("-")
    levels = LEVELS if a.levels == "all" else SPREAD if a.levels == "spread" else [int(x) for x in a.levels.split(",") if x]
    jobs = [("attract", dict(FRAMES="9000"))] + [("level %d seed %d" % (l, s), dict(FRAMES=str(a.frames), LEVEL=str(l), SEED=str(s), RIGHT="1")) for s in range(int(lo), int(hi or lo) + 1) for l in levels]

    def one(j):
        out = []
        for native in "01":
            env = dict(os.environ, HASH_EVERY="10", NATIVE=native, NATIVE_POISON="1", **j[1])
            if a.only: env["NATIVE_ONLY"] = only(a.only)
            try: p = subprocess.run([os.path.join(game.ROOT, a.exe), "--enhanced", os.path.join(game.DIR, game.ROM)], env=env, capture_output=True, text=True, timeout=100)
            except subprocess.TimeoutExpired: return j[0], 0, "time limit (NATIVE=%s)" % native, 0
            if p.returncode: return j[0], 0, "NATIVE=%s: exit %d %s" % (native, p.returncode, p.stderr.strip()[-300:]), 0
            out.append([l for l in p.stdout.splitlines() if l.startswith("LS ")])
            reached = "LEVEL FRAMES" in p.stdout
            if native == "1": calls = sum(int(l.split()[5]) for l in p.stdout.splitlines() if l.startswith("NATIVE "))
        for x, y in zip(*out):
            if x != y: return j[0], int(x.split()[1]), "first difference at logic frame %s: %s | %s" % (x.split()[1], x, y), calls
        o, c = len(out[0]), len(out[1])
        if c != o: return j[0], 0, "%d fingerprints without the C, %d with it" % (o, c), calls
        if not reached: return j[0], 0, "was in the level for fewer than 60 frames", calls
        return j[0], o, "", calls
    bad = total = c = 0
    with ThreadPoolExecutor(a.jobs) as ex:
        for name, n, err, calls in ex.map(one, jobs):
            c += calls
            if err: bad += 1; print("FAIL %s: %s" % (name, err))
            else: total += n
    print("%d of %d plays identical, %d fingerprints, %d calls of C" % (len(jobs) - bad, len(jobs), total, c))
    sys.exit(bad != 0 or c == 0)


if __name__ == "__main__":
    main()
