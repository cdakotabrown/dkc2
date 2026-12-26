#!/usr/bin/env python3
# after tools/coverage.py of https://github.com/cdakotabrown/umihara-kawase, commit b417c6f (MIT, licences/umihara-kawase.txt): the idea and the form of the document;
# what is read (the results of tools/check_all.py) is this project's
"""Writes docs/coverage.md: what each routine of the original was compared with, from the last runs of tools/check_all.py.

usage: tools/coverage.py [--from build/check_all,build/check_all_long] [--out docs/coverage.md] [--small 8]

It reads, for each list that was run (results.json in its folder): every check with its result; the output of the ccheck checks (one line for each routine with
readable C: calls compared, calls with invented values, differences); and the lists of the original's instructions that ran inside those comparisons
(<folder>/cover/<check>/*.map, one byte for each byte of the ROM, written by pc/src/native.c). An instruction counts only if it ran in a play in which no
comparison showed a difference and which came to its end: a play with a difference is left out altogether.
A routine's result is the best one that any of these runs of tools/ccheck.py printed for it, with the run it is from (its command, seeds and date, as the run itself
printed them): PASS, FORCED, WEAK, NODATA as tools/ccheck.py --help explains them; FAIL if ANY run showed a difference, whatever the others said; "no run found" if no
run that was read has a line for it. Nothing is taken from a document or from an older result: a run that is not in the folders given does not exist here.
Lines never run: the lines of the routine's own C function (and of its NATIVE line) that no comparison of these runs executed, counted by gcov in the program
<pcb>/cov/dkc2_headless (tools/ccov.py build <pcb>), which tools/check_all.py uses for its ccheck checks when it is there; lines of ASSUME are not counted, as in
tools/ccov.py. Without that program: "no run found".
The code without readable C comes from tools/gaps.py; a reason is given where a line of docs/*.md names an address in that piece and says why.
The document holds addresses, names and numbers: nothing of the original's code. Never edit it by hand."""
import argparse, collections, fnmatch, glob, json, os, re, subprocess, sys, time
RANK = {"FAIL": 5, "PASS": 4, "FORCED": 3, "WEAK": 2, "NODATA": 1}

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(HERE, "tools"))
ROUTINE = re.compile(r"^(PASS|FAIL|FORCED|WEAK|NODATA)\s+(\S+) \$(\w+) (\w+): (\d+) calls, (\d+) compared, (\d+) changed something, (\d+) with invented values \((\d+) impossible\), "
                     r"(\d+) differences, (\d+) forced( NOCHECK)? \| (\d+) of (\d+) instructions", re.M)
REASON = re.compile(r"not in C|no caller|dead code|never (called|run|returns?|seen)|cannot be C|waits? for|`wai`|drops? (its|the|their) |no call\b|unused|not translated|stands in no|is not C|empty", re.I)
ADDRESS = re.compile(r"\$([89AB][0-9A-F]{5})(?:\s*-\s*\$([89AB][0-9A-F]{5}))?")


def owners():
    """file of C (without .c) -> area, by cfg/owners.txt; the first area that is a part of the game (docs/PORT.md) wins"""
    areas = collections.OrderedDict()
    for line in open(os.path.join(HERE, "cfg/owners.txt")):
        f = line.split("#")[0].split()
        if f and f[0] not in ("all", "objboth", "rest1", "rest2", "leadtest", "videobus", "lead"): areas.setdefault(f[0], []).extend(p for p in f[1:] if p.startswith("c/") and p.endswith(".c"))
    def area(file):
        return next((a for a, pats in areas.items() if any(fnmatch.fnmatch("c/%s.c" % file, p) for p in pats)), "?")
    return area


def read_lists(folders):
    lists = []
    for folder in folders:
        path = os.path.join(HERE, folder, "results.json")
        if os.path.exists(path):
            d = json.load(open(path)); d["folder"] = folder; lists.append(d)
    return lists


