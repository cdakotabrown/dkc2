#!/usr/bin/env python3
"""How much of the original's code has readable C?   tools/gaps.py [n]   (n: so many of the largest pieces, default 45)

An instruction counts as "in C" when it can be reached from the entry of a routine with a NATIVE line: along branches and jumps, through the jump
tables the disassembly knows, into the routines it calls (jsr, jsl, jsr (table,x)), the table behind a call of a dispatcher (cfg/dispatchers.txt),
a return address pushed by `pea`, and the jumps of cfg/gaps.txt. A call is NOT followed into a routine that some C file names without having a
NATIVE line for it: that one is run as the original's (original(0x...), far(...)), so it is missing. Code that is C inside another function and
can have no entry (cfg/gaps.txt, `inside`) is counted apart and stays in "not in C"."""
import collections, glob, json, os, re, sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
rom = open("baserom/game.sfc", "rb").read()
d = json.load(open("build/disasm.json"))
I = {a: (l, m, x, s) for a, l, m, x, s in d["insns"]}
src = "".join(open(f).read() for f in sorted(glob.glob("c/*.c") + glob.glob("c/*.h")) if not f.endswith("native_table.c"))
nat = set(int(m, 16) & 0x3FFFFF for m in re.findall(r"^NATIVE\(0x([0-9A-Fa-f]+)", src, re.M))
orig = set(int(m, 16) & 0x3FFFFF for m in re.findall(r"0x([89A-Fa-f][0-9A-Fa-f]{5})\b", src)) - nat      # named by the C, no NATIVE: may be run as the original's
tab = {}
for at, (jump, targets) in d["tables"].items(): tab.setdefault(jump & 0x3FFFFF, []).extend(x & 0x3FFFFF for x in targets)
word = lambda a: rom[a] | rom[a + 1] << 8
disp, back = set(), {}
for l in open("cfg/dispatchers.txt"):
    f = l.split("#")[0].split(";")[0].split()
    if f: disp.add(int(f[0], 16) & 0x3FFFFF)
back[0x35E0A1] = 6                  # this one returns, behind six bytes of data (cfg/dispatchers.txt)
more, inside = {}, []
if os.path.exists("cfg/gaps.txt"):
    for l in open("cfg/gaps.txt"):
        f = l.split("#")[0].split(";")[0].split()
        if not f: continue
        at = int(f[1], 16) & 0x3FFFFF
        if f[0] == "jump": more.setdefault(at, []).extend(int(x, 16) & 0x3FFFFF for x in f[2:])
        elif f[0] == "table": more.setdefault(at, []).extend((at & ~0xFFFF) | word((int(f[2], 16) & 0x3FFFFF) + 2 * i) for i in range(int(f[3])))
        elif f[0] == "inside": inside.append((at, int(f[2], 16) & 0x3FFFFF, f[3], l.split(";", 1)[1].strip() if ";" in l else ""))
        else: sys.exit("gaps.py: cfg/gaps.txt: " + l.strip())

def behind(a):
    """the words between a call of a dispatcher and the next instruction: its table, where the disassembly does not have it"""
    out, p = [], a + 3
    while p not in I and p < (a | 0xFFFF) and p - a < 0x200:
        t = (a & ~0xFFFF) | word(p)
        if t in I: out.append(t)
        p += 2
    return out

def nexts(a):
    l = I[a][0]; op = rom[a]; n = a + l; bank = a & ~0xFFFF; w = word(a + 1)
    rel8 = bank | ((n + (rom[a + 1] ^ 0x80) - 0x80) & 0xFFFF)
    extra = more.get(a, [])
    if op in (0x7C, 0x6C, 0xDC): return tab.get(a, []) + extra                 # jmp (table,x), jmp (pointer)
    into = [bank | w] if op == 0x20 and (bank | w) not in orig else []
    if op == 0x20 and (bank | w) in back: return [n + back[bank | w]] + into + extra
    if op == 0x20 and (bank | w) in disp: return (tab.get(a) or behind(a)) + into + extra
    if op == 0xFC: return [n] + tab.get(a, []) + extra
    if op == 0x20: return [n] + into + extra
    if op == 0x22:
        t = (w | rom[a + 3] << 16) & 0x3FFFFF
        return [n] + ([t] if t not in orig else []) + extra
    if op == 0xF4 and (bank | ((w + 1) & 0xFFFF)) in I and (rom[a - 1] == 0x4B or rom[n] in (0x6C, 0x7C, 0x4C)):
        return [n, bank | ((w + 1) & 0xFFFF)]                                  # (phk,) pea, jump: a return address made by hand
    if op in (0x60, 0x6B, 0x40, 0xDB, 0x00): return extra
    if op == 0x4C: return [bank | w] + extra
    if op == 0x5C: return [(w | rom[a + 3] << 16) & 0x3FFFFF] + extra
    if op == 0x80: return [rel8]
    if op == 0x82: return [bank | ((n + ((w ^ 0x8000) - 0x8000)) & 0xFFFF)]
    if op in (0x10, 0x30, 0x50, 0x70, 0x90, 0xB0, 0xD0, 0xF0): return [n, rel8]
    return [n] + extra

seen = set(); st = [a for a in nat if a in I]
while st:
    a = st.pop()
    if a in seen or a not in I: continue
    seen.add(a); st += nexts(a)
rest = sorted(set(I) - seen)
bank = lambda a: (a >> 16) | 0x80
by = collections.Counter(map(bank, rest)); al = collections.Counter(map(bank, I)); never = collections.Counter(bank(a) for a in rest if I[a][3] == 1)
print("NATIVE", len(nat), "missing in the code map", len([a for a in nat if a not in I]))
print("in C %d of %d instructions" % (len(seen), len(I)))
print("not in C %d" % len(rest))
for b in sorted(al, key=lambda b: -by[b]):
    if by[b]: print("$%02X: %6d of %6d not in C (%d never seen running)" % (b, by[b], al[b], never[b]))
n_inside = 0
for lo, hi, f, why in inside:
    k = [a for a in rest if lo <= a <= hi]; n_inside += len(k)
    print("C inside c/%s, no entry: $%06X to $%06X, %d of the instructions above (%s)" % (f, lo | 0x800000, hi | 0x800000, len(k), why))
print("without those: %d not in C" % (len(rest) - n_inside))
runs = []
for a in rest:
    if runs and a - runs[-1][1] <= 16 and a >> 16 == runs[-1][0] >> 16: runs[-1][1] = a; runs[-1][2] += 1
    else: runs.append([a, a, 1])
print("largest pieces")
for r in sorted(runs, key=lambda r: -r[2])[:int(sys.argv[1]) if len(sys.argv) > 1 else 45]: print("$%06X-$%06X %5d" % (r[0] | 0x800000, r[1] | 0x800000, r[2]))
