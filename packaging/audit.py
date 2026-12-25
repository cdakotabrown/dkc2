#!/usr/bin/env python3
"""Could the project be published as it stands?   packaging/audit.py [--rom FILE] [-v]

Looks at every file git would take (tracked, and untracked that .gitignore does not exclude; nothing is changed, no git
command that writes) for what must not leave this computer, and prints one line for each finding:

  ROM       32 bytes in a row that are also in the ROM (rom_check.py), in the file as it is, or in its numbers: rows of
            numbers in a text (0x12, $12, 18 ...; as bytes, as words and as 3 bytes each) and long strings of hex digits
  TABLE     an array of 8 or more plain numbers in a C file that also stands in the ROM, as bytes or as words (shorter
            than 32 bytes, so not a ROM finding; to be looked at: a table copied from the game, or constants of its code?)
  GAME FILE a picture, sound, archive, program, saved state or dump, by its first bytes or its ending; any file that is not text
  PRIVATE   a path of this computer, the user's or the computer's name, a name or address from git's settings
  EMAIL     any email address (those in other people's licences are listed apart)
  REPO      a line that names a public repository or account (listed for the user; nothing is changed)
  ORIGIN    a file with somebody's copyright or licence words in it, and a source folder of others without a licence file
  LICENCE   a part that is linked in and has no line in licences/README.md; no LICENSE of the project itself
  IGNORED   what .gitignore keeps out, by folder, to see that the game's files are among them

Exit status 1 if there is a ROM, GAME FILE or PRIVATE finding."""
import argparse, collections, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOP = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import rom_check
from make_packages import private_words, EMAIL, PATHS

MAGIC = [(b"\x89PNG", "PNG picture"), (b"RIFF", "RIFF (WAV?)"), (b"PK\3\4", "zip archive"), (b"\x1f\x8b", "gzip"), (b"7z\xbc\xaf", "7z archive"),
         (b"\x7fELF", "program (ELF)"), (b"MZ", "program (exe)"), (b"DKC2 state", "saved state"), (b"GIF8", "GIF picture"), (b"\xff\xd8\xff", "JPEG picture"),
         (b"BM", "BMP picture?"), (b"P6\n", "PPM picture"), (b"OggS", "Ogg sound"), (b"fLaC", "FLAC sound"), (b"ID3", "MP3 sound"), (b"SNES-SPC700", "SPC sound"),
         (b"\x93NUMPY", "numpy array")]
ENDINGS = (".sfc .smc .fig .swc .srm .state .png .bmp .gif .jpg .jpeg .ppm .wav .ogg .mp3 .flac .spc .brr .bin .dat .dump .cap .pak .zip .7z .gz .xz "
           ".npz .npy .o .a .so .exe .dll .mmo .msm .mss .cdl").split()
NUMBER = re.compile(r"(?:0[xX]|\$)([0-9A-Fa-f]{1,8})\b|\b(\d{1,10})\b")
ROW = re.compile(r"(?:(?:0[xX]|\$)[0-9A-Fa-f]{1,8}|\b\d{1,10})(?:[uUlL]*[\s,;{}]+(?:(?:0[xX]|\$)[0-9A-Fa-f]{1,8}|\d{1,10})){15,}")
HEX = re.compile(r"(?<![0-9A-Fa-f])(?:[0-9A-Fa-f]{2}){32,}(?![0-9A-Fa-f])")
DUMP = re.compile(r"(?<![0-9A-Fa-f$x])[0-9A-Fa-f]{2}(?:[\s,;|:\-]+(?:[0-9A-Fa-f]{4,8}[:\s|]+)?[0-9A-Fa-f]{2}(?![0-9A-Fa-f])){31,}")      # a hex dump: pairs with something between them, perhaps an address before each line
WORDS = re.compile(r"(?i:\bcopyright\b|\(c\)\s*(19|20)\d\d|licen[cs]ed? under|all rights reserved|permission is hereby granted|public domain)|\bL?GPL\b|SPDX")
ARRAY = re.compile(r"(\w+)\s*((?:\[[^\]]*\])+)\s*=\s*\{([^{};]*)\}")
REPO = re.compile(r"(?i)github\.com|gitlab\.com|codeberg\.org|bitbucket\.org|sourceforge|\bgist\b")