def docs_index():
    """lines of the documents that name an address and give a reason -> [(first, last, 'file.md:line', sentence)]"""
    found = []
    for path in sorted(glob.glob(os.path.join(HERE, "docs/*.md"))):
        name = os.path.basename(path)
        if name in ("coverage.md", "TRAPS.md", "PORT.md", "DECISIONS.md"): continue
        for n, line in enumerate(open(path), 1):
            for sentence in re.split(r"(?<=[.;])\s+", line):
                if not REASON.search(sentence): continue
                for m in ADDRESS.finditer(sentence):
                    a = int(m[1], 16); b = int(m[2], 16) if m[2] else a
                    found.append((a, b, "%s:%d" % (name, n), re.sub(r"\s+", " ", sentence.strip().replace("|", "/"))[:170]))
    return found


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--from", dest="folders", default="build/check_all,build/check_all_long"); ap.add_argument("--out", default="docs/coverage.md")
    ap.add_argument("--small", type=int, default=8, help="pieces without C of fewer instructions are only counted")
    ap.add_argument("--missing", action="append", default=[], help="a line for the head of the document: a run that is owed and not in the folders given (may be repeated)")
    a = ap.parse_args()
    lists, history = [], []
    for l in read_lists(a.folders.split(",")):                      # after a new build old results are history: only runs of the program as it is now count
        program = os.path.join(HERE, l["pcb"], "dkc2_headless")
        began = time.mktime(time.strptime(l["began"], "%Y-%m-%d %H:%M")) + 60
        if not os.path.exists(program): history.append("%s list of %s (%s): its program %s is gone" % (l["list"], l["ended"], l["folder"], l["pcb"]))
        elif os.path.getmtime(program) > began: history.append("%s list of %s (%s): the program %s was built again after it began" % (l["list"], l["ended"], l["folder"], l["pcb"]))
        else: lists.append(l)
    lists.sort(key=lambda l: l["began"])                             # the newest run says which program counts, whatever the order of the folders
    # Lists of another program than the newest list's: their checks are shown in the table of the checks, with their program, but nothing of them is counted for
    # the routines, instructions and lines below (another program may hold other C). Before 2026-12-25 they were dropped altogether.
    others = []
    for l in list(lists):
        if l["pcb"] != lists[-1]["pcb"]:
            lists.remove(l); others.append(l)
            history.append("%s list of %s (%s): of another program (%s) than the last list (%s): shown in \"The checks\" only, not counted below" % (l["list"], l["ended"], l["folder"], l["pcb"], lists[-1]["pcb"]))
    if not lists: sys.exit("coverage.py: no results.json of the programs as they are now in %s: run tools/check_all.py first%s" % (a.folders, "".join("\n  not read: " + h for h in history)))
    import check_all
    from ccheck import Extent
    pcb = lists[-1]["pcb"]
    src = os.path.join(HERE, pcb, "s/c")
    if not os.path.isdir(src): sys.exit("coverage.py: no %s/s/c: the C the checked program was built from" % pcb)
    area_of = owners()

    # every routine with readable C, from the C the program was built from
    routines = {}
    for path in sorted(glob.glob(os.path.join(src, "*.c"))):
        for m in re.finditer(r"^NATIVE\(0x([0-9A-Fa-f]{6}),\s*(\w+)", open(path).read(), re.M):
            routines[int(m[1], 16)] = dict(name=m[2], file=os.path.basename(path)[:-2], calls=0, real=0, invented=0, differ=0, nocheck=False, checks=0, word="", run=0, failed=[])

    # the ccheck checks: numbers of every one, instructions only of those that passed
    ran, counted, left_out, unknown, runs = bytearray(0x400000), [], [], 0, []
    line_count, line_runs = collections.defaultdict(lambda: collections.defaultdict(int)), 0     # file of C -> line -> times run in comparisons
    line_function = collections.defaultdict(dict)                                                 # file of C -> line -> function
    for l in lists:
        for c in l["checks"]:
            if c["kind"] != "ccheck": continue
            path = os.path.join(HERE, c["output"])
            text = open(path, errors="replace").read() if os.path.exists(path) else ""
            said = re.search(r"^COMMAND (.*)$", text, re.M)
            runs.append(dict(list=l["list"], name=c["name"], command=said[1] if said else "(the run did not print its command)", seeds=c["args"][5], ended=c["ended"], pcb=l["pcb"],
                             passed=c["passed"], said=c["said"], lines=0))
            me = len(runs)
            for m in ROUTINE.finditer(text):
                r = routines.get(int(m[3], 16))
                if r is None: unknown += 1; continue
                r["calls"] += int(m[5]); r["real"] += int(m[6]); r["invented"] += int(m[8]) - int(m[9]); r["differ"] += int(m[10]); r["nocheck"] |= bool(m[12]); r["checks"] += 1
                if m[1] == "FAIL": r["failed"].append(me)
                if RANK[m[1]] > RANK.get(r["word"], 0): r["word"], r["run"] = m[1], me
            # the lines of C that ran in this check's comparisons: its own files of counts, read with the program's notes (<pcb>/cov/*.gcno)
            counts = glob.glob(os.path.join(HERE, l["folder"], "cover", c["args"][2], "gcda", "*.gcda"))
            for g in counts:
                note = os.path.join(HERE, l["pcb"], "cov", os.path.basename(g)[:-5] + ".gcno")
                here = g[:-5] + ".gcno"
                if not os.path.exists(note): continue
                if not os.path.exists(here): os.symlink(note, here)
                q = subprocess.run(["gcov", "--json-format", "--stdout", os.path.basename(here)], cwd=os.path.dirname(g), capture_output=True, text=True)
                if q.returncode: continue
                for doc in q.stdout.splitlines():
                    if not doc.strip(): continue
                    for f in json.loads(doc)["files"]:
                        name = os.path.basename(f["file"])
                        if name != os.path.basename(g)[2:-5] + ".c": continue
                        for ln in f["lines"]:
                            line_count[name][ln["line_number"]] += ln["count"]; line_function[name][ln["line_number"]] = ln.get("function_name", "")
                runs[-1]["lines"] += 1
            line_runs += bool(counts)
            maps, bad = glob.glob(os.path.join(HERE, l["folder"], "cover", c["args"][2], "*.map")), 0
            for f in maps:
                said = open(f[:-4] + ".out", errors="replace").read() if os.path.exists(f[:-4] + ".out") else ""
                fails = re.findall(r"^NATIVE \S+ \S+ \S+ calls \d+ checked \d+ changed \d+ fuzzed \d+ impossible \d+ fails (\d+)", said, re.M)
                data = open(f, "rb").read()
                if not fails or any(int(x) for x in fails) or len(data) != len(ran): bad += 1; continue        # a play with a difference, or one that did not end: nothing of it counts
                ran[:] = (int.from_bytes(ran, "little") | int.from_bytes(data, "little")).to_bytes(len(ran), "little")
            counted.append((l["list"], c["name"], len(maps) - bad))
            if bad: left_out.append((l["list"], c["name"], "%d of %d plays had a difference or did not end" % (bad, len(maps))))

    ext = Extent()
    for addr, r in routines.items():
        own = ext.of(addr)
        r["own"], r["ran"] = len(own), sum(1 for o in own if ran[o])
        if r["failed"]: r["word"], r["run"] = "FAIL", r["failed"][0]
        r["kind"] = r["word"] or "no run found"
    # lines never run, for each file and for each routine's own function
    def spans(ns):
        out, ns = [], sorted(ns)
        while ns:
            a = b = ns.pop(0)
            while ns and ns[0] == b + 1: b = ns.pop(0)
            out.append(str(a) if a == b else "%d-%d" % (a, b))
        return " ".join(out[:14]) + (" .. (%d lines)" % len(out) if len(out) > 14 else "")
    file_lines = {}
    for name, counts in line_count.items():
        text = open(os.path.join(src, name), errors="replace").read().split("\n")
        counts = {n: k for n, k in counts.items() if n <= len(text) and not text[n - 1].strip().startswith("ASSUME")}
        file_lines[name] = counts
        by_function = collections.defaultdict(dict)
        for n, k in counts.items(): by_function[line_function[name].get(n, "")][n] = k
        for r in routines.values():
            if r["file"] + ".c" != name: continue
            mine = dict(by_function.get(r["name"], {})); mine.update(by_function.get("native_" + r["name"], {}))
            r["lines"] = (len(mine), sorted(n for n, k in mine.items() if not k))
    def lines_of(r):
        if "lines" not in r: return "no run found"
        n, zero = r["lines"]
        return "0 of %d" % n if not zero else "all %d" % n if len(zero) == n else "%d of %d: %s" % (len(zero), n, spans(zero))
    insns = [i[0] for i in json.load(open(os.path.join(HERE, "build/disasm.json")))["insns"]]
    bank = lambda o: o >> 16 | 0x80

    # the code without readable C: tools/gaps.py, on the same C
    root = check_all.shadow(os.path.join(HERE, lists[-1]["folder"]), pcb)
    g = subprocess.run([sys.executable, os.path.join(root, "tools/gaps.py"), "1000000"], cwd=root, capture_output=True, text=True)
    if g.returncode: sys.exit("coverage.py: tools/gaps.py failed: " + g.stderr[-300:])
    gap_banks = {int(m[1], 16): (int(m[2]), int(m[3]), int(m[4])) for m in re.finditer(r"^\$(\w\w):\s+(\d+) of\s+(\d+) not in C \((\d+) never seen running\)", g.stdout, re.M)}
    pieces = sorted((int(m[1], 16), int(m[2], 16), int(m[3])) for m in re.finditer(r"^\$(\w{6})-\$(\w{6})\s+(\d+)$", g.stdout, re.M))
    in_c = re.search(r"^in C (\d+) of (\d+) instructions", g.stdout, re.M)
    labels = {int(k) | 0x800000: v for k, v in json.load(open(os.path.join(HERE, "build/disasm.json")))["labels"].items()}
    reasons = docs_index()

    w = []
    p = w.append
    p("# What was compared with what")
    p("")
    p("Made by `tools/coverage.py` on %s from the results of `tools/check_all.py`. **Do not edit**: run the checks, then the tool. Addresses, names and numbers only." % time.strftime("%Y-%m-%d %H:%M"))
    p("")
    p("| list | run | program | checks | failed | last line |")
    p("|---|---|---|---|---|---|")
    for l in others + lists:
        only = " (only: %s)" % " ".join(l["words"]) if l.get("words") else ""
        p("| %s%s | %s to %s, %d at a time, patience %d | %s | %d | %d | %s |" % (l["list"], only, l["began"], l["ended"], l["jobs"], l["patience"], l["pcb"], len(l["checks"]),
          sum(not c["passed"] and c.get("judged", True) for c in l["checks"]), l["last"].replace("|", "/")[:300]))
    p("")
    for l in lists:
        for n in l.get("notes", []): p("- %s list: %s" % (l["list"], n))
    p("")
    for h in history: p("- **%s:** %s" % ("another program" if "shown in" in h else "not read, history", h))
    if history: p("")
    if a.missing:
        p("**Missing from this document** (given to the tool with --missing; these runs are owed):"); p("")
        for m in a.missing: p("- " + m)
        p("")
    p("A list that was run only in part says so above (\"only\"); a check that is not in the tables below was not run, and nothing is known about it from here.")
    p("")
    p("## The checks")
    p("")
    p("| list | check | result | compared | seconds | ended |")
    p("|---|---|---|---|---|---|")
    for l in others + lists:
        for c in l["checks"]:
            p("| %s | %s | %s | %s | %d | %s |" % (l["list"] if l in lists else "%s (%s)" % (l["list"], l["pcb"]), c["name"], "PASS" if c["passed"] else "**FAIL**" if c.get("judged", True) else "**NOT JUDGED**", c["said"].replace("|", "/")[:400], c["seconds"], c["ended"]))
    p("")
    p("What each kind compares, and what it cannot see: `kit/verification.md`; `tools/check_all.py --help`; the tools' own `--help`. In short:")
    p("")
    p("| kind | compares | does not see |")
    p("|---|---|---|")
    p("| rom rebuilt | the ROM assembled from `src/` with the user's ROM, every byte | whether anything is understood |")
    p("| unpack | `tools/unpack.py` with what the original's unpacker leaves in memory in Mesen2 | blocks that the levels played do not unpack |")
    p("| lockstep | the program (translated code, parity mode) with Mesen2: all memory after logic frames, beam position, with `--apu` the sound CPU's memory | what the plays do not reach; what is heard |")
    p("| ccheck | each routine of readable C with the original's code, call by call, in real calls and with invented values | branches no call takes (`tools/ccov.py`); results no caller reads |")
    p("| plays | whole plays with the readable C in place against the original's code alone, fingerprints of all memory | the stack page; what the plays do not reach |")
    p("| results named | from the listing: registers and flags that callers read and a NATIVE line does not name | routines without a known caller; jumps through pointers |")
    p("| video | the program's pictures with Mesen2's, every pixel | frames in between; a display |")
    p("| early | less button delay: memory and sound equal to a play without, pictures the console's next ones | |")
    p("| assets | plays from the asset files equal to plays from the ROM, no read outside the files; the catalogue; the player's folder | |")
    p("| packages (long list) | `packaging/audit.py`: everything git would take, for ROM data, game files, private paths; `packaging/make_packages.py`: the packages built, looked into, played from without the ROM | real Windows, another Linux, macOS |")
    p("| window | the window program by scripts, without a display: menu, states, rewind, settings, pace, sound | a real display, a real controller, what is heard; Windows and macOS |")
    p("")
    p("Every random play of ccheck, plays and lockstep is played once more with its buttons printed: fewer than %d different pads, or fewer than %d frames in its level, and the check fails." % (check_all.MIN_PADS, check_all.MIN_LEVEL))
    p("")

    kinds = ("PASS", "FORCED", "WEAK", "NODATA", "FAIL", "no run found")
    count = lambda rs: [sum(r["kind"] == k for r in rs) for k in kinds]
    p("## Readable C against the original, by bank")
    p("")
    p("Instructions: all of the bank in the listing; of them in no routine with readable C (`tools/gaps.py`); of all, those that ran inside comparisons of a play without any difference.")
    p("")
    p("| bank | instructions | not in C | never seen running at all | ran in passing comparisons | routines in C | PASS | FORCED | WEAK | NODATA | FAIL | no run found |")
    p("|---|---|---|---|---|---|---|---|---|---|---|---|")
    total = [0] * 11
    for b in sorted(set(bank(o) for o in insns)):
        mine = [o for o in insns if bank(o) == b]
        rs = [r for adr, r in routines.items() if adr >> 16 == b]
        gb = gap_banks.get(b, (0, len(mine), 0))
        row = [len(mine), gb[0], gb[2], sum(1 for o in mine if ran[o]), len(rs)] + count(rs)
        total = [x + y for x, y in zip(total, row)]
        p("| $%02X | %s |" % (b, " | ".join(str(x) for x in row)))
    p("| all | %s |" % " | ".join(str(x) for x in total))
    p("")
    if in_c: p("`tools/gaps.py`: %s of %s instructions lie in a routine with readable C." % (in_c[1], in_c[2]))
    p("Instructions counted from: %s." % ("; ".join("%s list \"%s\" (%d plays)" % c for c in counted) or "no play"))
    if left_out:
        p("")
        p("**Plays not counted:**")
        for l, n, said in left_out: p("- %s list \"%s\": %s" % (l, n, said.replace("|", "/")[:300]))
    if unknown: p("\n%d lines of ccheck name a routine that the program's C does not have: the program and the output do not belong together." % unknown)
    p("")
    p("## By area")
    p("")
    p("| area | routines in C | PASS | FORCED | WEAK | NODATA | FAIL | no run found | their own instructions | ran in passing comparisons |")
    p("|---|---|---|---|---|---|---|---|---|---|")
    by_area = collections.defaultdict(list)
    for r in routines.values(): by_area[area_of(r["file"])].append(r)
    for area in sorted(by_area):
        rs = by_area[area]
        p("| %s | %d | %s | %d | %d |" % (area, len(rs), " | ".join(str(x) for x in count(rs)), sum(r["own"] for r in rs), sum(r["ran"] for r in rs)))
    rs = list(routines.values())
    p("| all | %d | %s | %d | %d |" % (len(rs), " | ".join(str(x) for x in count(rs)), sum(r["own"] for r in rs), sum(r["ran"] for r in rs)))
    p("")
    p("A routine's own instructions: what can be reached from its start without entering another routine (`tools/ccheck.py`); shared ends are counted with each routine that reaches them.")
    p("")
    p("## The runs of tools/ccheck.py that were read")
    p("")
    if not runs: p("No run found: every routine below is \"no run found\".")
    else:
        p("| run | list, check | command, as the run printed it | seeds | ended | program | the check | files with lines counted |")
        p("|---|---|---|---|---|---|---|---|")
        for i, r in enumerate(runs, 1):
            p("| R%d | %s, %s | `%s` | %s | %s | %s | %s: %s | %s |" % (i, r["list"], r["name"], r["command"].replace("|", "/"), r["seeds"], r["ended"], r["pcb"], "PASS" if r["passed"] else "**FAIL**",
              r["said"].replace("|", "/")[:200], r["lines"] or "no run found"))
    p("")
    p("## Lines of the readable C that no comparison ran")
    p("")
    if not file_lines: p("No run found: no check was run with the program that counts lines (`tools/ccov.py build <pcb>`, then `tools/check_all.py`).")
    else:
        p("| file | lines counted | never run |")
        p("|---|---|---|")
        for name in sorted(file_lines):
            p("| %s | %d | %d |" % (name, len(file_lines[name]), sum(1 for k in file_lines[name].values() if not k)))
        p("| all | %d | %d |" % (sum(len(v) for v in file_lines.values()), sum(1 for v in file_lines.values() for k in v.values() if not k)))
        missing = sorted(set(r["file"] + ".c" for r in routines.values()) - set(file_lines))
        if missing: p("\nNo counts at all (no run found) for: %s." % " ".join(missing))
    p("")
    p("## Every routine with readable C")
    p("")
    p("result: the best of the runs above, FAIL if any of them showed a difference; run: where that result is from; calls: how often the plays called it; real: calls compared; invented: comparisons with invented values that were possible states; \"cannot\": ccheck cannot compare it (it waits or does not return); lines never run: of the routine's own function, with their numbers in the file. A routine with 0 calls that still shows instructions or lines run was run inside the comparison of a routine that calls it: while an outer routine is compared, the inner ones are not counted as calls (docs/TRAPS.md).")
    for b in sorted(set(adr >> 16 for adr in routines)):
        p("")
        p("### Bank $%02X" % b)
        p("")
        p("| address | name | file | area | result | run | calls | real | invented | differences | instructions run | lines never run |")
        p("|---|---|---|---|---|---|---|---|---|---|---|---|")
        for adr in sorted(x for x in routines if x >> 16 == b):
            r = routines[adr]
            p("| $%06X | %s | %s.c | %s | %s%s | %s | %d | %d | %d | %d | %d of %d | %s |" % (adr, r["name"], r["file"], area_of(r["file"]), "**FAIL**" if r["kind"] == "FAIL" else r["kind"],
              " (cannot)" if r["nocheck"] else "", "R%d" % r["run"] if r["run"] else "", r["calls"], r["real"], max(r["invented"], 0), r["differ"], r["ran"], r["own"], lines_of(r)))
    p("")
    p("## Code without readable C")
    p("")
    p("From `tools/gaps.py`: stretches of instructions that lie in no routine with a NATIVE line. Reason: a sentence of a document that names an address in the stretch; none = no document says why (open).")
    p("")
    big = [x for x in pieces if x[2] >= a.small]
    small = collections.Counter(x[0] >> 16 for x in pieces if x[2] < a.small)
    small_n = collections.Counter()
    for x in pieces:
        if x[2] < a.small: small_n[x[0] >> 16] += x[2]
    p("| from | to | instructions | first label | reason |")
    p("|---|---|---|---|---|")
    with_reason = 0
    for s, e, n in big:
        why = [(ref, text) for x, y, ref, text in reasons if x <= e and y >= s]
        with_reason += bool(why)
        p("| $%06X | $%06X | %d | %s | %s |" % (s, e, n, labels.get(s, ""), "; ".join("%s: %s" % x for x in why[:2]) if why else ""))
    p("")
    p("%d stretches of %d instructions and more, %d of them with a reason in a document. Smaller ones, counted only: %s." % (len(big), a.small, with_reason,
      ", ".join("$%02X: %d stretches, %d instructions" % (b, small[b], small_n[b]) for b in sorted(small)) or "none"))
    p("")
    out = os.path.join(HERE, a.out)
    open(out, "w").write("\n".join(w))
    c = count(rs)
    print("coverage.py: %s: %d routines in C: %d PASS, %d FORCED, %d WEAK, %d NODATA, %d FAIL, %d no run found; %d of %d instructions ran in passing comparisons; lines of C never run: %s; %d stretches without C (%d with a reason); from %s"
          % (a.out, len(rs), c[0], c[1], c[2], c[3], c[4], c[5], total[3], total[0], "%d of %d" % (sum(1 for v in file_lines.values() for k in v.values() if not k), sum(len(v) for v in file_lines.values())) if file_lines else "no run found", len(big), with_reason, ", ".join("%s list of %s" % (l["list"], l["ended"]) for l in lists)))


if __name__ == "__main__":
    main()
