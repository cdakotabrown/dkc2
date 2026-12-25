#!/usr/bin/env python3
"""Which of this game's routines stand in another game, too, only with other addresses? Compares the instructions without their operands (constants are compared).
  tools/samecode.py <folder of the other project> [--min 10] [-l]      both need their listing src/ (make disasm); -l lists the pairs
A routine = the instructions from a label that is called or named to the next one, in the order of the ROM. Pairs that occur more than once on either side are left out.
What it says: the instructions are the same. Not: that the addresses mean the same. Names and C taken over by it are checked like new ones."""
import json, os, re, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import game
from disasm import cpu_addr

def names(root):
    out = {}
    d = os.path.join(root, "cfg/labels.d")
    for f in sorted(os.listdir(d)) if os.path.isdir(d) else []:
        for l in open(os.path.join(d, f)):
            w = l.split(";")[0].split("#")[0].split()
            if len(w) >= 2: out[int(w[0], 16) & 0x3FFFFF] = (w[1], f[:-4])
    return out

def routines(root):
    pat = re.compile(r";\s([0-9A-F]{6})(?:\s|$)")
    starts, order = set(), []
    src = os.path.join(root, "src")
    for f in sorted(os.listdir(src)):
        if not re.match(r"bank\w\w\.s$", f): continue
        pending = False
        for line in open(os.path.join(src, f)):
            if re.match(r"\w+:", line): pending = pending or not line.startswith(("loc_", "tbl_")); continue
            m = pat.search(line)
            t = line.split(";")[0].strip()
            if not m or not t: continue
            if t.startswith("."): order.append((None, None)); pending = False; continue
            a = int(m.group(1), 16) & 0x3FFFFF
            if pending: starts.add(a)
            pending = False
            op = t.split()[0]; arg = t[len(op):].strip()
            keep = arg if arg.startswith("#$") else re.sub(r"[A-Za-z_.$][\w.$+]*", "x", re.sub(r"\.loword\([^)]*\)", "x", arg))
            order.append((a, op + " " + keep))
    out, cur, at = [], [], None
    for a, t in order + [(None, None)]:
        if a is None or a in starts:
            if at is not None and cur: out.append((at, tuple(cur)))
            cur, at = [], a
        if a is not None: cur.append(t)
    return out

if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if not a.startswith("-")]
    if not args: sys.exit(__doc__)
    least = int(sys.argv[sys.argv.index("--min") + 1]) if "--min" in sys.argv else 10
    other = os.path.abspath(os.path.expanduser(args[0]))
    mine, theirs = routines(game.ROOT), routines(other)
    def index(r):
        d = {}
        for a, t in r:
            if len(t) >= least: d.setdefault(t, []).append(a)
        return d
    a, b, n = index(mine), index(theirs), names(game.ROOT)
    pairs = [(a[t][0], b[t][0], len(t)) for t in a if t in b and len(a[t]) == len(b[t]) == 1]
    long_mine = sum(len(t) >= least for _, t in mine); long_theirs = sum(len(t) >= least for _, t in theirs)
    areas = {}
    for x, y, k in sorted(pairs):
        nm, ar = n.get(x, ("", "no name"))
        c = areas.setdefault(ar, [0, 0]); c[0] += 1; c[1] += k
        if "-l" in sys.argv: print("%06X %06X %4d %-10s %s" % (cpu_addr(x), cpu_addr(y), k, ar, nm))
    print("samecode: %d of our %d routines with %d instructions or more stand in %s (%d such routines), %d instructions" % (len(pairs), long_mine, least, os.path.basename(other), long_theirs, sum(p[2] for p in pairs)))
    print("  by area: " + ", ".join("%s %d (%d instructions)" % (k, *v) for k, v in sorted(areas.items(), key=lambda z: -z[1][1])))
