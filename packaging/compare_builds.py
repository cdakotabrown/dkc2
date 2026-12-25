#!/usr/bin/env python3
"""Is the game the same whatever compiles it?   packaging/compare_builds.py [--frames 1500] [--seeds 2] [--levels 3,20] [--builds gcc,clang] [--area NAME]

Builds dkc2_headless (`make pc`) with gcc, clang, gcc with unsigned `char` (as on ARM), gcc with the address and undefined
behaviour sanitizers, and MinGW (run under Wine: that is not a test on Windows); whatever is not installed is named and left
out. Each build plays the same plays, and all it prints must be the same as the first build's, line for line:
  BUTTONS (the keys of each pad read), MEM (work memory, and the sound that was made, at each picture), PIC (each picture),
  LS (all memory of console and sound CPU every 50 logic frames).
Plays: the demonstrations, and levels with random buttons, with the original's timing (--parity); the same levels with the
readable C in place of the translated code (--enhanced, NATIVE=1); a saved state loaded 300 frames later (STATE_TEST); and
the asset files written from the ROM (--import), which must be the same files, and a play from them.
The sanitizers must have nothing to say. They watch pc/src, c/ and LakeSnes; the translated code (build/pc/gen) is compiled
without them, as for players (with them it takes hours to compile). So a build that shares compiler and flags with another
takes over its objects of the translated code: sanitizers from gcc, gcc from build/release-linux, windows from
build/release-windows (make_packages.py), if they are newer than their sources and the headers are the same.

After umihara-kawase/packaging/compare_builds.py (same author, MIT)."""
import argparse, glob, hashlib, os, re, shutil, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(HERE)
os.environ["TMPDIR"] = tempfile.tempdir = os.path.join(TOP, "build/scratch/release/tmp")     # /tmp can be memory, and small
os.makedirs(tempfile.tempdir, exist_ok=True)
FLAGS = "-fno-strict-aliasing -fwrapv -ffile-prefix-map=%s=." % TOP
CFLAGS, GENFLAGS = "-O2 -Wall -Wno-unused " + FLAGS, "-O1 -w " + FLAGS
MINGW = os.path.join(TOP, "build/mingw-root/usr/bin/x86_64-w64-mingw32-gcc-posix")
BUILDS = {                                            # name: (compiler, what make gets beside it, whose translated code it can take over)
    "gcc": ("gcc", ["PC_CC=gcc"], "build/release-linux"),
    "clang": ("clang", ["PC_CC=clang"], None),
    "unsigned-char": ("gcc", ["PC_CC=gcc -funsigned-char"], None),
    "sanitizers": ("gcc", ["PC_CC=packaging/linux/cc_sanitize.sh", "PC_CFLAGS=-O1 -g -Wall -Wno-unused " + FLAGS], "build/compare/gcc"),
    "windows": (MINGW, ["PC_CC=%s -static" % MINGW, "PC_DEFS=-D__USE_MINGW_ANSI_STDIO=1"], "build/release-windows"),
}
GEN = "game_[0-9][0-9].o", "game_table.o", "interp.o"


def take_over(folder, other, area, log):
    """the objects of the translated code from a build with the same compiler and flags"""
    subprocess.run([sys.executable, "tools/stage.py", folder] + ([area] if area else []), cwd=TOP, stdout=subprocess.DEVNULL, check=True)
    theirs = [o for g in GEN for o in glob.glob(os.path.join(TOP, other, "obj", g))]
    same = all(os.path.exists(os.path.join(TOP, other, "s/pc/src", h)) and
               open(os.path.join(TOP, other, "s/pc/src", h), "rb").read() == open(os.path.join(TOP, folder, "s/pc/src", h), "rb").read() for h in ("cpu.h", "snes.h"))
    newest = max(os.path.getmtime(f) for f in glob.glob(os.path.join(TOP, "build/pc/gen/*.c")))
    if len(theirs) != 26 or not same or min(os.path.getmtime(o) for o in theirs) < newest:
        log.append("compiles the translated code itself (%s: %d objects, headers %s)" % (other, len(theirs), "the same" if same else "different"))
        return
    os.makedirs(os.path.join(TOP, folder, "obj"), exist_ok=True)
    for o in theirs:
        mine = os.path.join(TOP, folder, "obj", os.path.basename(o))
        if not os.path.exists(mine) or open(mine, "rb").read() != open(o, "rb").read():
            shutil.copyfile(o, mine)
        os.utime(mine)
    log.append("translated code as compiled for " + other)


