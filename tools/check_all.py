#!/usr/bin/env python3
# the runner (jobs side by side, time limits, one line each) is taken over from https://github.com/cdakotabrown/umihara-kawase, commit b417c6f (MIT, licences/umihara-kawase.txt);
# the list of jobs, the counting and the checks on the checks are this project's
"""Runs every check of the project side by side and says in one line each, as it ends, how it went and how much it compared.

usage: tools/check_all.py [--long] [--pcb build/pc] [--jobs N] [--patience N] [--limit seconds] [--out folder] [--old program] [--area name] [--list] [word ...]
  --long      the full amount: all 144 levels, every scenario, more seeds, in many independent parts
  --wide      only the readable C against the original (tools/ccheck.py), wider than --long: all 144 levels with seeds 1-3, every area on 13 levels with
              invented calls, every recorded scenario (and those of build/scratch/<name> given with --more-replays name,name). For docs/coverage.md
  --pcb       the folder of the programs to check: dkc2_headless (make pc), dkc2 (make window), watch/dkc2_headless (make pc PCB=<pcb>/watch
              PC_DEFS=-DPC_ROMWATCH, for the asset files). A program that is missing makes its checks fail; nothing is skipped
  --jobs      processes at a time (normally: half of the idle processors, from 2 to 8; 2 if less than 3000 MB of memory are free)
  --patience  time limits times this (normally 1 + twice the load for each processor, rounded up, 10 at most); nothing else changes
  --limit     seconds on a quiet computer after which a check is stopped, with everything it started, and has FAILED (300; --long: 1500; a few
              checks have a longer limit of their own, which this option also cuts)
  --out       output of each check and results.json, which tools/coverage.py reads (normally build/check_all, --long: build/check_all_long)
  --old       an older window program for check_window's two tests against one (normally build/ref/dkc2, if it is there). It may write beside itself:
              give it a folder of its own
  --area      --long: packaging/make_packages.py builds the packages with only this area's files from the tree and the others as published (as
              make pc AREA=); without it from the tree as it is
  --before-assets  a window program from before there were asset files, for check_assets' test "upgrade" (normally build/before_assets/dkc2, if it
              is there; without one that test FAILS)
  --plain-assets   a headless program of the version that wrote plain asset files (2026-12-24), for check_assets' test "older_files" (normally
              build/plain_assets/dkc2_headless or build/checks_old/plain/dkc2_headless, if one is there; without one that test FAILS)
  word        only the checks with one of these words in their name

A check PASSES only if its tool ended with status 0 within the time, AND said how many things it compared, AND that number is not 0. A tool
that hangs, crashes, is missing, lacks its program or compared nothing has FAILED. Exit status: 0 all passed, 1 something failed, 2 nothing run,
3 nothing failed but something was not judged.
The three tests that measure real time (check_window pace, sound, fast_forward) run alone at the end, one after the other, after the load has
had up to two minutes to fall; one that fails is tried again, twice at most, and the line says which try it was and what the others said. If
such a test fails while other work keeps the computer busy (the load of the last minute above a quarter of the processors, or more than half of
them busy at some moment of the test), its failure says nothing about the program: the line then reads "NOT JUDGED ... load too high", which is
neither a pass nor a failure of the program and is counted by itself. A test of time that passes on a busy computer has passed. It stays a FAIL at
any load if the test broke or its program said nothing, or if the test shows itself that the load did not disturb it (pace: a wrong number of
pictures a second in every try with no frame "much too late").

What the list covers and what it does not: docs/coverage.md, which tools/coverage.py makes from the results of this.

Random plays are checked themselves (docs/TRAPS.md, "The random plays were not random"): each one is played once more with its buttons printed, and it
must have pressed at least 12 different sets of buttons and have been in its level for at least 60 frames; otherwise its check FAILS.
Levels 6, 30, 190 and 191 may stop at the `stp` at $B4B31A (docs/TRAPS.md): then the play is repeated with the original's code alone and with the
readable C in place, and both must stop there after the same number of frames with the same memory; against Mesen2 the check "lockstep: the stops" does it."""
import argparse, atexit, hashlib, json, math, os, re, runpy, shutil, signal, subprocess, sys, threading, time

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ME = os.path.abspath(__file__)
ROM = os.path.join(HERE, "baserom/game.sfc")
LEVELS = list(range(48)) + list(range(96, 100)) + list(range(104, 196))          # as tools/cover.py: the 144 that can be played
SPREAD = [3, 0, 7, 10, 21, 27, 36, 99, 110, 130, 150, 170, 190]                   # as tools/ccheck.py: levels of different kinds
STOPS = {6, 30, 190, 191}                                                         # may end at the stp at $B4B31A, in the original, too
STP = "stp executed at $B4B31A"
MIN_PADS, MIN_LEVEL = 12, 60
TIMING = ("pace", "sound", "fast_forward")                                        # check_window's tests that measure real time
# the window tests of the short list: start, settings, menu, pads, battery memory, states (one made now, one of an older version), widths, the same play as without a window
WINDOW_SHORT = "first_start ini_by_hand menu_pad bindings presses battery older_state state_complete widths as_headless screenshot".split()
QUIET_LOAD, QUIET_BUSY, QUIET_WAIT = 0.25, 0.5, 120                               # of the processors: load of the last minute, busy at one moment; seconds to wait for it
AREAS = "kernel title scene objects objects2 shop anim level map bank6a bank6b player player2 loader enemy".split()
PATIENCE = int(os.environ.get("CHECK_PATIENCE", "1"))


# for check_assets' tests upgrade (--twin: same front end, asset files done another way) and earlier_table (--step3: the step 3 of 2026-12-24,
# whose files lack the code) and published_table (--published: the table of 2026-12-25 before animations and songs became text); kept programs, if they
# are there. Without them those three tests FAIL and say what they need.
OLD_ASSET_PROGRAMS = [o + "=" + os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "build/checks_old", d, n)
                      for o, d, n in (("--twin", "twin", "dkc2"), ("--step3", "step3", "dkc2_headless"), ("--published", "published", "dkc2_headless"))
                      if os.path.exists(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "build/checks_old", d, n))]

def quiet_env(**more):
    """no window and no sound on this computer, whatever a tool forgets"""
    env = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY", "FRAMES", "LEVEL", "SEED", "RIGHT", "NATIVE", "HASH_EVERY", "NATIVE_ONLY")}
    env.setdefault("SDL_VIDEODRIVER", "offscreen"); env.setdefault("SDL_AUDIODRIVER", "dummy")
    return dict(env, **{k: str(v) for k, v in more.items()})


# ====================================================================================================================================
# the single checks: `check_all.py --do <kind> ...`. Each prints what its tool printed and ends with a line
#   RESULT ok|FAILED | <number> <things compared> | <words>
# The runner believes only that line together with the exit status.

def result(ok, things, unit, words=""):
    if things <= 0: ok, words = False, ("nothing was compared; " + words).strip("; ")
    print("RESULT %s | %d %s | %s" % ("ok" if ok else "FAILED", things, unit, words), flush=True)
    sys.exit(0 if ok else 1)