def files():
    out = subprocess.run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"], cwd=TOP, stdout=subprocess.PIPE, check=True).stdout
    return sorted(f for f in out.decode().split("\0") if f and os.path.isfile(os.path.join(TOP, f)))


def line_of(text, at):
    return text.count("\n", 0, at) + 1


def numbers_as_bytes(row):
    """the numbers of one row as bytes, as 16-bit words and as 24-bit values, whichever they fit into"""
    values = [int(h, 16) if h else int(d) for h, d in NUMBER.findall(row)]
    for size in 1, 2, 3, 4:
        if all(v < 1 << (8 * size) for v in values):
            yield "numbers as %d byte%s each" % (size, "" if size == 1 else "s"), b"".join(v.to_bytes(size, "little") for v in values)
            if size > 1:
                yield "numbers as %d bytes each, high byte first" % size, b"".join(v.to_bytes(size, "big") for v in values)
            return


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--rom", default=os.path.join(TOP, "baserom/game.sfc"))
    ap.add_argument("-v", action="store_true", help="name every file that was read")
    a = ap.parse_args()
    rom = rom_check.Rom(open(a.rom, "rb").read())
    private = sorted(private_words())
    names = files()
    found = collections.Counter()
    def tell(kind, text):
        found[kind] += 1
        print("%-9s %s" % (kind, text))
    rows = digits = 0
    for name in names:
        data = open(os.path.join(TOP, name), "rb").read()
        if a.v:
            print("          read %s, %d bytes" % (name, len(data)))
        rom_check.check_bytes(rom, name, data, lambda t: tell("ROM", t))
        for magic, what in MAGIC:
            if data.startswith(magic):
                tell("GAME FILE", "%s: %s" % (name, what))
        if name.lower().endswith(tuple(ENDINGS)):
            tell("GAME FILE", "%s: its ending" % name)
        try:
            text = data.decode("utf-8")
            if "\0" in text:
                raise ValueError
        except ValueError:
            tell("GAME FILE", "%s: not a text file" % name)
            text = data.decode("latin-1")
        for m in ROW.finditer(text):
            rows += 1
            for how, as_bytes in numbers_as_bytes(m.group()):
                rom_check.check_bytes(rom, "%s:%d (%s)" % (name, line_of(text, m.start()), how), as_bytes, lambda t: tell("ROM", t))
        for m in HEX.finditer(text):
            digits += 1
            rom_check.check_bytes(rom, "%s:%d (hex digits)" % (name, line_of(text, m.start())), bytes.fromhex(m.group()), lambda t: tell("ROM", t))
        for m in DUMP.finditer(text):
            digits += 1
            pairs = re.findall(r"(?<![0-9A-Fa-f])[0-9A-Fa-f]{2}(?![0-9A-Fa-f])", m.group())
            rom_check.check_bytes(rom, "%s:%d (hex dump)" % (name, line_of(text, m.start())), bytes.fromhex("".join(pairs)), lambda t: tell("ROM", t))
        if name.endswith((".c", ".h")):
            for m in ARRAY.finditer(text):
                items = [i.strip() for i in re.sub(r"/\*.*?\*/", "", m.group(3), flags=re.S).split(",") if i.strip()]
                try:
                    values = [int(i.rstrip("uUlL"), 0) for i in items]
                except ValueError:
                    continue                          # names and sums: not a plain table
                for size in 1, 2:
                    if len(values) * size < 8 or any(not -(1 << 8 * size - 1) <= v < 1 << 8 * size for v in values):
                        continue
                    as_bytes = b"".join((v & (1 << 8 * size) - 1).to_bytes(size, "little") for v in values)
                    at = rom.data.find(as_bytes)
                    if at >= 0 and not rom_check.trivial(as_bytes + as_bytes):
                        tell("TABLE", "%s:%d: %s, %d numbers as %s are ROM offset $%X (%d times in the ROM)" % (name, line_of(text, m.start()), m.group(1), len(values),
                                      "bytes" if size == 1 else "words", at, rom.data.count(as_bytes)))
        low = text.lower()
        for word in private:
            at = low.find(word.lower())
            if at >= 0:
                tell("PRIVATE", "%s:%d: %s (%d times)" % (name, line_of(text, at), word, low.count(word.lower())))
        for path in sorted({m.group().decode(errors="replace") for m in PATHS.finditer(data)}):
            tell("PRIVATE", "%s:%d: %s" % (name, line_of(text, text.find(path)), path))
        licence = bool(re.search(r"(?i)(^|/)(licen[cs]e|copying|copyright)[^/]*$", name)) or name.startswith("licences/")
        for address in sorted({m.group().decode() for m in EMAIL.finditer(data)}):
            if not address.endswith((".png", ".h", ".c")):
                tell("EMAIL", "%s:%d: %s%s" % (name, line_of(text, text.find(address)), address, " (in a licence text)" if licence else ""))
        for n, line in enumerate(text.splitlines(), 1):
            if REPO.search(line):
                tell("REPO", "%s:%d: %s" % (name, n, line.strip()[:160]))
        if not licence:
            m = WORDS.search(text)
            if m and not name.startswith(("kit/", "packaging/audit.py")):
                tell("ORIGIN", "%s:%d: %s" % (name, line_of(text, m.start()), text.splitlines()[line_of(text, m.start()) - 1].strip()[:150]))
    # ---- licences
    listed = open(os.path.join(TOP, "licences/README.md"), encoding="utf-8").read() if os.path.exists(os.path.join(TOP, "licences/README.md")) else ""
    for part in sorted(os.listdir(os.path.join(TOP, "pc/3rd"))):
        if not [f for f in os.listdir(os.path.join(TOP, "pc/3rd", part)) if re.match(r"(?i)(licen[cs]e|copying)", f)]:
            tell("ORIGIN", "pc/3rd/%s has no licence file" % part)
        if part.lower() not in listed.lower():
            tell("LICENCE", "pc/3rd/%s is not in licences/README.md" % part)
    for part in "SDL2", "MinGW":
        if part.lower() not in listed.lower():
            tell("LICENCE", "%s is linked into the packages and is not in licences/README.md" % part)
    if not [f for f in os.listdir(TOP) if re.fullmatch(r"(?i)(licen[cs]e|copying)(\.(md|txt))?", f)]:
        tell("LICENCE", "the project has no LICENSE file of its own (the user decided: MIT)")
    # ---- what is kept out
    ignored = subprocess.run(["git", "ls-files", "-z", "--others", "--ignored", "--exclude-standard", "--directory"], cwd=TOP, stdout=subprocess.PIPE, check=True).stdout.decode().split("\0")
    groups = collections.Counter(re.sub(r"(bank)[0-9A-F]{2}", r"\1*", f.split("/")[0] + ("/" + os.path.basename(f) if "/" in f.rstrip("/") else "")) for f in ignored if f)
    for g, n in sorted(groups.items()):
        print("%-9s %s%s" % ("IGNORED", g, "" if n == 1 else " (%d)" % n))
    print("\n%d files read; %d rows of 16 or more numbers and %d strings or dumps of 64 or more hex digits compared with the ROM as well" % (len(names), rows, digits))
    print("findings: " + (", ".join("%s %d" % i for i in sorted(found.items())) or "none"))
    sys.exit(1 if found["ROM"] or found["GAME FILE"] or found["PRIVATE"] else 0)


if __name__ == "__main__":
    main()