def build(name, area, jobs):
    """None, or why there is no such build"""
    compiler, more, other = BUILDS[name]
    folder, log = "build/compare/" + name, []
    if not shutil.which(compiler):
        return "no " + os.path.basename(compiler), log
    if name == "windows" and not shutil.which("wine"):
        return "no Wine", log
    if other and os.path.isdir(os.path.join(TOP, other, "obj")):
        take_over(folder, other, area, log)
    command = ["make", "-j%d" % jobs, "pc", "PCB=" + folder, "AREA=" + area, "PC_CFLAGS=" + CFLAGS, "PC_GENFLAGS=" + GENFLAGS] + more
    p = subprocess.run(command, cwd=TOP, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace")
    if p.returncode:
        print(p.stdout[-3000:])
        return "does not build", log
    warnings = sorted(set(re.findall(r"^\S+:\d+:\d+: warning: .*", p.stdout, re.M)))
    if warnings:
        log.append("%d warnings, the first: %s" % (len(warnings), warnings[0][:200]))
    return None, log


def program(name):
    exe = os.path.join(TOP, "build/compare/%s/dkc2_headless" % name)
    return ["wine", exe + ".exe"] if name == "windows" else [exe]


def start(name, arguments, env, limit):
    """what it printed (without the sanitizers' words), and those words"""
    e = {k: v for k, v in os.environ.items() if k not in ("DISPLAY", "WAYLAND_DISPLAY") and not k.startswith("NATIVE")}
    e.update(WINEDEBUG="-all", WINEPREFIX=os.path.join(TOP, "build/wine"), ASAN_OPTIONS="detect_leaks=0:detect_stack_use_after_return=0",
             UBSAN_OPTIONS="print_stacktrace=1", **env)
    try:
        p = subprocess.run(program(name) + arguments, cwd=TOP, env=e, timeout=limit, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, errors="replace")
    except subprocess.TimeoutExpired:
        return "FAILED: still running after %d s" % limit, []
    said = {re.sub(r"0x[0-9a-f]+", "X", l.strip()) for l in p.stderr.splitlines() if "runtime error" in l or "AddressSanitizer" in l or "SUMMARY" in l}
    if p.returncode:
        return "FAILED: exit status %d: %s" % (p.returncode, (p.stderr or p.stdout)[-600:]), said
    out = "\n".join(l.strip() for l in p.stdout.splitlines())
    state = re.findall(r"state test: (?:OK|FAIL).*", p.stderr)
    return out + "".join("\n" + s for s in state), said


def tree(folder):
    h, n = hashlib.sha1(), 0
    for d, folders, files in os.walk(folder):
        folders.sort()
        for f in sorted(files):
            n += 1
            h.update(os.path.relpath(os.path.join(d, f), folder).replace(os.sep, "/").encode() + b"\0" + open(os.path.join(d, f), "rb").read())
    return "%d files %s" % (n, h.hexdigest())


def assets(name, rom, temp, frames, limit):
    folder = os.path.join(temp, name + " assets")
    text, said = start(name, ["--import", rom, folder], {}, limit)
    if text.startswith("FAILED") or not os.path.isdir(folder):
        return "FAILED: --import: " + text, said
    play, more = start(name, ["--parity", folder], dict(FRAMES=str(frames), HASH_EVERY="50", MEMORY="1"), limit)
    return (play if play.startswith("FAILED") else tree(folder) + "\n" + play), set(said) | set(more)


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--rom", default="baserom/game.sfc")
    ap.add_argument("--frames", type=int, default=1500, help="pictures for each play")
    ap.add_argument("--seeds", type=int, default=2)
    ap.add_argument("--levels", default="3,20")
    ap.add_argument("--jobs", type=int, default=2, help="processes at once")
    ap.add_argument("--limit", type=int, default=600, help="seconds for each play")
    ap.add_argument("--area", default="", help="as for make_packages.py")
    ap.add_argument("--builds", default=",".join(BUILDS))
    a = ap.parse_args()
    ok, names = True, []
    for name in a.builds.split(","):                   # one after the other: each uses --jobs compilers
        problem, log = build(name, a.area, a.jobs)
        for l in log:
            print("%-14s %s" % (name, l), flush=True)
        if problem:
            print("%-14s NOT TESTED: %s" % (name, problem), flush=True)
            ok &= problem.startswith("no ")
        else:
            names.append(name)
    if not names:
        sys.exit("nothing was built")
    first = names[0]
    common = dict(HASH_EVERY="50", PICTURES="1", MEMORY="1", FRAMES=str(a.frames))
    plays = {"demonstrations": (["--parity", a.rom], common)}
    for level in a.levels.split(","):
        for seed in range(1, a.seeds + 1):
            who = dict(common, LEVEL=level, SEED=str(seed))
            plays["level %s seed %d" % (level, seed)] = (["--parity", a.rom], who)
            plays["level %s seed %d, readable C" % (level, seed)] = (["--enhanced", a.rom], dict(who, NATIVE="1"))
    plays["level %s, state" % a.levels.split(",")[0]] = (["--parity", a.rom], dict(LEVEL=a.levels.split(",")[0], SEED="1", FRAMES="4000", STATE_TEST="900,300"))
    with tempfile.TemporaryDirectory() as temp, ThreadPoolExecutor(a.jobs) as pool:
        jobs = {(n, run): pool.submit(start, n, *plays[run], a.limit) for run in plays for n in names}
        jobs.update({(n, "asset files"): pool.submit(assets, n, a.rom, temp, a.frames, a.limit) for n in names})
        for name in names:
            bad, said, lines = [], set(), 0
            runs = [run for n, run in jobs if n == name]
            for run in runs:
                got, words = jobs[name, run].result()
                want = jobs[first, run].result()[0]
                said |= set(words)
                lines += got.count("\n") + 1
                if got.startswith("FAILED") or "state test: FAIL" in got:
                    bad.append("%s: %s" % (run, got[-600:]))
                elif "state" in run and "state test: OK" not in got:
                    bad.append("%s: the state was never loaded" % run)
                elif "state" not in run and got.count("\n") < 20:
                    bad.append("%s: printed only %d lines" % (run, got.count("\n") + 1))
                elif got != want:
                    mine, theirs = got.splitlines(), want.splitlines()
                    at = next((i for i, (x, y) in enumerate(zip(mine, theirs)) if x != y), min(len(mine), len(theirs)))
                    bad.append("%s: not the same as with %s from line %d of %d: %s" % (run, first, at + 1, len(theirs), (mine[at] if at < len(mine) else "(ends)")[:60]))
            ok &= not bad and not said
            print("%-14s %s: %d plays, %d lines compared with %s%s" % (name, "FAILED" if bad else "the same, but THE SANITIZERS SPOKE" if said else "ok", len(runs), lines, first,
                                                                 "" if name != "windows" else " (under Wine, not on Windows)"), flush=True)
            for l in bad + sorted(said)[:60]:
                print("    " + l)
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