def need_program(*paths):
    for p in paths:
        if not os.path.isfile(p) or not os.access(p, os.X_OK): result(False, 0, "things", "the program %s is missing" % os.path.relpath(p, HERE))


def python_with(module):
    """the Python that has the module a tool needs: this one, or the system's"""
    for py in (sys.executable, shutil.which("python3")):
        if py and subprocess.run([py, "-c", "import " + module], capture_output=True).returncode == 0: return py
    result(False, 0, "things", "no Python here has the module %s" % module)


def tool(script, *args, python=None, cwd=HERE, root=HERE):
    """one of the project's tools, its time limits stretched by the patience -> status, text (which is printed, too)"""
    p = subprocess.Popen([python or sys.executable, "-u", ME, "--patient", str(PATIENCE), os.path.join(root, "tools", script), *map(str, args)],
                         stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace", cwd=cwd, env=quiet_env())
    lines = []
    for line in p.stdout:                                             # as it comes: what a check said before it was stopped is worth reading
        lines.append(line); sys.stdout.write(line); sys.stdout.flush()
    return p.wait(), "".join(lines)


def patient(n, script, argv):
    """runs a tool as if started by itself, but with the time limits it gives to what it starts multiplied: on a busy computer a limit that ran out says nothing about the game"""
    real = subprocess.run
    def run(*a, **k):
        if k.get("timeout"): k["timeout"] = k["timeout"] * n
        return real(*a, **k)
    subprocess.run = run
    sys.path.insert(0, os.path.dirname(script))
    try:
        import mesen                                                  # Mesen ends itself after --timeout seconds
        m_run = mesen.run
        def mesen_run(script, seed=1, frames=20000, extra=None, timeout=None, rom=None):
            return m_run(script, seed, frames, extra, (timeout or max(60, frames // 300 + 60)) * n, rom)
        mesen.run = mesen_run
    except Exception: pass
    sys.argv = [script, *argv]
    runpy.run_path(script, run_name="__main__")


def numbers(text):
    out = []
    for part in str(text).split(","):
        lo, _, hi = part.partition("-")
        if part: out += range(int(lo), int(hi or lo) + 1)
    return out


def play(exe, mode, env, *more, limit=100):
    """-> status (None: time limit), stdout, stderr"""
    try: p = subprocess.run([exe, mode, ROM, *more], env=quiet_env(**env), capture_output=True, text=True, errors="replace", timeout=limit * PATIENCE)
    except subprocess.TimeoutExpired: return None, "", "time limit"
    return p.returncode, p.stdout, p.stderr


def buttons(exe, plays, by_waits):
    """Each random play once more with its buttons printed (PICTURES=1, pc/src/main.c): do they vary, and does the level run? -> number of bad ones, lines"""
    bad, lines = 0, []
    for level, seed, frames in plays:
        env = dict(FRAMES=frames, LEVEL=level, SEED=seed, RIGHT=1, PICTURES=1, NATIVE=0)
        if by_waits: env["HASH_EVERY"] = 10
        status, out, err = play(exe, "--enhanced", env)
        pads = set(re.findall(r"^BUTTONS \d+ (\w+)", out, re.M))
        inside = len(re.findall(r"^INLEVEL ", out, re.M))
        stopped = status == 2 and STP in err and level in STOPS
        ok = (status == 0 or stopped) and len(pads) >= MIN_PADS and inside >= MIN_LEVEL
        bad += not ok
        lines.append("%s level %d seed %d: %d different pads, %d frames in the level%s%s" % ("buttons ok  " if ok else "buttons FAIL", level, seed, len(pads), inside,
                     ", then the stp at $B4B31A" if stopped else "", "" if status in (0, 2) else ", status %s %s" % (status, err.strip()[-200:])))
    return bad, lines


def stops_both(exe, level, seed, frames):
    """a play that ends at the stp: with the original's code alone and with the readable C in place it must end there, after the same fingerprints -> ok, words"""
    got = []
    for native in "01":
        status, out, err = play(exe, "--enhanced", dict(HASH_EVERY=10, NATIVE=native, NATIVE_POISON=1, FRAMES=frames, LEVEL=level, SEED=seed, RIGHT=1))
        if status != 2 or STP not in err: return False, "level %d seed %d, NATIVE=%s: no stop at $B4B31A but status %s %s" % (level, seed, native, status, err.strip()[-200:])
        got.append([l for l in out.splitlines() if l.startswith("LS ")])
    if got[0] != got[1] or not got[0]: return False, "level %d seed %d: both stop at $B4B31A, but after %d and %d fingerprints, or these differ" % (level, seed, len(got[0]), len(got[1]))
    return True, "level %d seed %d: the original's code alone and the readable C both stop at $B4B31A after the same %d fingerprints" % (level, seed, len(got[0]))


def do_rom():
    """the ROM is built again from the source and is the user's ROM, byte for byte"""
    if not os.path.exists(os.path.join(HERE, "src/bank00.s")): result(False, 0, "bytes", "no src/bank00.s: make disasm first")
    built = os.path.join(HERE, "build/game.sfc")
    before = os.path.getmtime(built) if os.path.exists(built) else 0
    p = subprocess.run(["make", "-s", "check"], cwd=HERE, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=600 * PATIENCE)
    print(p.stdout, end="")
    if not os.path.exists(built): result(False, 0, "bytes", "make: status %d, no build/game.sfc" % p.returncode)
    a, b = open(built, "rb").read(), open(ROM, "rb").read()
    newest = max(os.path.getmtime(os.path.join(HERE, "src", f)) for f in os.listdir(os.path.join(HERE, "src")))
    if os.path.getmtime(built) < newest: result(False, 0, "bytes", "build/game.sfc is older than src/: it was not built from this source (make: status %d)" % p.returncode)
    wrong = sum(x != y for x, y in zip(a, b)) + abs(len(a) - len(b)) if a != b else 0
    result(not wrong and p.returncode == 0, len(b), "bytes", "SHA-1 %s; %d bytes differ; make: status %d; %s" % (hashlib.sha1(a).hexdigest(), wrong, p.returncode, "built now" if os.path.getmtime(built) > before else "already built, newer than src/"))


def do_unpack(out, levels, frames):
    """what the original's unpacker leaves in memory (Mesen2, tools/lua/unpack_probe.lua) against tools/unpack.py"""
    sys.path.insert(0, os.path.join(HERE, "tools"))
    import mesen
    mesen.ensure_controller()
    calls = set()
    for level in numbers(levels):
        text = mesen.run(os.path.join(HERE, "tools/lua/unpack_probe.lua"), 1, int(frames), {"LEVEL": level, "RIGHT": 1}, timeout=max(100, int(frames) // 15) * PATIENCE)
        got = re.findall(r"^U \w+ \d+ \w+", text, re.M)
        print("level %d: %d blocks unpacked in Mesen2" % (level, len(got)))
        calls.update(got)
    path = os.path.join(out, "unpack_calls.txt")
    open(path, "w").write("\n".join(sorted(calls)) + "\n")
    status, text = tool("unpack.py", "--check", path)
    m = re.search(r"^(\d+) different blocks compared, (\d+) differ", text, re.M)
    if not m: result(False, 0, "blocks", "unpack.py said nothing to count")
    result(status == 0 and m[2] == "0", int(m[1]), "packed blocks", "%s differ" % m[2])


def do_lockstep(exe, scenario, seeds, frames, apu, jobs, stops="0"):
    """the program against Mesen2 (tools/pclockstep.py); then the buttons of each random play, from the replay the game's own pad reads made"""
    need_program(exe)
    args = ["--exe", exe, "--scenario", scenario, "--seeds", seeds, "--frames", frames, "--jobs", jobs] + (["--apu", apu] if int(apu) else [])
    status, text = tool("pclockstep.py", *args)
    runs = re.search(r"^(\d+) of (\d+) runs identical", text, re.M)
    frames_same = sum(int(n) for n in re.findall(r"OK +(\d+) logic frames identical", text))
    sound = sum(int(n) for n in re.findall(r"sound CPU, (\d+) samples identical", text))
    ok, words = bool(runs) and status == 0 and runs[1] == runs[2], []
    bad = 0
    for sc in scenario.split(","):
        kind, _, n = sc.partition(":")
        if kind not in ("level", "random"): continue                   # scripted scenarios say where they got to, and FAIL in pclockstep if they did not arrive
        for seed in numbers(seeds):
            replay = os.path.join(HERE, "build/lockstep/%s_%d.replay" % (sc.replace(":", ""), seed))
            pads = set(re.findall(r"^J (\w+)", open(replay).read(), re.M)) if os.path.exists(replay) else set()
            inside, note = MIN_LEVEL, ""
            if kind == "level":
                st, out, err = play(exe, "--parity", dict(PICTURES=1), replay, limit=300)
                inside = len(re.findall(r"^INLEVEL ", out, re.M))
                note = ", %d frames in the level" % inside
            good = len(pads) >= MIN_PADS and inside >= MIN_LEVEL
            bad += not good
            print("%s %s seed %d: %d different pads read by the game%s" % ("buttons ok  " if good else "buttons FAIL", sc, seed, len(pads), note))
    if bad: ok = False; words.append("%d plays without varying buttons or outside their level" % bad)
    if int(stops):                                                    # these runs are here to show that both sides stop: a run that does not stop proves nothing
        still = len(re.findall(r"no logic frame in the original from video frame \d+ to the end at \d+, and none in the program", text))
        words.append("%d of %s runs: the original stops and so does the program" % (still, runs[2] if runs else "?"))
        if not runs or still != int(runs[2]): ok = False
    if runs: words.insert(0, "%s of %s runs identical with Mesen2" % (runs[1], runs[2]))
    if sound: words.append("%d samples of the sound CPU's memory" % sound)
    if int(apu) and not sound: ok = False; words.append("no sound memory was compared")
    result(ok, frames_same, "logic frames", "; ".join(words))


def do_ccheck(exe, out, name, what, levels, seeds, frames, fuzz, force, replays, jobs):
    """readable C against the original call by call (tools/ccheck.py -v). The instructions that ran in the comparisons are kept for tools/coverage.py:
    the program is started through a script that gives the file ccheck asks for (NATIVE_COVER) a second name before ccheck removes it, and keeps a copy
    of what the program printed, so that a play with a difference can be left out by itself."""
    need_program(exe)
    keep = os.path.join(out, "cover", name)
    shutil.rmtree(keep, True); os.makedirs(keep)
    # the same C once more with its lines counted (tools/ccov.py build <pcb>): if it is there and not older than the program, the comparisons run in it,
    # and its counts go to this check's own folder (GCOV_PREFIX) for tools/coverage.py
    cov = os.path.join(os.path.dirname(os.path.abspath(exe)), "cov", "dkc2_headless")
    counted = os.path.isfile(cov) and os.path.getmtime(cov) >= os.path.getmtime(exe)
    program = cov if counted else exe
    if counted:
        os.environ["GCOV_PREFIX"] = os.path.join(keep, "gcda"); os.environ["GCOV_PREFIX_STRIP"] = str(len(os.path.dirname(cov).strip("/").split("/")))
    wrapper = os.path.join(keep, "run")
    open(wrapper, "w").write('#!/bin/bash\n[ -n "$NATIVE_COVER" ] && ln "$NATIVE_COVER" "%s/$$.map"\nexec "%s" "$@" > >(tee "%s/$$.out")\n' % (keep, program, keep))
    os.chmod(wrapper, 0o755)
    args = [what, "--seeds", seeds, "--frames", frames, "--fuzz", fuzz, "--force", force]
    if levels != "-": args += ["--levels", levels]
    if replays != "-": args += ["--replays", replays]
    print("COMMAND tools/ccheck.py %s --exe %s -v" % (" ".join(args), os.path.relpath(program, HERE)), flush=True)
    args += ["--exe", wrapper, "--jobs", jobs, "-v"]
    status, text = tool("ccheck.py", *args)
    m = re.search(r"^\S+: (\d+) PASS, (\d+) FORCED, (\d+) WEAK, (\d+) FAIL, (\d+) NODATA of (\d+) routines; (\d+) runs, (\d+) broken; (\d+) comparisons; (\d+) of (\d+) instructions run", text, re.M)
    if not m: result(False, 0, "comparisons", "ccheck.py did not come to its last line (status %d)" % status)
    passed, forced, weak, fail, nodata, routines, runs, broken, compared, ran, of = map(int, m.groups())
    ok, words = fail == 0, ["%d PASS, %d FORCED, %d WEAK, %d FAIL, %d NODATA of %d routines" % (passed, forced, weak, fail, nodata, routines), "%d of %d instructions run" % (ran, of)]
    if counted:
        files = len([f for f in os.listdir(os.path.join(keep, "gcda")) if f.endswith(".gcda")]) if os.path.isdir(os.path.join(keep, "gcda")) else 0
        words.append("lines of C counted in %d files" % files)
        if not files: ok = False; words.append("the program that counts lines left no counts")
    else: words.append("lines of C not counted (no %s newer than the program: tools/ccov.py build)" % os.path.relpath(cov, HERE))
    level_list = SPREAD if levels == "spread" else LEVELS if levels == "all" else [] if levels == "-" else numbers(levels)
    for line in re.findall(r"^RUN BROKEN (.*)", text, re.M):         # a broken run is a failure, unless it is one of the known stops and the original's code alone stops there, too
        g = re.match(r"level (\d+) seed (\d+): exit 2 .*" + re.escape(STP), line)
        if g and int(g[1]) in STOPS:
            st, o, err = play(exe, "--enhanced", dict(NATIVE=0, FRAMES=frames, LEVEL=g[1], SEED=g[2], RIGHT=1))
            if st == 2 and STP in err: print("stop ok   level %s seed %s: the original's code alone stops at $B4B31A in this play, too" % (g[1], g[2])); words.append("level %s stops at $B4B31A without the C, too" % g[1]); continue
        ok = False; words.append("run broken: " + line[:120])
    if levels != "-" or replays == "-":
        bad, lines = buttons(exe, [(l, s, int(frames)) for s in numbers(seeds) for l in level_list], False)
        print("\n".join(lines))
        if bad: ok = False; words.append("%d plays without varying buttons or outside their level" % bad)
    maps = [f for f in os.listdir(keep) if f.endswith(".map") and os.path.getsize(os.path.join(keep, f))]
    if len(maps) < runs - broken: ok = False; words.append("only %d of %d runs left the list of instructions they ran" % (len(maps), runs - broken))
    result(ok, compared, "comparisons", "; ".join(words))


def do_plays(exe, levels, seeds, frames, jobs, only="-"):
    """whole plays with the readable C in place against the original's code (tools/playcheck.py), the known stops on both sides, the buttons"""
    need_program(exe)
    args = ["--exe", exe, "--levels", levels, "--seeds", seeds, "--frames", frames, "--jobs", jobs] + ([] if only == "-" else ["--only", only])
    status, text = tool("playcheck.py", *args)
    m = re.search(r"^(\d+) of (\d+) plays identical, (\d+) fingerprints, (\d+) calls of C", text, re.M)
    if not m: result(False, 0, "fingerprints", "playcheck.py did not come to its last line (status %d)" % status)
    same, of, prints, calls = map(int, m.groups())
    ok, words, stopped = True, [], 0
    for line in re.findall(r"^FAIL (.*)", text, re.M):
        g = re.match(r"level (\d+) seed (\d+): NATIVE=0: exit 2 .*" + re.escape(STP), line)
        if g and int(g[1]) in STOPS:
            good, said = stops_both(exe, int(g[1]), int(g[2]), int(frames))
            print(("stop ok   " if good else "stop FAIL ") + said)
            if good: stopped += 1; prints += int(re.search(r"same (\d+) fingerprints", said)[1]); continue
        ok = False; words.append(line[:140])
    if same + stopped != of: ok = False
    level_list = SPREAD if levels == "spread" else LEVELS if levels == "all" else numbers(levels)
    bad, lines = buttons(exe, [(l, s, int(frames)) for s in numbers(seeds) for l in level_list], True)
    print("\n".join(lines))
    if bad: ok = False; words.append("%d plays without varying buttons or outside their level" % bad)
    if not calls: ok = False; words.append("no call of C")
    result(ok, prints, "fingerprints of all memory", "; ".join(["%d of %d plays identical" % (same, of)] + (["%d more stop at $B4B31A on both sides" % stopped] if stopped else []) + ["%d calls of C" % calls] + words))


def shadow(out, pcb):
    """a folder that looks like the project, but with the C the program was built from (<pcb>/s/c): tools/results.py and tools/gaps.py read c/ beside themselves"""
    root = os.path.join(out, "root")
    os.makedirs(root, exist_ok=True)
    for name, to in (("tools", "tools"), ("baserom", "baserom"), ("build", "build"), ("cfg", "cfg"), ("src", "src"), ("docs", "docs"), ("c", os.path.join(pcb, "s/c"))):
        link = os.path.join(root, name)
        if os.path.islink(link): os.unlink(link)
        os.symlink(os.path.join(HERE, to), link)
    return root


def do_results(out, pcb):
    """results that callers read and the C does not name (tools/results.py), on the C the program was built from"""
    if not os.path.isdir(os.path.join(HERE, pcb, "s/c")): result(False, 0, "routines", "no %s/s/c: make pc first" % pcb)
    root = shadow(out, pcb)
    status, text = tool("results.py", cwd=root, root=root)
    m = re.search(r"^results: (\d+) of (\d+) routines with a register or flag", text, re.M)
    if not m: result(False, 0, "routines", "results.py said nothing to count (status %d)" % status)
    unknown = re.search(r"^no caller known, so nothing checked here: (\d+)", text, re.M)
    looked = int(m[2]) - (int(unknown[1]) if unknown else 0)
    result(m[1] == "0", looked, "routines with their callers", "%s with a result that callers read and the C does not name%s" % (m[1], "; %s without a known caller" % unknown[1] if unknown else ""))


def do_video(exe, scenes, seeds, jobs, *more):
    need_program(exe)
    status, text = tool("check_video.py", "--exe", exe, "--scenes", scenes, "--seeds", seeds, "--jobs", jobs, *more)
    m = re.search(r"^(\d+) pictures equal, (\d+) different", text, re.M)
    if not m: result(False, 0, "pictures", "check_video.py did not come to its last line (status %d)" % status)
    result(status == 0 and m[2] == "0", int(m[1]), "pictures, every pixel, against Mesen2", "%s different" % m[2])


def do_early(exe, what, *more):
    need_program(exe)
    status, text = tool("check_early.py", what, "--exe", exe, *more)
    m = re.search(r"^(\d+) of (\d+) runs ok", text, re.M)
    if not m: result(False, 0, "runs", "check_early.py did not come to its last line (status %d)" % status)
    result(status == 0 and m[1] == m[2], int(m[1]), "plays with less button delay", re.search(r"^together: (.*)", text, re.M)[1][:150] if "together:" in text else "")


def do_assets(pcb, out, what, *more):
    py = python_with("numpy")
    exe, strict, program = (os.path.join(HERE, pcb, n) for n in ("dkc2_headless", "watch/dkc2_headless", "dkc2"))
    if what == "plays": need_program(exe, strict)
    if what == "player": need_program(program)
    old = [a for a in more if a.startswith(("--old=", "--plain=", "--twin=", "--step3=", "--published="))]
    status, text = tool("check_assets.py", what, "--exe", exe, "--strict", strict, "--program", program, "--out", os.path.join(out, "assets_" + what), *[a for a in more if a not in old],
                        *[x for a in old for x in a.split("=", 1)], python=py)
    if what == "plays":
        m = re.search(r"^(\d+) of (\d+) plays identical from the ROM and from the files, no read outside them; (\d+) logic frames, (\d+) pictures", text, re.M)
        if not m: result(False, 0, "plays", "check_assets.py did not come to its last line (status %d)" % status)
        result(status == 0 and m[1] == m[2], int(m[3]), "logic frames from the files as from the ROM", "%s of %s plays identical, %s pictures" % (m[1], m[2], m[4]))
    if what == "catalogue":
        m = re.search(r"^catalogue: (\d+) entries", text, re.M)
        result(status == 0 and bool(m) and "FAIL" not in text, int(m[1]) if m else 0, "entries of the catalogue", "each byte of the ROM accounted for")
    good, bad = len(re.findall(r"^ok +\w+:", text, re.M)), len(re.findall(r"^FAIL", text, re.M))
    result(status == 0 and not bad, good, "tests of the player's files", "%d failed" % bad)


def do_window(pcb, out, group, old, *names):
    """tools/check_window.py: every test that was asked for must have said ok"""
    program, headless = os.path.join(HERE, pcb, "dkc2"), os.path.join(HERE, pcb, "dkc2_headless")
    need_program(program, headless)
    args = ["--program", program, "--headless", headless, "--out", os.path.join(out, "window_" + group), "--patience", PATIENCE, "--jobs", 1 if group in TIMING else 2]
    if old != "-": args += ["--old", old]
    if program.endswith(".exe"): args += ["--wine", os.path.join(HERE, "build/wine")]
    status, text = tool("check_window.py", *args, *names)
    said = dict((n, w) for w, n in re.findall(r"^(ok|FAILED) +(\w+) ", text, re.M))
    bad = [n for n in names if said.get(n) != "ok"]
    why = dict((n, w.strip()) for n, w in re.findall(r"^FAILED +(\w+) +[\d.]+ s +(.*)$", text, re.M))
    measured = re.search(r"^ok +(?:%s) +[\d.]+ s +(.*)$" % "|".join(TIMING), text, re.M) if len(names) == 1 else None   # a test of time: what it measured
    result(status == 0 and not bad, sum(said.get(n) == "ok" for n in names), "tests of the window program",
           ("not ok: " + "; ".join("%s (%s)" % (n, why[n][:150]) if n in why else n for n in bad)) if bad else "of %d" % len(names) + (": " + measured[1].strip()[:150] if measured else ""))


def do_audit():
    """packaging/audit.py: could everything git would take be published? Status 1 = a ROM, GAME FILE or PRIVATE finding"""
    p = subprocess.run([sys.executable, os.path.join(HERE, "packaging/audit.py")], cwd=HERE, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace",
                       env=quiet_env(), timeout=900 * PATIENCE)
    print(p.stdout, end="")
    m, f = re.search(r"^(\d+) files read", p.stdout, re.M), re.search(r"^findings: (.*)$", p.stdout, re.M)
    licence = [" ".join(l.split()[1:])[:120] for l in p.stdout.splitlines() if l.startswith("LICENCE ")]       # said by itself: it does not stop the check, and must not be overlooked
    result(p.returncode == 0 and bool(m) and bool(f), int(m[1]) if m else 0, "files that git would take", "status %d; findings: %s%s" % (p.returncode, f[1] if f else "no last line",
           "".join("; LICENCE: " + l for l in licence)))


def do_packages(area="-", *more):
    """packaging/make_packages.py: builds the packages for players, looks into them and plays from each; it refuses itself what must not be in them"""
    args = [sys.executable, os.path.join(HERE, "packaging/make_packages.py"), *(["--area", area] if area != "-" else []), *more]
    p = subprocess.run(args, cwd=HERE, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace", env=quiet_env(), timeout=3000 * PATIENCE)
    print(p.stdout, end="")
    made = re.findall(r"^build/dist/\S+, \d+ bytes, SHA-256", p.stdout, re.M)
    played = len(re.findall(r"without the ROM, played \d+ ticks", p.stdout))
    refused = re.search(r"NOT PACKAGED.*", p.stdout)
    ok = p.returncode == 0 and "no ROM data found" in p.stdout and not refused and len(made) > 0 and played >= len(made)
    result(ok, len(made), "packages made, looked into and played from", "status %d; %d played without the ROM; %s%s" % (p.returncode, played, "no ROM data found" if "no ROM data found" in p.stdout else "the ROM check did not pass",
           "; " + refused[0][:160] if refused else "") + ("; under Wine, not on Windows" if "under Wine" in p.stdout else ""))


DO = dict(audit=do_audit, packages=do_packages, rom=do_rom, unpack=do_unpack, lockstep=do_lockstep, ccheck=do_ccheck, plays=do_plays, results=do_results, video=do_video, early=do_early, assets=do_assets, window=do_window)


# ====================================================================================================================================
# the list

class Job:
    """width: processes it keeps busy; limit: seconds on a quiet computer; alone: measures real time, runs when all others are done"""
    def __init__(self, name, kind, *args, width=1, limit=None, alone=False):
        self.name, self.kind, self.args, self.width, self.limit, self.alone = name, kind, [str(a) for a in args], width, limit, alone
        self.command = [sys.executable, ME, "--do", kind, *self.args]


def chunks(items, size): return [items[i:i + size] for i in range(0, len(items), size)]
def commas(items): return ",".join(str(i) for i in items)


def window_tests():
    text = open(os.path.join(HERE, "tools/check_window.py")).read()
    m = re.search(r"^TESTS = \[(.*?)\]", text, re.M | re.S)
    return re.findall(r"\w+", m[1]) if m else []


def jobs(a):
    pcb, out = a.pcb, a.out
    exe = os.path.join(HERE, pcb, "dkc2_headless")
    old = a.old or "-"
    w = min(2, a.jobs)                                              # processes inside one check
    found = [Job("rom rebuilt", "rom"), Job("results named", "results", out, pcb), Job("assets: catalogue", "assets", pcb, out, "catalogue")]
    scenarios = json.load(open(os.path.join(HERE, "cfg/scenarios.json")))
    scripted = [s for s in scenarios if ":" not in s and s not in ("random", "attract")] + ["goal:97", "goal:107"]
    tests = window_tests()
    untimed = [t for t in tests if t not in TIMING]
    if a.wide:
        # Only the readable C against the original, as wide as the recorded plays go: for the picture of what no comparison has run (docs/coverage.md).
        # Each part is a check of its own, so that a stop loses little; give each part its own --out and name them all to tools/coverage.py --from.
        found = []
        for seed in (1, 2, 3):
            found += [Job("ccheck: all C, levels %d-%d, seed %d" % (c[0], c[-1], seed), "ccheck", exe, out, "all_%d_s%d" % (c[0], seed), "all", commas(c), seed, 2500, 8, 0, "-", w, width=w) for c in chunks(LEVELS, 12)]
        found += [Job("ccheck: %s, 13 levels, seed 4, forced" % area, "ccheck", exe, out, area + "_spread", area, "spread", "4", 2500, 20, 20, "-", w, width=w) for area in AREAS]
        replays = sorted(n[:-9] for n in os.listdir(os.path.join(HERE, "build/lockstep")) if n.endswith("_1.replay") and not n.startswith("level"))
        replays += sorted("../scratch/%s/%s" % (d, n[:-9]) for d in a.more_replays.split(",") if d for n in os.listdir(os.path.join(HERE, "build/scratch", d)) if n.endswith("_1.replay"))
        found += [Job("ccheck: all C, scenarios %d/%d (%s..)" % (i + 1, len(chunks(replays, 8)), os.path.basename(c[0])), "ccheck", exe, out, "all_replays_%d" % i, "all", "-", "1", 2500, 8, 10, commas(c), w, width=w, limit=3000)
                  for i, c in enumerate(chunks(replays, 8))]
        return [j for j in found if not a.words or any(w in j.name for w in a.words)]
    if not a.long:
        found += [
            Job("unpack", "unpack", out, "3", 1500),
            Job("lockstep: levels, random, attract", "lockstep", exe, "random,attract,level:3,level:27,level:110", "1", 2400, 20, w, width=w),
            Job("lockstep: scenarios", "lockstep", exe, "start,pause,c_buy,boss", "1", 4000, 0, w, width=w),
            Job("lockstep: the stops", "lockstep", exe, "level:190", "5", 2600, 0, 1, 1), Job("lockstep: the stops, 191", "lockstep", exe, "level:191", "3", 2600, 0, 1, 1),
            Job("ccheck: all C, 13 levels", "ccheck", exe, out, "all_spread", "all", "spread", "1", 2500, 2, 0, "-", w, width=w),
            Job("plays: all C, 13 levels", "plays", exe, "spread", "1", 4000, w, width=w),
            Job("plays: all C, levels 6 and 191", "plays", exe, "6,191", "1", 4000, w, width=w),
            Job("video: title, 3 levels", "video", exe, "title,level:3,level:10,level:27", "1", w, width=w),
            Job("early: same", "early", exe, "same", "--levels", "3,7", "--seeds", "1", "--jobs", w, width=w),
            Job("assets: plays", "assets", pcb, out, "plays", "--levels", "3,27,110", "--seeds", "1", "--replays", "start_1,pause_1", "--jobs", w, width=w),
            Job("assets: player", "assets", pcb, out, "player", *(["--old=" + a.before_assets] if a.before_assets else []), *(["--plain=" + a.plain_assets] if a.plain_assets else []), *OLD_ASSET_PROGRAMS, limit=600),
        ]
        quick = [t for t in WINDOW_SHORT if t in tests]               # all of them: --long. A test of that list that is gone from check_window.py makes the check fail
        found += [Job("window: %d of %d tests" % (len(WINDOW_SHORT), len(tests)), "window", pcb, out, "quick", old, *WINDOW_SHORT, width=w, limit=600)]
    else:
        found += [Job("unpack", "unpack", out, "3,10,21,27,36,99,110,130,150", 1500)]
        for seed, frames, apu in ((1, 2400, 0), (2, 3000, 20)):
            found += [Job("lockstep: levels %d-%d, seed %d" % (c[0], c[-1], seed), "lockstep", exe, commas("level:%d" % l for l in c), seed, frames, apu, w, width=w) for c in chunks(LEVELS, 12)]
        found += [Job("lockstep: random, attract, seeds 1-3", "lockstep", exe, "random,attract", "1-3", 2400, 20, w, width=w)]
        found += [Job("lockstep: scenarios %s.." % c[0], "lockstep", exe, commas(c), "1", 4000, 0, w, width=w) for c in chunks(scripted, 6)]
        found += [Job("lockstep: the stops", "lockstep", exe, "level:190", "5", 2600, 0, 1, 1), Job("lockstep: the stops, 191", "lockstep", exe, "level:191", "3", 2600, 0, 1, 1)]
        found += [Job("ccheck: all C, levels %d-%d" % (c[0], c[-1]), "ccheck", exe, out, "all_%d" % c[0], "all", commas(c), "1", 2500, 8, 0, "-", w, width=w) for c in chunks(LEVELS, 12)]
        found += [Job("ccheck: %s, 13 levels, seed 2" % area, "ccheck", exe, out, area + "_spread", area, "spread", "2", 2500, 20, 20, "-", w, width=w) for area in AREAS]
        found += [Job("ccheck: %s, scenarios" % area, "ccheck", exe, out, area + "_replays", area, "-", "1", 2500, 8, 10, "all", w, width=w) for area in AREAS]
        found += [Job("plays: all C, levels %d-%d, seeds 1-2" % (c[0], c[-1]), "plays", exe, commas(c), "1-2", 2500, w, width=w) for c in chunks(LEVELS, 12)]
        found += [Job("plays: %s alone, 13 levels" % area, "plays", exe, "spread", "3", 4000, w, area, width=w) for area in AREAS]
        found += [Job("video: levels %d-%d" % (c[0], c[-1]), "video", exe, commas("level:%d" % l for l in c), "1", w, width=w) for c in chunks(LEVELS, 12)]
        found += [Job("video: title, attract, random", "video", exe, "title,attract,random,intro", "1-2", w, width=w),
                  Job("video: scenarios", "video", exe, commas(s for s in scripted if "SRAM_FROM" not in scenarios.get(s, {})), "1", w, width=w, limit=3000)]
        found += [Job("early: same, all kinds", "early", exe, "same", "--levels", "kinds", "--seeds", "1-2", "--jobs", w, width=w),
                  Job("early: press", "early", exe, "press", "--levels", "3,7", "--jobs", w, width=w)]
        found += [Job("assets: plays %d/8" % i, "assets", pcb, out, "plays", "--levels", "all", "--seeds", "1", "--replays", "all", "--part", "%d/8" % i, "--jobs", w, width=w) for i in range(1, 9)]
        found += [Job("assets: plays with the C %d/4" % i, "assets", pcb, out, "plays", "--native", "--levels", "all", "--seeds", "1", "--part", "%d/4" % i, "--jobs", w, width=w) for i in range(1, 5)]
        found += [Job("assets: player", "assets", pcb, out, "player", *(["--old=" + a.before_assets] if a.before_assets else []), *(["--plain=" + a.plain_assets] if a.plain_assets else []), *OLD_ASSET_PROGRAMS, limit=600)]
        found += [Job("window: %d/6" % (i + 1), "window", pcb, out, "g%d" % i, old, *untimed[i::6], width=w) for i in range(6)]
        found += [Job("packages: audit", "audit", limit=900), Job("packages: made and tried", "packages", a.area or "-", "--jobs", w, width=w, limit=3000)]
    found += [Job("window: " + t, "window", pcb, out, t, old, t, alone=True, limit=600) for t in tests if t in TIMING]
    if not tests: found.append(Job("window: no list of tests", "window", pcb, out, "none", old))
    return [j for j in found if not a.words or any(w in j.name for w in a.words)]


# ====================================================================================================================================
# the runner

def places():
    free = int(re.search(r"MemAvailable:\s+(\d+)", open("/proc/meminfo").read())[1]) // 1024
    return 2 if free < 3000 else max(2, min(8, int(os.cpu_count() - os.getloadavg()[0]) // 2))


def patience_now(): return max(1, min(10, math.ceil(1 + 2 * os.getloadavg()[0] / os.cpu_count())))


def stale(pcb):
    """what the programs were built from, and whether they are older than that -> lines"""
    lines, base = [], os.path.join(HERE, pcb)
    def differ(a, b):
        names = []
        for d in ("c", "pc/src"):
            both = set(os.listdir(os.path.join(a, d)) if os.path.isdir(os.path.join(a, d)) else []) | set(os.listdir(os.path.join(b, d)) if os.path.isdir(os.path.join(b, d)) else [])
            for f in sorted(both):
                if not f.endswith((".c", ".h")) or f == "native_table.c": continue
                x, y = os.path.join(a, d, f), os.path.join(b, d, f)
                if not (os.path.exists(x) and os.path.exists(y) and open(x, "rb").read() == open(y, "rb").read()): names.append(d + "/" + f)
        return names
    staged = os.path.join(base, "s")
    if not os.path.isdir(staged): return ["WARNING %s/s is missing: nothing was built there (make pc PCB=%s)" % (pcb, pcb)]
    tree, good = differ(staged, HERE), differ(staged, os.path.join(HERE, "build/good")) if os.path.isdir(os.path.join(HERE, "build/good")) else None
    show = lambda names: "%d files differ (%s%s)" % (len(names), " ".join(names[:5]), " .." if len(names) > 5 else "")
    lines.append("the programs in %s are built from: %s" % (pcb, "the tree as it is now" if not tree else "the published state (build/good); from the tree " + show(tree) if good == []
                 else "WARNING not the tree (%s); there is no build/good to compare with" % show(tree) if good is None
                 else "WARNING neither the tree (%s) nor the published state (%s)" % (show(tree), show(good))))
    sources = [os.path.join(staged, d, f) for d in ("c", "pc/src") for f in os.listdir(os.path.join(staged, d))]
    for d in ("build/pc/gen", "pc/3rd/lakesnes"):
        if os.path.isdir(os.path.join(HERE, d)): sources += [os.path.join(HERE, d, f) for f in os.listdir(os.path.join(HERE, d)) if f.endswith((".c", ".h"))]
    for name in ("dkc2_headless", "dkc2", "watch/dkc2_headless"):
        p = os.path.join(base, name)
        if not os.path.exists(p): lines.append("WARNING %s/%s is missing: the checks that need it will FAIL" % (pcb, name)); continue
        src = sources if not name.startswith("watch") else [os.path.join(base, "watch/s", d, f) for d in ("c", "pc/src") for f in os.listdir(os.path.join(base, "watch/s", d))] if os.path.isdir(os.path.join(base, "watch/s/c")) else []
        newer = [s for s in src if os.path.getmtime(s) > os.path.getmtime(p)]
        if newer: lines.append("WARNING %s/%s is older than %d of its sources (%s ..): build it again" % (pcb, name, len(newer), os.path.relpath(newer[0], HERE)))
        if name.startswith("watch") and os.path.isdir(os.path.join(base, "watch/s")):
            other = differ(os.path.join(base, "watch/s"), staged)
            if other: lines.append("WARNING %s/watch is built from other sources than %s: %s" % (pcb, pcb, show(other)))
    return lines


running = set()


def kill(p):
    """the process and all it started: each job is a process group of its own"""
    try: os.killpg(p.pid, signal.SIGKILL)
    except (ProcessLookupError, PermissionError): pass


def stop_everything(*_):
    for p in list(running): kill(p)
    os._exit(130)


def output_of(out, job): return os.path.join(out, re.sub(r"\W+", "_", job.name).strip("_") + ".txt")


def run(job, a):
    """-> passed, things compared, what to say, seconds, seconds of processor time, output"""
    started, path, late = time.time(), output_of(a.out, job), []
    limit = (min(job.limit or a.limit, a.limit) if a.limit_given else job.limit or a.limit) * a.patience   # --limit: no check gets longer than that
    with open(path, "wb") as f:
        p = subprocess.Popen(job.command, stdin=subprocess.DEVNULL, stdout=f, stderr=subprocess.STDOUT, cwd=HERE, env=quiet_env(CHECK_PATIENCE=a.patience), start_new_session=True)
    running.add(p)
    timer = threading.Timer(limit, lambda: (late.append(1), kill(p))); timer.start()
    _, status, used = os.wait4(p.pid, 0)
    timer.cancel(); running.discard(p); kill(p)                       # nothing it started may stay behind
    code = p.returncode = os.waitstatus_to_exitcode(status)
    text = open(path, "rb").read().decode(errors="replace")
    ok, things, said = verdict(code, text)
    if late: ok, said = False, "stopped after %d s, no result; until then: %s" % (limit, said)
    return ok, things, said, time.time() - started, used.ru_utime + used.ru_stime, text


def busy_now():
    """-> load of the last minute, processes that want a processor at this moment (this one not counted)"""
    f = open("/proc/loadavg").read().split()
    return float(f[0]), int(f[3].split("/")[0]) - 1


class Watch(threading.Thread):
    """how busy the computer is while a test of time runs: the highest load, and the highest number of busy processes other than the test's own"""
    def __init__(self, own=2):
        super().__init__(daemon=True); self.load, self.busy, self.own, self.done = busy_now()[0], 0, own, threading.Event()
    def run(self):
        while not self.done.wait(0.5):
            l, b = busy_now(); self.load, self.busy = max(self.load, l), max(self.busy, b - self.own)
    def end(self):
        self.done.set(); self.join(); self.load = max(self.load, busy_now()[0])
        cpus = os.cpu_count()
        return self.load > QUIET_LOAD * cpus or self.busy > QUIET_BUSY * cpus, "load %.1f, at most %d other busy processes, %d processors" % (self.load, max(self.busy, 0), cpus)


def disturbed(job, text):
    """May the load be the reason why this test of time failed? Not if the test never measured (it broke, or its program said nothing), and not if it says
    itself that nothing came late: check_window's pace counts the frames that were much too late, and a wrong pace with none of them late is the program's."""
    lines = re.findall(r"^FAILED +\w+ +([\d.]+) s +(.*)$", text, re.M)
    if not lines or any("the test itself" in words or float(seconds) < 3 for seconds, words in lines): return False
    late = [int(n) for _, words in lines for n in re.findall(r"much too late (\d+) times", words)]
    if "pace" in job.args and late and not any(late): return False
    return True


def verdict(code, text):
    """Passed = status 0 and a RESULT line that says ok with a number above 0. Everything else has failed, whatever else was printed."""
    m = re.findall(r"^RESULT (ok|FAILED) \| (\d+) ([^|]*) \| (.*)$", text, re.M)
    if not m:
        last = [l for l in text.strip().split("\n") if l.strip()]
        return False, 0, "no result (status %d): %s" % (code, last[-1].strip()[:140] if last else "said nothing")
    word, n, unit, words = m[-1]
    ok = word == "ok" and code == 0 and int(n) > 0
    said = "%s %s%s" % (n, unit.strip(), "; " + words.strip() if words.strip() else "")
    if not ok and word == "ok": said += " (status %d)" % code
    return ok, int(n), said


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("words", nargs="*"); ap.add_argument("--long", action="store_true"); ap.add_argument("--list", action="store_true")
    ap.add_argument("--wide", action="store_true"); ap.add_argument("--more-replays", default="")
    ap.add_argument("--pcb", default="build/pc"); ap.add_argument("--jobs", type=int); ap.add_argument("--patience", type=int)
    ap.add_argument("--limit", type=int); ap.add_argument("--out"); ap.add_argument("--old"); ap.add_argument("--before-assets"); ap.add_argument("--plain-assets"); ap.add_argument("--area", default="")
    a = ap.parse_args()
    a.pcb = os.path.relpath(os.path.abspath(a.pcb), HERE)
    a.out = os.path.abspath(a.out or os.path.join(HERE, "build/check_all_wide" if a.wide else "build/check_all_long" if a.long else "build/check_all"))
    a.limit_given = a.limit is not None
    a.jobs, a.patience, a.limit = a.jobs or places(), a.patience or patience_now(), a.limit or (1500 if a.long or a.wide else 300)
    if a.old is None and os.path.exists(os.path.join(HERE, "build/ref/dkc2")): a.old = os.path.join(HERE, "build/ref/dkc2")
    if a.old: a.old = os.path.abspath(a.old)
    if a.before_assets is None and os.path.exists(os.path.join(HERE, "build/before_assets/dkc2")): a.before_assets = os.path.join(HERE, "build/before_assets/dkc2")
    if a.before_assets: a.before_assets = os.path.abspath(a.before_assets)
    if a.plain_assets is None: a.plain_assets = next((p for p in (os.path.join(HERE, d, "dkc2_headless") for d in ("build/plain_assets", "build/checks_old/plain")) if os.path.exists(p)), None)
    if a.plain_assets: a.plain_assets = os.path.abspath(a.plain_assets)
    todo = jobs(a)
    if a.list:
        for j in todo: print("%-44s %s %s" % (j.name, j.kind, " ".join(os.path.relpath(c, HERE) if c.startswith("/") else c for c in j.args)))
        return 0
    if not os.path.exists(ROM): print("missing: baserom/game.sfc (the game's ROM)"); return 2
    if not todo: print("no check has such a name; see --list"); return 2
    os.makedirs(a.out, exist_ok=True)
    signal.signal(signal.SIGINT, stop_everything); signal.signal(signal.SIGTERM, stop_everything)
    began = time.time()
    print("%s  %s list, %d checks; load %.0f on %d processors: %d at a time, patience %d, limit %d s x %d" % (time.strftime("%Y-%m-%d %H:%M"), "wide" if a.wide else "long" if a.long else "short", len(todo),
          os.getloadavg()[0], os.cpu_count(), a.jobs, a.patience, a.limit, a.patience), flush=True)
    notes = stale(a.pcb)
    for l in notes: print(l, flush=True)
    times_file = os.path.join(a.out, "times.json")
    try: times = json.load(open(times_file))
    except (OSError, ValueError): times = {}
    todo.sort(key=lambda j: (j.alone, -times.get(j.name, [30])[0]))                # the longest first, as measured last time; those that measure time last
    changed, free, results, total = threading.Condition(), [a.jobs], {}, len(todo)
    record, quiet = [], {}
    def work(job):
        tries, judged, loud, measured = [], True, False, []
        if job.alone:                                                 # what this command itself ran until now still counts in the load of the last minute
            until = quiet.setdefault("until", time.time() + QUIET_WAIT)   # one wait for all of them: if the load is other people's it will not fall
            while busy_now()[0] > QUIET_LOAD * os.cpu_count() and time.time() < until: time.sleep(2)
        for attempt in range(3 if job.alone else 1):                  # a measurement of real time on a busy computer may be repeated twice; every try is told
            watch = Watch(); watch.start()
            try: ok, things, said, seconds, cpu, text = run(job, a)
            except Exception as e: ok, things, said, seconds, cpu, text = False, 0, "could not be run: %s" % e, 0, 0, ""
            high, how = watch.end()
            loud |= high
            measured.append(disturbed(job, text))
            tries.append(said + (" [%s]" % how if job.alone else ""))
            if ok or "is missing" in said or not measured[-1]: break       # a failure that the load cannot explain is not tried again
        if len(tries) > 1: said = "%s try: %s; before: %s" % (("1st", "2nd", "3rd")[len(tries) - 1], tries[-1], " / ".join(t[:160] for t in tries[:-1]))
        elif job.alone: said = tries[-1]
        if job.alone and not ok and loud and all(measured) and "is missing" not in said and "no result" not in said and "stopped after" not in said:
            judged, said = False, "load too high, not judged: " + said   # a missing program, a crash, a hang, or a wrong value measured without disturbance is a failure at any load
        word = "PASS" if ok else "FAIL" if judged else "NOT JUDGED"
        with changed:
            free[0] += min(job.width, a.jobs) if not job.alone else a.jobs
            results[job.name] = ok if judged else None; times[job.name] = [round(seconds, 1), round(cpu, 1)]
            record.append(dict(name=job.name, kind=job.kind, args=job.args, passed=ok, judged=judged, things=things, said=said, seconds=round(seconds, 1), cpu=round(cpu, 1),
                               ended=time.strftime("%Y-%m-%d %H:%M"), output=os.path.relpath(output_of(a.out, job), HERE)))
            print("%s %3d/%d %-42s %5.0f s  %s" % (word, len(results), total, job.name, seconds, said), flush=True)
            if not ok:
                lines = [l for l in text.split("\n") if re.search(r"FAIL|differ\b|differs|DIFF|rror|BROKEN|missing|Traceback", l) and not re.match(r"RESULT|PASS|NODATA|FORCED|WEAK|ok\b|buttons ok", l)] or text.strip().split("\n")[-6:]
                print("".join("       | %s\n" % l[:220] for l in lines[:6]) + "       (all of it: %s)" % os.path.relpath(output_of(a.out, job), HERE), flush=True)
            changed.notify_all()
    threads = []
    with changed:
        while todo:
            # those that measure time wait until nothing else runs, and then have the computer to themselves, as far as this program can give it
            job = next((j for j in todo if (free[0] == a.jobs if j.alone else min(j.width, a.jobs) <= free[0])), None)
            if job is None or (job.alone and any(not j.alone for j in todo)):
                job = next((j for j in todo if not j.alone and min(j.width, a.jobs) <= free[0]), None)
            if job is None: changed.wait(); continue
            todo.remove(job); free[0] -= a.jobs if job.alone else min(job.width, a.jobs)
            t = threading.Thread(target=work, args=(job,), daemon=True); t.start(); threads.append(t)
    for t in threads:
        while t.is_alive(): t.join(1)
    json.dump(times, open(times_file, "w"), indent=0)
    failed, unjudged = sorted(n for n, ok in results.items() if ok is False), sorted(n for n, ok in results.items() if ok is None)
    last = "%s: %d checks, %d passed, %d failed%s, %d not judged because of the load%s, %d s, load %.0f" % ("FAILED" if failed else "NOT ALL JUDGED" if unjudged else "ALL PASSED", len(results),
           sum(ok is True for ok in results.values()), len(failed), " (" + ", ".join(failed) + ")" if failed else "", len(unjudged), " (" + ", ".join(unjudged) + ")" if unjudged else "", time.time() - began, os.getloadavg()[0])
    json.dump(dict(list="wide" if a.wide else "long" if a.long else "short", pcb=a.pcb, began=time.strftime("%Y-%m-%d %H:%M", time.localtime(began)), ended=time.strftime("%Y-%m-%d %H:%M"), words=a.words,
                   jobs=a.jobs, patience=a.patience, notes=notes, last=last, checks=sorted(record, key=lambda r: r["name"])), open(os.path.join(a.out, "results.json"), "w"), indent=1)
    print(last)
    return 1 if failed else 3 if unjudged else 0


if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--patient": patient(int(sys.argv[2]), sys.argv[3], sys.argv[4:])
    elif len(sys.argv) > 2 and sys.argv[1] == "--do": DO[sys.argv[2]](*sys.argv[3:]); result(False, 0, "things", "the check ended without a result")
    else: sys.exit(main())
