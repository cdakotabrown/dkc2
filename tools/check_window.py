#!/usr/bin/env python3
"""Drives the window program without a display: first start, menu, settings, battery memory, saved states, rewind, pads, sound, pace, comforts of a PC.
After umihara-kawase/tools/check_frontend.py (same author).

  tools/check_window.py [--program build/frontend/dkc2] [--rom baserom/game.sfc] [--out FOLDER] [--jobs 2] [--old PROGRAM] [--wine PREFIX] [name...]
  tools/check_window.py --list

Each test is a scripted player (DKC2_ACTIONS, see pc/src/sdl_main.c) in a folder of its own; what the program says it does (DKC2_LOG,
DKC2_TRACE) is checked, and pictures of all pages are left in --out/shots for looking at. Never opens a window: SDL's offscreen and dummy
drivers. "pace" and "sound" measure time and want a machine that is not overloaded. Exit status 1 if anything fails."""
import argparse, os, random, re, shutil, struct, subprocess, sys, tempfile, time, zlib
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ap = argparse.ArgumentParser()
ap.add_argument("--program", default=os.path.join(HERE, "build/frontend/dkc2"))
ap.add_argument("--rom", default=os.path.join(HERE, "baserom/game.sfc"))
ap.add_argument("--headless", help="normally dkc2_headless beside the program")
ap.add_argument("--out", help="normally check_window beside the program")
ap.add_argument("--jobs", type=int, default=2)
ap.add_argument("--old", type=os.path.abspath, help="an older dkc2: its states must load, a play must be the same")
ap.add_argument("--wine", type=os.path.abspath, metavar="PREFIX", help="--program is dkc2.exe; run it in this Wine prefix")
ap.add_argument("--patience", type=float, default=1, help="time limits times this, for a busy computer; nothing else changes")
ap.add_argument("--list", action="store_true")
ap.add_argument("names", nargs="*")
args = ap.parse_args()
PROGRAM, ROM = os.path.abspath(args.program), os.path.abspath(args.rom)
HEADLESS = os.path.abspath(args.headless or os.path.join(os.path.dirname(PROGRAM), "dkc2_headless"))
OUT = os.path.abspath(args.out or os.path.join(os.path.dirname(PROGRAM), "check_window"))
SHOTS = os.path.join(OUT, "shots")
TITLE = 520          # ticks until the title is there
LEVEL = 1500         # with DKC2_RANDOM and DKC2_LEVEL: ticks until the level runs


class Failed(Exception): pass


def need(condition, text):
    if not condition: raise Failed(text)


class Script:
    """Builds DKC2_ACTIONS; at(n) moves on by n ticks."""
    def __init__(self, start=10): self.t, self.actions = start, []
    def at(self, ticks): self.t += ticks; return self
    def do(self, *actions, gap=5):
        for a in actions: self.actions.append("%d:%s" % (self.t, a)); self.t += gap
        return self
    def key(self, *names, gap=5): return self.do(*["key=" + n for n in names], gap=gap)
    def button(self, *names, gap=8): return self.do(*["button=" + n for n in names], gap=gap)
    def __str__(self): return ",".join(self.actions)


def run(folder, script, *extra, env=(), program=PROGRAM, real_time=False, forced=True, timeout=240, code=0, kill_after=None):
    e = {k: v for k, v in os.environ.items() if not k.startswith("DKC2_")}
    e.update(SDL_VIDEODRIVER="offscreen", SDL_AUDIODRIVER="dummy", SDL_RENDER_DRIVER="software", DKC2_LOG="1", DKC2_NO_DIALOG="1", DKC2_ACTIONS=str(script))
    if not real_time: e["DKC2_FAST"] = "1"
    e["DKC2_NEW"] = "1"                                # "go on with the last game?" only where a test is about it
    e.update({k: str(v) for k, v in dict(env).items()})
    if dict(env).get("DKC2_NEW", 1) is None: del e["DKC2_NEW"]
    if args.wine and program.endswith(".exe"):
        e.update(WINEPREFIX=args.wine, WINEDEBUG="-all", SDL_VIDEODRIVER="dummy")
        e.pop("DISPLAY", None); e.pop("WAYLAND_DISPLAY", None)
    command = (["wine"] if args.wine and program.endswith(".exe") else []) + [program] + (["--folder", folder] if forced else []) + list(extra)
    if kill_after: command = ["timeout", "-s", "KILL", str(kill_after)] + command
    with tempfile.TemporaryFile(dir=OUT) as out:
        try: status = subprocess.run(command, stdout=out, stderr=subprocess.STDOUT, timeout=timeout * args.patience, env=e, cwd=OUT).returncode
        except subprocess.TimeoutExpired: status = None
        out.seek(0)
        text = out.read().decode("utf-8", "replace").replace("\r\n", "\n")         # Windows' own line ends
    with open(os.path.join(OUT, "logs", os.path.basename(folder.rstrip("/")) + ".txt"), "a") as f: f.write(text + "-" * 40 + "\n")
    need(status is not None, "hangs:\n" + text[-1500:])
    need(kill_after or code is None or status == code, "exit status %d\n%s" % (status, text[-1500:]))
    need("script:" not in text, "the script went wrong:\n" + text[-1500:])
    need("Sanitizer" not in text and "runtime error" not in text, "a sanitizer complains:\n" + text[-3000:])
    return text


def fresh(name, rom=True):
    folder = os.path.join(OUT, "players", name)
    if os.path.isdir(folder): os.chmod(folder, 0o755); shutil.rmtree(folder)
    os.makedirs(folder)
    if rom: shutil.copy(ROM, folder + "/dkc2.sfc")
    return folder


def png(path):
    data = open(path, "rb").read()
    need(data[:8] == b"\x89PNG\r\n\x1a\n", path + " is no PNG")
    at, body = 8, b""
    while at < len(data):
        n, kind = struct.unpack(">I4s", data[at:at + 8])
        chunk = data[at + 8:at + 8 + n]
        need(struct.unpack(">I", data[at + 8 + n:at + 12 + n])[0] == zlib.crc32(kind + chunk), "bad checksum in " + path)
        if kind == b"IHDR": w, h = struct.unpack(">II", chunk[:8])
        if kind == b"IDAT": body += chunk
        at += 12 + n
    raw = zlib.decompress(body)
    need(len(raw) == h * (1 + w * 3), "wrong length in " + path)
    return w, h, [raw[y * (1 + w * 3) + 1:(y + 1) * (1 + w * 3)] for y in range(h)]


def colours(picture): return len({row[i:i + 3] for row in picture[2] for i in range(0, len(row), 3)})
def memory(text): return [(m[0], int(m[1])) for m in re.findall(r"memory: (\w+), frame (\d+)", text)]
def ini(folder): return open(os.path.join(folder, "dkc2.ini"), encoding="utf-8").read()
def setting(folder, name): m = re.search(r"^%s = ([^#\n]*)" % name, ini(folder), re.M); return m and m[1].strip()
def data(path): return open(path, "rb").read() if os.path.exists(path) else None
def checks(text): return [(int(a), b, c) for a, b, c in re.findall(r"^CHECK (\d+) (\w+) level (\d+)", text, re.M)]
def pictures(text): return [(int(a), int(w), c) for a, w, c in re.findall(r"^PICTURE (\d+) (\d+) (\w+)", text, re.M)]


# ---- first start -----------------------------------------------------------------------------------------------------

def first_start():
    """nothing there: wrong files are explained, then the right one starts the game; the second start does not ask"""
    folder, files = fresh("first", rom=False), fresh("first_files", rom=False)
    def file(name, content):
        open(os.path.join(files, name), "wb").write(content)
        return os.path.join(files, name)
    rom = open(ROM, "rb").read()
    other = bytearray(rom); other[0xFFDB] = 0
    bad = {file("notes.txt", b"hello"): "is not the ROM: it has 5 bytes", file("rom.zip", b"PK\3\4" + bytes(100)): "unpack",
           file("empty.sfc", b""): "0 bytes", file("other.sfc", bytes(0x400000)): "another game", file("edition.sfc", other): "version 1.0",
           file("changed.sfc", rom[:0x9000] + bytes([rom[0x9000] ^ 255]) + rom[0x9001:]): "were changed",
           os.path.join(files, "missing.sfc"): "cannot be read", files: "cannot be read"}
    s = Script().do("shot=%s/start.png" % SHOTS)
    for b in bad: s.do("drop=" + b)
    s.do("shot=%s/start_trouble.png" % SHOTS, "size=400x300").at(3).do("shot=%s/start_trouble_small.png" % SHOTS, "drop=" + ROM).at(200).do("memory", "quit")
    text = run(folder, s)
    troubles = re.findall(r"trouble: (.*)", text)
    need(len(troubles) == len(bad), "expected %d explanations, got %s" % (len(bad), troubles))
    for t, wanted in zip(troubles, bad.values()): need(wanted in t, "%s: %s" % (wanted, t))
    need(memory(text) and memory(text)[0][1] > 50, "the game did not start")
    need(os.path.exists(folder + "/assets/contents.txt") and not os.path.exists(folder + "/dkc2.sfc"), "no asset files, or a copy of the ROM: %s" % os.listdir(folder))
    text = run(folder, Script(200).do("memory", "quit"))
    need("start screen" not in text and "trouble" not in text and memory(text)[0][1] > 50, "the second start was not silent")
    open(folder + "/assets/sound/program.bin", "r+b").write(b"rubbish")
    text = run(folder, Script().key("Escape").at(300))
    need("assets/sound/program.bin is damaged" in text and not memory(text), "a damaged asset file: " + text[-300:])


def first_start_quit():
    """the player gives up: Esc, the Quit button with a pad and with the mouse; no file dialog: said so"""
    folder = fresh("quit", rom=False)
    run(folder, Script().key("Escape").at(500))
    run(folder, Script().do("pad+").at(10).button("dpright", "a").at(500))
    run(folder, Script().do("size=896x672").at(3).do("click=578x432").at(500))
    text = run(folder, Script().key("Return").at(5).do("shot=%s/start_no_dialog.png" % SHOTS).key("Escape").at(500))
    need(not os.path.exists(folder + "/dkc2.sfc") and not os.path.exists(folder + "/assets"), "a ROM from nowhere")


def rom_beside_program():
    """program and ROM alone in a folder with a foreign name; the copier's 512 bytes; the path as argument; the player's files go beside the program,
    and into the system's usual folder if nothing can be written there"""
    folder, home = fresh("dö nkey 海", rom=False), fresh("home", rom=False)
    program = shutil.copy(PROGRAM, folder)
    open(folder + "/a wrong game.sfc", "wb").write(bytes(0x400000))
    open(folder + "/Käwase 海.SMC", "wb").write(b"\xAA" * 512 + open(ROM, "rb").read())
    s, env = Script(200).do("memory", "quit"), {"HOME": home, "XDG_DATA_HOME": home + "/data"}
    text = run(folder, s, program=program, forced=False, env=env)
    need("start screen" not in text and memory(text), "the ROM beside the program was not used")
    there, usual, given = ["dkc2", "a wrong game.sfc", "Käwase 海.SMC"], home + "/data/dkc2", data(folder + "/Käwase 海.SMC")
    need(sorted(os.listdir(folder)) == sorted(there + ["assets", "dkc2.ini"]), "beside the program: %s" % os.listdir(folder))
    need(not os.path.exists(usual), "something was written into the usual folder, too")
    shutil.rmtree(folder + "/assets"); os.remove(folder + "/dkc2.ini"); os.chmod(folder, 0o555)
    try: text = run(folder, s, program=program, forced=False, env=env)
    finally: os.chmod(folder, 0o755)
    need("start screen" not in text and memory(text), "a folder where nothing can be written: the ROM beside the program was not used")
    need(sorted(os.listdir(usual)) == ["assets", "dkc2.ini"], "the player's files are not in the usual folder: %s" % os.listdir(usual))
    need(sorted(os.listdir(folder)) == sorted(there) and data(folder + "/Käwase 海.SMC") == given, "something was written beside the program")
    for i, rom in enumerate((ROM, folder + "/Käwase 海.SMC")): need(memory(run(fresh("argument%d" % i, rom=False), s, rom)), "the path as argument: " + rom)
    text = run(fresh("argument_bad", rom=False), Script().key("Escape").at(300), folder + "/a wrong game.sfc")
    need("another game" in text, "a wrong ROM as argument is not explained")


def not_writable():
    """the player's folder cannot be written: said so, and the game runs all the same"""
    folder = fresh("closed", rom=False)
    os.chmod(folder, 0o555)
    try: text = run(folder, Script().do("drop=" + ROM).at(200).key("F5").at(5).do("memory", "quit"))
    finally: os.chmod(folder, 0o755)
    need("not writable" in text and "Not saved" in text and memory(text), "a closed folder is not reported: " + text[-600:])


# ---- the settings ----------------------------------------------------------------------------------------------------

def ini_by_hand():
    """comments, unknown names and order stay; bad values are reported and ignored; rubbish is put aside"""
    folder = fresh("ini")
    before = ("\ufeff; my file\r\n[video]\r\nscaling = SMOOTH   # mine\r\nfuture_thing = 12 parsecs\r\nvolume = 900\r\ndead_zone = big\r\n"
              "key_b = Space, Comma, Blorb\r\nkey_l =\r\nthis is no setting\r\n" + "x" * 3000 + "\r\n")
    open(folder + "/dkc2.ini", "w", encoding="utf-8", newline="").write(before)
    text = run(folder, Script(60).do("size=640x480").at(5).do("quit"))
    after = ini(folder)
    for line in ("; my file", "[video]", "future_thing = 12 parsecs", "this is no setting", "x" * 3000): need(line in after, "lost: " + line[:40])
    need(re.search(r"scaling = smooth +# mine", after), "scaling or its comment")
    need(setting(folder, "volume") == "100" and setting(folder, "dead_zone") == "35", "bad numbers did not go back to normal")
    need(setting(folder, "key_b") == "Space, Comma" and setting(folder, "key_l") == "none", "keys: %s / %s" % (setting(folder, "key_b"), setting(folder, "key_l")))
    need("line 5" in text and "volume cannot be" in text and "Blorb" in text, "the bad values are not reported")
    run(folder, Script(60).do("size=700x500").at(5).do("quit"))
    need(re.sub(r"window_\w+ = .*", "", ini(folder)) == re.sub(r"window_\w+ = .*", "", after), "writing twice changes the file")
    folder, rubbish = fresh("ini_damaged"), bytes(range(256)) * 40
    open(folder + "/dkc2.ini", "wb").write(rubbish)
    text = run(folder, Script(60).do("quit"))
    need("damaged" in text and data(folder + "/dkc2.ini.damaged") == rubbish and setting(folder, "scaling") == "sharp", "a file of rubbish")
    folder = fresh("ini_folder")
    os.mkdir(folder + "/dkc2.ini")
    need(memory(run(folder, Script(60).do("size=640x480").at(5).do("memory", "quit"))), "dkc2.ini is a folder")


# every setting of the menu: page (its place in the main menu), row, what turning it once to the right gives
SETTINGS = {"fullscreen": ("Video", 3, 0, "on"), "scaling": ("Video", 3, 2, "integer"), "pixel_aspect": ("Video", 3, 3, "square"), "wide_view": ("Video", 3, 4, "window"), "all_sprites": ("Video", 3, 5, "on"), "vsync": ("Video", 3, 6, "on"),
            "volume": ("Sound", 4, 0, "95"), "music_volume": ("Sound", 4, 1, "95"), "effects_volume": ("Sound", 4, 2, "95"), "sound_buffer": ("Sound", 4, 3, "safe"), "swap_controllers": ("Controls", 5, 2, "on"),
            "stick": ("Controls", 5, -3, "off"), "dead_zone": ("Controls", 5, -2, "40"), "autosave": ("Game", 6, 0, "off"), "rewind": ("Game", 6, 1, "off"), "fast_speed": ("Game", 6, 2, "5"), "rumble": ("Game", 6, 3, "on"), "pause_unfocused": ("Game", 6, 4, "off"), "frame_pacing": ("Video", 3, 7, "original"), "fullscreen_rate": ("Video", 3, 8, "game"), "timing_log": ("Game", 6, 5, "on"), "less_delay": ("Game", 6, -1, "off")}

def settings_restart():
    """each setting: changed in the menu, in the file, still there and shown after a restart; and what the menu offers is what this test knows"""
    known = set(re.findall(r'^    \{ "(\w+)", &settings', open(os.path.join(HERE, "pc/src/settings.c")).read(), re.M)) - {"window_width", "window_height", "window_x", "window_y", "maximized", "stopped", "steady_pictures", "zoom_follows", "room_end"}       # not in the menu: window_place, go_on
    need(known == set(SETTINGS), "settings without a test: %s" % (known ^ set(SETTINGS)))
    def one(name):
        page, place, row, value = SETTINGS[name]
        folder = fresh("set_" + name)
        def go(s):
            s.key("Escape").key(*["Down"] * place).key("Return").key(*(["Down"] * row if row >= 0 else ["Up"] * -row))
            return s
        first = setting(folder, name) if os.path.exists(folder + "/dkc2.ini") else None
        text = run(folder, go(Script(TITLE)).key("Right" if "volume" not in name else "Left").key("Escape", "Escape").at(5).do("quit"))
        need(setting(folder, name) == value, "%s is %s, not %s\n%s" % (name, setting(folder, name), value, text[-900:]))
        title = re.findall(r"menu: %s / (.*)" % page, text)[-1]
        text = run(folder, go(Script(TITLE)).at(5).do("shot=%s/set_%s.png" % (SHOTS, name)).key("Escape", "Escape").at(5).do("memory", "quit"))
        need(setting(folder, name) == value and memory(text), "%s after the restart: %s" % (name, setting(folder, name)))
        need("%s / %s" % (page, title) in text, "the menu went elsewhere: " + title)
    with ThreadPoolExecutor(args.jobs) as pool: list(pool.map(one, SETTINGS))
    return "%d settings" % len(SETTINGS)


# ---- menu ------------------------------------------------------------------------------------------------------------

PAGES = ["save", "load", "video", "sound", "controls", "game", "files", "help"]

def tour(name, size, extra=()):
    folder = fresh("tour_" + name)
    s = Script(TITLE)
    if size: s.do("size=" + size).at(5)
    s.key("F5").at(300 if not size else 5).do("shot=%s/%s_playing.png" % (SHOTS, name)).key("Escape").do("shot=%s/%s_main.png" % (SHOTS, name))
    for p in PAGES:
        s.key("Down", "Return").at(3).do("shot=%s/%s_%s.png" % (SHOTS, name, p))
        if p in ("controls", "help"): s.key(*["PageDown"] * 6).do("shot=%s/%s_%s_end.png" % (SHOTS, name, p))
        if p == "files": s.key("Down", "Return").at(3).do("shot=%s/%s_about.png" % (SHOTS, name)).key("Escape")
        s.key("Escape")
    s.key("Down", "Return").at(3).do("shot=%s/%s_ask.png" % (SHOTS, name)).key("Escape", "Escape").at(5).do("memory", "quit")
    text = run(folder, s, *extra)
    shots = re.findall(r"shot: (\S+) (\d+)x(\d+) (\w+)", text)
    need(len(shots) == len(PAGES) + 6, "only %d pictures" % len(shots))
    titles = set(re.findall(r"menu: ([^/]+) /", text))
    need({"Save state", "Load state", "Video", "Sound", "Controls", "Game", "Files", "Help", "About", "One moment"} <= titles, "pages seen: %s" % titles)
    need("menu: closed" in text, "the menu did not close")
    if size: need(all("%sx%s" % s[1:3] == size for s in shots), "pictures of the wrong size: %s" % (shots[0],))
    for path, *_ in shots: need(colours(png(path)) > 20, path + " looks empty")
    return shots

def pages_small(): "every page at 400 x 300"; tour("small", "400x300")
def pages_normal(): "every page at 896 x 672"; tour("normal", "896x672")
def pages_large(): "every page at 1920 x 1080"; tour("large", "1920x1080")
def pages_fullscreen():
    "every page in fullscreen"
    shots = tour("full", None, ("--fullscreen",))
    need(len({s[1:3] for s in shots}) == 1, "the size changes on the way")


def menu_mouse():
    """hover, click, wheel, right button; the slider follows the click"""
    folder = fresh("mouse")
    s = Script(300).do("size=896x672").key("Escape").do("mouse=300x230", "mouse=300x267", "click=300x267").at(3)       # Sound
    s.do("click=640x110").at(3).do("shot=%s/mouse_slider.png" % SHOTS, "rightclick=300x300").at(3).do("rightclick=300x300").at(5).do("memory", "quit")
    text = run(folder, s)
    need("Sound / Volume" in text and "menu: closed" in text, "the mouse does not get around:\n" + text[-800:])
    need(0 < int(setting(folder, "volume")) < 100, "the slider stayed at " + setting(folder, "volume"))


def menu_pad():
    """the whole way with a controller: Select + Start held opens it, the game sees neither; change a value; save and load a state"""
    folder = fresh("pad")
    s = Script(300).do("pad+").at(20).do("button+back", "button+start", gap=1).at(20).do("pads").at(25).do("button-back", "button-start").at(5)
    s.button("dpdown", "dpdown", "dpdown", "a", "dpdown", "dpdown", "dpright").do("shot=%s/pad_video.png" % SHOTS).button("b")
    s.button("dpup", "dpup", "a", "dpright", "a", "b", "dpdown", "a", "dpright", "a").at(30).do("memory", "pad-").at(10).do("shot=%s/pad_gone.png" % SHOTS).key("Escape").do("memory", "quit")
    text = run(folder, s)
    need("Player 1" in text and "controller is gone" in text, "plugging in and out is not noticed")
    need("pads: 0000" in text, "the game saw Select and Start: %s" % re.findall("pads: .*", text))
    need("Video / Scaling" in text and "Saved: Slot 1" in text and "Loaded: Slot 1" in text, "the pad does not get around:\n" + text[-1500:])
    need(setting(folder, "scaling") == "integer", "scaling is " + setting(folder, "scaling"))
    need(text.count("menu: open") == 2, "the menu did not open when the controller went away")


def bindings():
    """a new key and a new button; the old owner loses it; Delete clears; the file has it; it works after a restart"""
    folder = fresh("bindings")
    s = Script(300).do("pad+").at(20).key("Escape", *["Down"] * 5).key("Return").key(*["Down"] * 7).key("Return").at(5).do("shot=%s/binding.png" % SHOTS)
    s.key("Q").at(5).do("shot=%s/binding_done.png" % SHOTS).key("Up", "Delete").key(*["Up"] * 5).key("Right").key(*["Down"] * 6).key("Return").button("rightshoulder")
    s.at(5).key("Escape", "Escape").at(5).do("quit")
    text = run(folder, s)
    need(setting(folder, "key_b") == "Q" and setting(folder, "key_l") == "none", "key: b %s, l %s\n%s" % (setting(folder, "key_b"), setting(folder, "key_l"), text[-1500:]))
    need(setting(folder, "key_right") == "none", "Delete did not clear a key: " + setting(folder, "key_right"))
    need(setting(folder, "pad_b") == "rightshoulder" and setting(folder, "pad_r") == "none", "button: b %s, r %s\n%s" % (setting(folder, "pad_b"), setting(folder, "pad_r"), text[-1500:]))
    text = run(folder, Script(300).do("pad+").at(10).do("key+Q").at(4).do("pads", "key-Q").at(6).do("button+rightshoulder").at(4).do("pads", "button-rightshoulder").at(6).do("pads", "quit"))
    need(re.findall(r"pads: (\w+)", text) == ["8000", "8000", "0000"], "after the restart: %s" % re.findall(r"pads: .*", text))


# ---- pads ------------------------------------------------------------------------------------------------------------

def two_players():
    """two controllers and the keyboard: each reaches its own port and the game's own memory ($0502, $0504); plugged in and out while playing; swapped"""
    folder = fresh("two")
    s = Script(300).do("pads", "key+Right").at(3).do("pads", "key-Right").at(6)                                       # no pad 2
    s.do("pad=1", "pad+").at(6).do("pads", "pad=2", "pad+").at(6)
    s.do("button+dpup").at(3).do("pads", "button-dpup").at(6).do("pad=1", "button+x").at(3).do("pads", "pad=2", "button+b").at(3).do("pads", "button-b", "pad=1", "button-x").at(6)
    s.do("pad=2", "pad-").at(8).do("key=Escape").at(3).do("pads").at(6).do("memory", "quit")
    text = run(folder, s)
    got = [tuple(m) for m in re.findall(r"pads: (\w+) (\w+), port 2 (\d), game (\w+) (\w+)", text)]
    wanted = [("0000", "0000", "0", "0000", "0000"), ("0100", "0000", "0", "0100", "0000"), ("0000", "0000", "0", "0000", "0000"),
              ("0000", "0800", "1", "0000", "0800"), ("4000", "0000", "1", "4000", "0000"), ("4000", "0080", "1", "4000", "0080"), ("0000", "0000", "0", "0000", "0000")]
    need(got == wanted, "got    %s\nwanted %s" % (got, wanted))
    folder = fresh("two_swapped")
    open(folder + "/dkc2.ini", "w").write("swap_controllers = on\np2_key_a = K\n")
    text = run(folder, Script(300).do("pad+").at(6).do("button+x").at(3).do("pads", "button-x").at(6).do("key+K").at(3).do("pads", "key-K").at(6).do("key+Z").at(3).do("pads", "key-Z").at(5).do("quit"))
    got = re.findall(r"pads: (\w+) (\w+), port 2 (\d), game (\w+) (\w+)", text)
    need(got == [("0000", "4000", "1", "0000", "4000"), ("0000", "0080", "1", "0000", "0080"), ("8000", "0000", "1", "8000", "0000")], "swapped: %s" % got)


def pad_2_plugging():
    """$4017 says "pad" from the first frame, or changes its mind 15 times while the game is played: nothing fails, and with no buttons from player 2 the
    game's own two words for them are 0 whenever there is no pad"""
    folder = fresh("plugging")
    s = Script(200).do("pad=1", "pad+", "pad=2")
    for i in range(15): s.at(110).do("pad+").at(60 + 7 * i).do("pad-").at(10).key("Escape")            # the last one closes a menu, if player 2 was using it
    text = run(folder, s.do("memory", "quit"), env={"DKC2_RANDOM": 5, "DKC2_LEVEL": 3, "DKC2_TRACE": 1})
    lines = re.findall(r"^CHECK (\d+) \w+ level (\d+) pads (\w+) (\w+) held (\w+) (\w+) new (\w+)", text, re.M)
    seen = [l for l in lines if l[3] != "0000" and l[5] != "0000"]
    need(len(seen) > 200, "player 2's buttons hardly reach the game: %d frames of %d" % (len(seen), len(lines)))
    need(any(l[6] != "0000" for l in lines), "no new press of player 2 in $0508")
    need(memory(text) and int(lines[-1][1]) == 3, "level 3 was not reached")
    return "%d frames of logic, player 2 held something in %d of them" % (len(lines), len(seen))


def presses():
    """a press shorter than a frame counts once; opposite directions cancel out; a stick near an edge does not flicker; focus lost with a key down"""
    folder = fresh("presses")
    s = Script(300).do("pad+").at(10).do("tap=a").at(6).do("key+Left", "key+Right", gap=1).at(4).do("pads", "key-Left", "key-Right").at(5)
    s.do("axis=leftx:80", "axis=lefty:30").at(3).do("pads", "axis=lefty:36").at(3).do("pads", "axis=lefty:75").at(3).do("pads", "axis=leftx:0", "axis=lefty:0").at(4)
    s.do("key+Left").at(4).do("focus-").at(10).do("focus+").at(6).do("pads").do("key-Left").at(5).do("quit")
    text = run(folder, s, env={"DKC2_TRACE": 1})
    need(len(re.findall(r"^CHECK .* held 8000 0000", text, re.M)) == 1, "the short press was seen in %d frames" % len(re.findall(r"^CHECK .* held 8000 0000", text, re.M)))
    need(re.findall(r"pads: (\w+)", text) == ["0000", "0100", "0100", "0500", "0000"], "%s" % re.findall(r"pads: .*", text))


# ---- nothing of the player's is ever lost ----------------------------------------------------------------------------

FAULTS = r"""
/* Counts what a program does to files under FAULT_FOLDER, and at number FAULT_AT kills it (in the middle, if it is a write), or with
 * FAULT_FULL from there on nothing can be written any more: a full disk. */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static FILE *ours[64];
static char names[64][300];
static int count;
static int point(const char *what, const char *name) {
    const char *at = getenv("FAULT_AT"), *log = getenv("FAULT_LOG");
    static FILE *(*open)(const char *, const char *);
    static int (*close)(FILE *);
    count++;
    if (!open) { *(void **)&open = dlsym(RTLD_NEXT, "fopen"); *(void **)&close = dlsym(RTLD_NEXT, "fclose"); }
    FILE *f = log ? open(log, "a") : NULL;
    if (f) { fprintf(f, "%s %s\n", what, name); close(f); }
    return at && (getenv("FAULT_FULL") ? count >= atoi(at) : count == atoi(at));
}
static void die(void) { kill(getpid(), SIGKILL); pause(); }
static int full(void) { return getenv("FAULT_FULL") != NULL; }
static int mine(const char *p) { const char *f = getenv("FAULT_FOLDER"); return f && !strncmp(p, f, strlen(f)) && !strchr(p, '~'); }
static int find(FILE *f) { for (int i = 0; i < 64; i++) if (f && ours[i] == f) return i; return -1; }
#define REAL(type, name, ...) static type (*real)(__VA_ARGS__); if (!real) *(void **)&real = dlsym(RTLD_NEXT, name)
FILE *fopen(const char *p, const char *mode) {
    REAL(FILE *, "fopen", const char *, const char *);
    int track = (*mode != 'r' || strchr(mode, '+')) && mine(p);
    FILE *f = real(p, mode);
    if (track && f) {
        int i = 0;
        while (ours[i]) i++;
        ours[i] = f; snprintf(names[i], sizeof names[i], "%s", p);
        if (point("open", p) && !full()) die();
    }
    return f;
}
FILE *fopen64(const char *p, const char *mode) { return fopen(p, mode); }
size_t fwrite(const void *d, size_t size, size_t n, FILE *f) {
    REAL(size_t, "fwrite", const void *, size_t, size_t, FILE *);
    int i = find(f);
    if (i < 0 || !point("write", names[i])) return real(d, size, n, f);
    real(d, 1, size * n / 2, f);
    fflush(f);
    if (!full()) die();
    errno = ENOSPC;
    return 0;
}
int fsync(int fd) {
    REAL(int, "fsync", int);
    const char *name = "?";
    for (int i = 0; i < 64; i++) if (ours[i] && fileno(ours[i]) == fd) name = names[i];
    if (point("sync", name) && !full()) die();
    return real(fd);
}
int fclose(FILE *f) {
    REAL(int, "fclose", FILE *);
    int i = find(f);
    if (i >= 0) { ours[i] = NULL; if (point("close", names[i]) && !full()) die(); }
    return real(f);
}
int rename(const char *a, const char *b) {
    REAL(int, "rename", const char *, const char *);
    if (!mine(a)) return real(a, b);
    if (point("rename", a) && !full()) die();
    int r = real(a, b);
    if (point("renamed", b) && !full()) die();
    return r;
}
int remove(const char *p) {
    REAL(int, "remove", const char *);
    if (mine(p) && point("remove", p) && !full()) die();
    return real(p);
}
"""

class Saving:
    """a player's folder, and something that writes one of its files"""
    def __init__(self, test, name, file, script, before=None):
        self.test, self.name, self.file, self.script = test, name, file, script
        self.start = fresh("%s_%s" % (test, name), rom=name != "assets")
        if name == "assets":                      # a folder that has to be made again: one of its files is damaged
            run(self.start, Script(30).do("quit"), ROM)
            open(self.start + "/assets/sound/program.bin", "r+b").write(b"rubbish")
        if before: run(self.start, before)
        self.old = self.read(self.start)
    def read(self, folder):                       # the file; or all files of the folder with their contents
        path = os.path.join(folder, self.file)
        if not os.path.isdir(path): return data(path)
        return tuple(sorted((os.path.relpath(os.path.join(d, f), path), data(os.path.join(d, f))) for d, _, fs in os.walk(path) for f in fs))
    def go(self, tag, **faults):
        folder = os.path.join(OUT, "players", "%s_%s_%s" % (self.test, self.name, tag))
        shutil.rmtree(folder, ignore_errors=True)
        shutil.copytree(self.start, folder)
        env = {"LD_PRELOAD": "%s/%s.so" % (OUT, self.test), "FAULT_FOLDER": folder, "FAULT_LOG": folder + ".log"}
        if os.path.exists(folder + ".log"): os.remove(folder + ".log")
        env.update(faults)
        text = run(folder, self.script, *([ROM] if self.name == "assets" else []), env=env, code=None)
        return folder, text, self.read(folder)

def savings(test):
    """what can be interrupted: each writes over an older file of the same name"""
    library = os.path.join(OUT, test)
    open(library + ".c", "w").write(FAULTS)
    subprocess.run(["gcc", "-shared", "-fPIC", "-O1", "-o", library + ".so", library + ".c", "-ldl"], check=True)
    return [Saving(test, "state", "states/quick.state", Script(TITLE).key("F5").at(5).do("quit"), Script(TITLE).key("F5").at(5).do("quit")),
            Saving(test, "load", "states/before-loading.state", Script(TITLE).key("F7").at(5).do("quit"), Script(TITLE).key("F5").at(8).key("F7").at(5).do("quit")),
            Saving(test, "settings", "dkc2.ini", Script(TITLE).key("Escape", "Down", "Down", "Down", "Return").key("Down", "Down", "Right").key("Escape", "Escape").at(5).do("quit"), Script(50).do("quit")),
            Saving(test, "battery", "dkc2.srm", Script(100).do("battery=99").at(60).do("quit"), Script(100).do("battery=3").at(60).do("quit")),
            Saving(test, "assets", "assets", Script(30).do("quit"))]

def killed():
    """killed at every single step of writing a state, the settings, the battery memory: the old file or the new one is whole. The asset files: the
    old folder, none or the whole new one, killed at each step that is not one of a single file's, and at every 19th of those"""
    told = []
    for s in savings("killed"):
        folder, text, new = s.go("whole")
        need(new and new != s.old, "%s: nothing new was written\n%s" % (s.name, text[-800:]))
        steps = open(folder + ".log").read().splitlines()
        versions = re.findall(r"battery: written (\w+)", text)
        synced = {l[5:] for l in steps if l.startswith("sync ")}
        opened = {l[5:] for l in steps if l.startswith("open ")}
        for l in steps:
            if not l.startswith("rename "): continue
            whole_folder = os.path.basename(l[7:]) in ("assets", "assets.new")      # then all that was written into it has to be on the disk
            need({f for f in opened if f.startswith(l[7:] + "/")} <= synced if whole_folder else l[7:] in synced, "%s: renamed before it was on the disk: %s" % (s.name, l))
        if s.name == "battery": need(len(versions) == 2, "battery: written %d times, not 2" % len(versions))
        def one_kill(k):
            folder, text, now = s.go(str(k), FAULT_AT=k)
            left = "nothing" if now is None else "%d %s" % (len(now), "files" if s.name == "assets" else "bytes")
            same = now in (s.old, new) or (s.name == "assets" and now is None)
            if s.name == "battery" and now:         # the game itself clears a word of a save it does not know, before the script changes all: a whole version between the two
                same = same or "%08X" % zlib.crc32(now) in versions
            if not same and s.name in ("state", "load") and now:              # the time in it differs from run to run
                same = "Loaded" in run(folder, Script(TITLE).do("load=0" if s.name == "state" else "load=7").at(5).do("quit"))
            need(same, "%s, killed at step %d of %d (%s): %s left, neither the old nor the new file" % (s.name, k, len(steps), steps[k - 1], left))
            if k % 4 == 0:                            # and what lies about does not trouble the next start
                after = run(folder, Script(TITLE).key("F5").at(5).do("memory", "quit"), *([ROM] if s.name == "assets" else []))
                need("Saved" in after and memory(after), "%s, killed at step %d: the next start: %s" % (s.name, k, after[-500:]))
                if s.name == "assets": need(s.read(folder) == new and not [f for f in os.listdir(folder) if f.startswith("assets.")], "assets, killed at step %d: after the next start: %s" % (k, os.listdir(folder)))
            shutil.rmtree(folder)
        with ThreadPoolExecutor(args.jobs) as pool: at = [k for k in range(1, len(steps) + 1) if s.name != "assets" or not re.search(r"/assets\.\w+/(?!contents).*\.(bin|wav|png|json|txt)", steps[k - 1]) or k % 19 == 0]; list(pool.map(one_kill, at))
        told.append("%s %d" % (s.name, len(steps)) + (" (%d of them)" % len(at) if len(at) < len(steps) else ""))
    return "steps: " + ", ".join(told)

def disk_full():
    """nothing can be written any more: the old files stay, the player is told, the game goes on"""
    for s in savings("full"):
        folder, text, now = s.go("full", FAULT_AT=1, FAULT_FULL=1)
        need(now == s.old, "%s: the old file is gone" % s.name)
        word = {"state": "Not saved", "load": "Loaded", "settings": "cannot be saved", "battery": "cannot be written", "assets": "cannot be written"}[s.name]
        need(word in text, "%s: the player is not told: %s" % (s.name, text[-500:]))

def battery():
    """the battery memory: written soon after the game writes it, also if the program is killed then; read at the next start; a damaged file is replaced by the copy"""
    folder = fresh("battery")
    run(folder, Script(100).do("battery=5").at(100000), kill_after=20, code=None, timeout=60, real_time=True)
    wanted = bytes((5 + i * 7) & 255 for i in range(2048))
    need(data(folder + "/dkc2.srm") == wanted, "killed: the save is not in the file")
    text = run(folder, Script(100).do("quit"))
    need(data(folder + "/dkc2.srm.bak") == wanted, "no copy of the last start's")
    now = data(folder + "/dkc2.srm")
    for bad in (b"", b"\0" * 2048, wanted[:700]):
        open(folder + "/dkc2.srm", "wb").write(bad)
        text = run(folder, Script(100).do("quit"))
        need("the copy from the last start is used" in text, "a damaged battery file is not noticed: %d bytes" % len(bad))
    need(data(folder + "/dkc2.srm.damaged") == wanted[:700], "the damaged file is not kept")
    return "the game itself changed it after the start: %s" % (now != wanted)

def older_state():
    """an old state does not bring back an old battery memory: not when loaded, not in the file, not after a restart; nor does rewinding"""
    folder = fresh("older")
    newer = lambda n: bytes((n + i * 7) & 255 for i in range(2048))
    s = Script(200).do("battery=1").at(30).key("F5").at(20).do("battery=2").at(30).key("F7").at(60).do("quit")
    text = run(folder, s)
    need("Loaded" in text, "not loaded")
    need(data(folder + "/dkc2.srm") == newer(2), "the older battery memory came back by loading")
    text = run(folder, Script(100).key("F7").at(60).do("battery=3").at(100).do("key+R").at(150).do("key-R").at(60).do("quit"))
    need("Loaded" in text and data(folder + "/dkc2.srm") == newer(3), "the older battery memory came back by rewinding")


# ---- saved states ----------------------------------------------------------------------------------------------------

def same_from(first, second, what, least):
    """second = the lines after a load: from its first frame on all must be in the uninterrupted run"""
    one = {}
    for l in first: one.setdefault(l[0], []).append(l[1:])           # a video frame can have several checkpoints
    need(len(second) >= least, "%s: only %d lines to compare" % (what, len(second)))
    for i, l in enumerate(second):
        there, n = one.get(l[0], []), sum(k[0] == l[0] for k in second[max(0, i - 8):i])
        ok = l[1:] in there if l[0] == second[0][0] else there[n:n + 1] == [l[1:]]
        need(ok, "%s: frame %d differs: %s, was %s" % (what, l[0], l[1:], there))
    return len(second)

def new_process(seed, level, moments, length=400):
    folder = fresh("state_%s_%s" % (seed, level))
    env = {"DKC2_RANDOM": seed, "DKC2_TRACE": 1}
    if level is not None: env["DKC2_LEVEL"] = level
    s, total, widths = Script(), 0, set()
    for i, m in enumerate(moments):                  # quick save, then away with the file
        s.t = m
        s.do("save=%d" % (i + 1))
    first = run(folder, Script.__str__(s) + ",%d:quit" % (moments[-1] + length + 60), env=env)
    need(first.count("say: Saved") == len(moments), "%d of %d saved" % (first.count("say: Saved"), len(moments)))
    for i, m in enumerate(moments):
        text = run(folder, Script(30 + 17 * i).do("load=%d" % (i + 1)).at(length).do("quit"), env=env)
        need("Loaded: Slot %d" % (i + 1) in text, "slot %d: %s" % (i + 1, text[-500:]))
        after = text[text.index("Loaded: Slot"):]
        total += same_from(checks(first), checks(after), "seed %s, level %s, saved at %d: memory" % (seed, level, m), 50)
        same_from(pictures(first), pictures(after), "seed %s, level %s, saved at %d: picture" % (seed, level, m), 200)
        widths |= {w for _, w, _ in pictures(after)}
        sound, before = re.findall(r"^SOUND .*", after, re.M), set(re.findall(r"^SOUND .*", first, re.M))
        wrong = [l for l in sound[1:] if l not in before]
        need(not wrong, "seed %s, level %s, saved at %d: %d of %d pieces of sound differ" % (seed, level, m, len(wrong), len(sound)))
    return total, widths

def states_title():
    """saved in the title and demonstrations, loaded in a new process: memory, picture and sound of every frame as in the uninterrupted run"""
    n, widths = new_process(0, None, [100, 330, 600, 900, 1500, 2100])
    need(widths == {256, 512}, "only pictures of width %s" % widths)
    return "%d frames of logic, pictures %s wide" % (n, sorted(widths))

def states_play():
    """the same with random buttons, from the start through the menus into levels"""
    n, r = 0, random.Random(7)
    for seed, level in ((1, 3), (2, 9), (3, None), (4, 21)):
        n += new_process(seed, level, sorted(r.sample(range(300, 3000, 90), 5)))[0]
    return "%d frames of logic" % n

def states_other_timing():
    """a state of the original's timing loaded in the developers' timing model and back: the game goes on"""
    folder = fresh("state_timing")
    run(folder, Script(900).key("F5").at(5).do("quit"), env={"DKC2_RANDOM": 1, "DKC2_LEVEL": 3})
    for extra in (["--enhanced"], []):
        text = run(folder, Script(50).key("F7").at(300).key("F5").at(5).do("memory", "quit"), *extra, env={"DKC2_RANDOM": 1})
        need("Loaded" in text and "Saved" in text and memory(text), text[-500:])

def widths():
    """the picture changes between 512 and 256 while the game runs, and back by loading: shown right, and small pictures of both; compared with the picture itself"""
    folder = fresh("widths")
    s = Script(TITLE).do("size=896x672", "save=1", "shot=%s/width_512.png" % SHOTS).at(400).do("random=1").at(1100)
    s.do("random=0", "save=2").at(10).do("shot=%s/width_256.png" % SHOTS).key("Escape", "Down", "Return").at(4).do("shot=%s/width_slots.png" % SHOTS).key("Escape", "Escape")
    s.do("load=1").at(20).do("shot=%s/width_512_again.png" % SHOTS, "quit")
    text = run(folder, s, env={"DKC2_LEVEL": 3, "DKC2_TRACE": 1})
    kinds = [w for _, w, _ in pictures(text)]
    changes = sum(a != b for a, b in zip(kinds, kinds[1:]))
    need(set(kinds) == {256, 512} and changes >= 2, "widths seen: %s, %d changes" % (set(kinds), changes))
    for n in (1, 2):
        d = data(folder + "/states/slot-%d.state" % n)
        need(d, "slot %d was not saved" % n)
        small = d[32:32 + 128 * 112 * 3]
        need(len({small[i:i + 3] for i in range(0, len(small), 3)}) > 30, "the small picture of slot %d looks empty" % n)
        halves = [sum(small[y * 384 + x * 3] for y in range(112) for x in r) for r in (range(64), range(64, 128))]
        need(min(halves) > 0, "slot %d: half of the small picture is black: %s" % (n, halves))
    return "%d changes of width" % changes

# ("hush" before a shot of the window: the first start's message stays 4.7 s of real time and lay over the bars on a quiet machine under Wine: "4:3 has something at the sides")
def wide_view():
    """16:9 shows more at the sides, the middle and the game stay; the small pictures of states show the console's part; --parity never has it"""
    def go(name, view, *extra):
        folder = fresh("wide_" + name)
        open(folder + "/dkc2.ini", "w").write("wide_view = %s\npixel_aspect = square\nroom_end = middle\n" % view)
        s = Script(100).do("size=398x224").at(LEVEL + 499).do("hush").at(1).do("shot=%s/wide_%s.png" % (SHOTS, name), "save=1").at(60).do("quit")
        text = run(folder, s, *extra, env={"DKC2_LEVEL": 3, "DKC2_RANDOM": 5, "DKC2_TRACE": 1}, timeout=200)
        w, h, rows = png("%s/wide_%s.png" % (SHOTS, name))
        need((w, h) == (398, 224), "%s: the window is %d x %d" % (name, w, h))
        cut = lambda a, b: [r[a * 3:b * 3] for r in rows]
        return text, cut(0, 71), cut(71, 327), cut(327, 398), data(folder + "/states/slot-1.state")
    wide, normal, parity = go("on", "16:9"), go("off", "4:3"), go("parity", "16:9", "--parity")
    black = lambda part: not any(any(r) for r in part)
    need(black(normal[1]) and black(normal[3]), "4:3 has something at the sides")
    need(black(parity[1]) and black(parity[3]) and not black(parity[2]), "--parity has something at the sides")
    need(not black(wide[1]) and not black(wide[3]), "16:9 has nothing at the sides")
    need(wide[2] == normal[2], "the middle is not the console's picture")
    need(len(wide[4]) > 100000 and wide[4][32:] == normal[4][32:], "the saved states differ")       # the first 32 bytes: checksum, and the time of day it was saved at
    a, b = checks(wide[0]), checks(normal[0])
    need(len(a) > 1000 and a == b and pictures(wide[0]) == pictures(normal[0]), "the game differs")
    folder = fresh("wide_menu")             # and changed in the game, window and all
    s = Script(LEVEL).key("Escape").key(*["Down"] * 4).key("Return").key(*["Down"] * 4)              # (one row more than on the title: "Retry the level")
    s.key("Right").at(5).do("shot=%s/wide_menu.png" % SHOTS).key("Escape", "Escape").at(20).do("shot=%s/wide_tv.png" % SHOTS, "quit")
    run(folder, s, env={"DKC2_LEVEL": 3, "DKC2_RANDOM": 5})
    need(setting(folder, "wide_view") == "window", "the menu's row did not change it: %s" % setting(folder, "wide_view"))
    # F12 with everything that draws: the picture is 342 wide, its middle is the console's; also just after fast forward, a retry and rewinding
    shots = []
    for view in ("4:3", "16:9"):
        folder = fresh("wide_shot_" + view.replace(":", "_"))
        open(folder + "/dkc2.ini", "w").write("wide_view = %s\nall_sprites = on\nroom_end = middle\n" % view)
        s = Script(LEVEL + 500).key("F12").at(5).do("key+Tab").at(60).do("key-Tab").at(5).key("F12").at(5).do("key+R").at(40).do("key-R").at(5).key("F12").key("F2").at(30).key("F12").at(20).do("quit")
        text = run(folder, s, env={"DKC2_LEVEL": 3, "DKC2_RANDOM": 5, "DKC2_TRACE": 1}, timeout=200)
        need(text.count("say: Saved screenshots/") == 4, "%s: %d screenshots" % (view, text.count("say: Saved screenshots/")))
        shots.append((checks(text), [png("%s/screenshots/dkc2-000%d.png" % (folder, i)) for i in (1, 2, 3, 4)]))
    need(shots[0][0] == shots[1][0], "with fast forward, rewinding and a retry the game differs")
    for i, (narrow, broad) in enumerate(zip(shots[0][1], shots[1][1])):
        need(narrow[:2] == (256, 224) and broad[:2] == (342, 224), "screenshot %d: %s and %s" % (i, narrow[:2], broad[:2]))
        # The console's picture stands in the middle of the view, always (2026-12-25; before, the view went on at the other side at a room's edge). The counters, lines 8 to 39,
        # stand in the corners of the whole view, so where one is shown the upper 40 lines of the middle differ (325 pixels after the retry, when the lives are shown): at most
        # 1500 such pixels, the area of the counters. That the counters are right is `tools/check_wide.py hud`; below line 40 every pixel of the middle must be the console's.
        below = [x for x in range(87) if all(b[x * 3:(x + 256) * 3] == n for n, b in zip(narrow[2][40:], broad[2][40:]))]
        need(below, "screenshot %d: the console's picture is not in the wide one" % i)
        above = min(sum(n[k * 3:k * 3 + 3] != b[(x + k) * 3:(x + k) * 3 + 3] for n, b in zip(narrow[2][:40], broad[2][:40]) for k in range(256)) for x in below)
        need(below == [43], "screenshot %d: the console's picture is not in the middle of the wide one but at %s" % (i, below))
        need(above < 1500, "screenshot %d: %d pixels of the middle differ, view at %s" % (i, above, below))
        need(any(any(b[:43 * 3]) or any(b[299 * 3:]) for b in broad[2]), "screenshot %d has nothing at the sides" % i)
    return "%d frames equal" % len(a)

def tall_window():
    """in a tall window the view grows upward and downward where the level does (level 2, the hive), not where it does not (level 3, the deck); the middle and the game stay; F12 has all of it"""
    def go(name, view, level, *extra):
        folder = fresh("tall_" + name)
        open(folder + "/dkc2.ini", "w").write("wide_view = %s\npixel_aspect = square\n" % view)
        s = Script(100).do("size=512x736").at(LEVEL + 499).do("hush").at(1).do("shot=%s/tall_%s.png" % (SHOTS, name), "save=1").key("F12").at(60).do("quit")       # twice the size of 256 x 368: the window may not be narrower than 299
        text = run(folder, s, *extra, env={"DKC2_LEVEL": level, "DKC2_RANDOM": 5, "DKC2_TRACE": 1}, timeout=200)
        w, h, rows = png("%s/tall_%s.png" % (SHOTS, name))
        need((w, h) == (512, 736), "%s: the window is %d x %d" % (name, w, h))
        rows = [bytes(r[x * 3 + k] for x in range(0, 512, 2) for k in range(3)) for r in rows[::2]]
        return text, rows[:72], rows[72:296], rows[296:], rows, data(folder + "/states/slot-1.state"), png(folder + "/screenshots/dkc2-0001.png")
    tall, normal, parity, deck = go("on", "window", 2), go("off", "4:3", 2), go("parity", "window", 2, "--parity"), go("deck", "window", 3)
    black = lambda part: not any(any(r) for r in part)
    need(black(normal[1]) and black(normal[3]), "4:3 has something above or below")
    need(black(parity[1]) and black(parity[3]) and not black(parity[2]), "--parity has something above or below")
    lit = sum(any(r) for r in tall[4])
    need(lit >= 240, "the tall view shows %d lines in the hive" % lit)
    need(black(deck[1]) and black(deck[3]) and not black(deck[2]), "the tall view has something above or below on the deck, where the backdrop does not go on")
    # the counters, lines 8 to 39 of the console's picture, go to the view's upper edge: the lines below them are compared
    # (and the console's picture is not in the middle where the room ends above or below)
    at = [t for t in range(145) if tall[4][t + 40:t + 224] == normal[2][40:]]
    need(at, "the console's picture is not in the tall one")
    need(len(tall[5]) > 100000 and tall[5][32:] == normal[5][32:], "the saved states differ")
    a, b = checks(tall[0]), checks(normal[0])
    need(len(a) > 1000 and a == b and pictures(tall[0]) == pictures(normal[0]), "the game differs")
    need(tall[6][:2] == (256, 368) and normal[6][:2] == (256, 224), "the screenshots are %s and %s" % (tall[6][:2], normal[6][:2]))
    need(tall[6][2][at[0] + 40:at[0] + 224] == normal[6][2][40:], "the screenshot's middle is not the console's picture")
    return "%d frames equal, %d lines shown in the hive, the console's picture from line %d" % (len(a), lit, at[0])

def zoom_view():
    """"Fill the window, zoomed out": in a level that grows upward (2, the hive) more is shown in both directions at a smaller scale, never a game pixel below 3 window pixels;
    on the deck (3), which does not grow upward, the view is the one of "Fill the window"; the game and the picture's middle stay; --parity never has it"""
    def go(name, view, level, *extra, least=None, size="1280x720", follows="level", end="middle"):
        folder = fresh("zoom_" + name)
        open(folder + "/dkc2.ini", "w").write("wide_view = %s\npixel_aspect = square\nzoom_follows = %s\nroom_end = %s\n" % (view, follows, end))
        s = Script(100).do("size=" + size).at(LEVEL + 499).do("hush").at(1).key("F12").at(60).do("quit")
        env = {"DKC2_LEVEL": level, "DKC2_RANDOM": 5, "DKC2_TRACE": 1}
        if least: env["DKC2_ZOOM_PIXEL"] = least
        text = run(folder, s, *extra, env=env, timeout=200)
        return text, png(folder + "/screenshots/dkc2-0001.png")
    plain, fill, zoom, far = go("plain", "4:3", 2), go("fill", "window", 2), go("zoom", "zoom", 2), go("far", "zoom", 2, least=1)
    deck, deck_fill, parity = go("deck", "zoom", 3), go("deck_fill", "window", 3), go("parity", "zoom", 2, "--parity")
    sizes = [x[1][:2] for x in (plain, fill, zoom, far, deck, deck_fill, parity)]
    # 1280 x 720, square pixels: the console's picture fits 3.21 times: 398 x 224. Zoomed out, at least 3 window pixels a game pixel: 427 x 240 -> 426 x 240; with 1: 640 x 360
    need(sizes == [(256, 224), (398, 224), (426, 240), (640, 360), (398, 224), (398, 224), (256, 224)], "the pictures are %s" % sizes)
    a = checks(plain[0])
    need(len(a) > 1000, "only %d frames" % len(a))
    for name, x in (("fill", fill), ("zoom", zoom), ("far", far)):
        need(checks(x[0]) == a and pictures(x[0]) == pictures(plain[0]), "the game differs with " + name)
        w, h, rows = x[1]
        left, top = (w - 256) // 2, (h - 224) // 2
        middle = [r[left * 3:(left + 256) * 3] for r in rows[top + 40:top + 224]]
        need(middle == [bytes(r) for r in plain[1][2][40:]] or middle == plain[1][2][40:], "%s: the middle of the picture, below the counters, is not the console's" % name)
        lit = sum(any(r) for r in rows)
        need(lit == 224 if h == 224 else lit > 224, "%s: only %d of %d lines show something" % (name, lit, h))       # the room there is 256 lines high and goes on at one side: 232 of 240, 256 of 360; the rest is black        # (the hive's first room is 256 lines high: beyond it the view is black, zoomed out, too)
    need(checks(deck[0]) == checks(deck_fill[0]) and deck[1] == deck_fill[1], "on the deck zoomed out is not the same as Fill the window")
    # the variants (dkc2.ini only): the scale follows the room; the view stops at a room's end, at the sides or at all four
    black_columns = lambda x: sum(not any(r[c * 3:c * 3 + 3] != b"\0\0\0" for r in x[1][2]) for c in range(x[1][0]))
    black_lines = lambda x: sum(not any(r) for r in x[1][2])
    told = []
    for name, kw in (("room", dict(follows="room")), ("slide", dict(end="slide")), ("room_slide", dict(follows="room", end="slide")), ("room_both", dict(follows="room", end="slide_both"))):
        x = go(name, "zoom", 2, least=1, **kw)
        need(checks(x[0]) == a and pictures(x[0]) == pictures(plain[0]), "the game differs with " + name)
        w, h = x[1][:2]
        need(256 <= w <= 640 and 224 <= h <= 360, "%s: the picture is %d x %d" % (name, w, h))
        told.append("%s %d x %d, black: %d columns, %d lines" % (name, w, h, black_columns(x), black_lines(x)))
    told.append("level, middle %d x %d, black: %d columns, %d lines" % (far[1][0], far[1][1], black_columns(far), black_lines(far)))
    slide, middle = go("deck_slide", "window", 3, end="slide"), deck_fill
    need(checks(slide[0]) == checks(middle[0]) and pictures(slide[0]) == pictures(middle[0]), "the game differs on the deck with the view that stops at the room")
    need(black_columns(slide) <= black_columns(middle), "on the deck the view that stops at the room has more black columns (%d) than the other (%d)" % (black_columns(slide), black_columns(middle)))
    return "%d frames equal; hive %d x %d, at the furthest %d x %d; deck %d x %d as without; %s" % ((len(a),) + sizes[2] + sizes[3] + sizes[4] + ("; ".join(told),))

def damaged_states():
    """cut, changed, foreign and swapped files: refused with a sentence, the running game untouched; also with a right checksum over wrong content"""
    folder = fresh("damaged")
    run(folder, Script(1500).key("F5").at(150).do("quit"), env={"DKC2_RANDOM": 1, "DKC2_LEVEL": 3})
    path = folder + "/states/quick.state"
    good, r = data(path), random.Random(1)
    head = 32 + 128 * 112 * 3
    def sealed(d): d = bytearray(d); d[16:20] = struct.pack("<I", zlib.crc32(d[20:])); return bytes(d)
    def change(d, at, v): d = bytearray(d); d[at:at + len(v)] = v; return bytes(d)
    cases = [("empty", b""), ("12 bytes", good[:12]), ("no machine", good[:head]), ("foreign", b"PK\3\4" + good[4:]), ("text", b"hello" * 10000), ("longer", good + b"x"),
             ("version", sealed(change(good, 12, b"\7"))), ("machine's version", sealed(change(good, head + 4, b"\x63")))]
    cases += [("cut at %d" % n, good[:n]) for n in r.sample(range(len(good)), 8)]
    cases += [("changed at %d" % n, change(good, n, bytes([good[n] ^ 1 << r.randrange(8)]))) for n in r.sample(range(12, len(good)), 12)]
    slots = ["quick"] + ["slot-%d" % i for i in range(1, 7)]                 # seven files are tried in one run
    end = 300 + 12 * len(slots) + 40
    plain = checks(run(folder, "10:memory,%d:quit" % end, env={"DKC2_TRACE": 1}))       # nobody loads anything
    def seven(first):
        mine = os.path.join(OUT, "players", "damaged_%d" % first)
        shutil.rmtree(mine, ignore_errors=True)
        shutil.copytree(folder, mine)
        some = cases[first:first + len(slots)]
        s = Script(300)
        for i, (name, d) in enumerate(some):
            open("%s/states/%s.state" % (mine, slots[i]), "wb").write(d)
            s.do("load=%d" % i, gap=12)
        text = run(mine, "%s,%d:quit" % (s, end), env={"DKC2_TRACE": 1})
        need(text.count("Not loaded.") == len(some) and "Loaded:" not in text, "%d of %d refused (%s): %s" % (text.count("Not loaded."), len(some), [c[0] for c in some], re.findall("say: .*", text)))
        need(checks(text) == plain and len(plain) > 100, "the running game changed: %s" % [c[0] for c in some])
    with ThreadPoolExecutor(args.jobs) as pool: list(pool.map(seven, range(0, len(cases), len(slots))))
    open(path, "wb").write(cases[-1][1])
    text = run(folder, Script(TITLE).key("Escape", "Down", "Down", "Return").at(3).do("shot=%s/damaged_slot.png" % SHOTS).key("Return").at(5).key("Escape", "Escape").at(5).do("memory", "quit"))
    need("Not loaded." in text and memory(text), "the menu and a damaged state")
    # a right checksum: made by somebody on purpose. Refused or played, but never a crash or a hang
    made = []
    for i in range(40):
        d = bytearray(good)
        for _ in range(r.choice((1, 4, 40, 400))):
            at = r.choice((r.randrange(head, head + 130), r.randrange(len(good) - 900, len(good)), r.randrange(head, len(good)), r.randrange(len(good) - 67000, len(good))))
            d[at] = r.choice((0, 255, r.randrange(256)))
        made.append(sealed(d))
    def own(i):
        mine = fresh("sealed_%d" % i)
        os.mkdir(mine + "/states")
        open(mine + "/states/quick.state", "wb").write(made[i])
        text = run(mine, "150:load=0,300:quit", code=None, timeout=60)
        need("say: Loaded" in text or "Not loaded" in text, "neither loaded nor refused: %s" % text[-300:])
        need(" end: " in text or "failure:" in text, "the program died without a word (%s): %s" % (mine, text[-500:]))
        return "Not loaded" in text
    with ThreadPoolExecutor(args.jobs) as pool: answers = list(pool.map(own, range(len(made))))
    refused, played = sum(answers), len(answers) - sum(answers)
    return "%d files refused; of %d with a right checksum %d refused, %d loaded" % (len(cases), refused + played, refused, played)


# ---- rewind ----------------------------------------------------------------------------------------------------------

def rewind_same():
    """back and on again, many times: buttons depend on the frame's number only, so every frame played again must be the frame it was: memory and picture"""
    told = []
    for seed, level, begin in ((1, 3, 1500), (2, 9, 1700), (0, None, 500)):
        folder = fresh("rewind_%d" % seed)
        s, r = Script(begin), random.Random(seed)
        for i in range(8): s.do("key+R").at(r.choice((3, 20, 100, 250))).do("key-R").at(r.choice((10, 60, 200)))
        s.do("key+R").at(4000).do("shot=%s/rewind_end_%d.png" % (SHOTS, seed), "key-R").at(200).do("quit")
        env = {"DKC2_RANDOM": seed, "DKC2_TRACE": 1}
        if level is not None: env["DKC2_LEVEL"] = level
        text = run(folder, s, env=env, timeout=200)
        end = re.search(r"rewind (\d+) frames, (\d+) bytes, wrong (\d+)", text)
        lines, seen, again, newest = checks(text), {}, 0, 0
        for frame, h, lv in lines:
            if frame < newest: again += 1; need(h in seen.get(frame, ()), "seed %d: frame %d is another one the second time" % (seed, frame))
            seen.setdefault(frame, set()).add(h)
            newest = max(newest, frame)
        shown = {}
        for frame, w, h in pictures(text):
            need(shown.setdefault(frame, (w, h)) == (w, h), "seed %d: picture %d is another one the second time" % (seed, frame))
        need(end[3] == "0", "seed %d: %s frames were not those of the history" % (seed, end[3]))
        need(again > 1000 and "as far back as it goes" in text, "seed %d: only %d frames again" % (seed, again))
        told.append("%d frames again, %d bytes" % (again, int(end[2])))
    return "; ".join(told)

def less_delay():
    """"Less button delay" on and off with the same buttons: every checkpoint's memory and every piece of sound equal, each picture one blank sooner, also behind a state
    loaded, a reset and rewinding; with --parity the setting does nothing. (All levels, and the pictures that may differ: tools/check_early.py)"""
    def play(name, value, script, *extra):
        folder = fresh("delay_" + name)
        open(folder + "/dkc2.ini", "w").write("less_delay = %s\n" % value)
        text = run(folder, script, *extra, env={"DKC2_RANDOM": 3, "DKC2_LEVEL": 7, "DKC2_TRACE": 1}, timeout=200)
        need("wrong 0" in text, "rewinding: %s" % re.findall("rewind .*", text)[-1:])
        return text
    s = Script(1700).do("save=1").at(200).do("load=1").at(150).do("key+R").at(60).do("key-R").at(150).do("reset").at(200).do("quit")
    (off, on), told = [play(n, v, s) for n, v in (("off", "off"), ("on", "on"))], []
    for what in (r"^CHECK .*", r"^SOUND .*"):
        a, b = re.findall(what, off, re.M), re.findall(what, on, re.M)
        need(len(a) > 1500 and a == b, "%s: %d and %d lines, the first other one is number %s" % (what, len(a), len(b), next((i for i, (x, y) in enumerate(zip(a, b)) if x != y), "-")))
    usual, sooner = {}, {}
    for frame, w, h in pictures(off): need(usual.setdefault(frame, (w, h)) == (w, h) or frame < 2000, "picture %d is not always the same" % frame)
    n = wrong = 0
    for frame, w, h in pictures(on):
        if frame + 1 not in usual: continue
        n += 1; wrong += usual[frame + 1] != (w, h)
    need(n > 2000 and wrong <= 12, "%d of %d pictures are not the console's next one" % (wrong, n))
    s = Script(900).do("quit")
    a, b = [pictures(play(n, v, s, *extra)) for n, v, extra in (("plain", "off", ()), ("parity", "on", ("--parity",)))]
    need(a == b and len(a) > 800, "--parity: other pictures")
    return "%d pictures one blank sooner, %d others" % (n - wrong, wrong)

def rewind_size():
    """what the history costs"""
    folder = fresh("rewind_size")
    text = run(folder, Script(4500).do("quit"), env={"DKC2_RANDOM": 1, "DKC2_LEVEL": 3}, timeout=150)
    end = re.search(r"rewind (\d+) frames, (\d+) bytes", text)
    n, b = int(end[1]), int(end[2])
    need(n > 2000, "only %d frames" % n)
    return "%.0f bytes a frame: 64 MiB last %.0f minutes" % (b / n, 64 * 2**20 / (b / n) / 3606)


# ---- comforts of a PC (pc/src/ui_extra.c) ------------------------------------------------------------------------------

def screenshot():
    """F12: the picture just shown, the console's own pixels, 256 and 512 wide, whatever the window and the scaling; numbers go on; also when frozen"""
    folder = fresh("screenshot")
    open(folder + "/dkc2.ini", "w").write("scaling = crt\n")
    s = Script(TITLE).do("size=1000x700").key("F12").at(400).do("random=1").at(1100).key("F12").key("P").at(4).key("F12").key("P").at(20).do("quit")
    text = run(folder, s, env={"DKC2_LEVEL": 3, "DKC2_TRACE": 1})
    names = re.findall(r"say: Saved (screenshots/dkc2-000\d.png)", text)
    need(names == ["screenshots/dkc2-000%d.png" % i for i in (1, 2, 3)], "messages: %s" % names)
    widths = []
    for i, name in enumerate(names):
        w, h, rows = png(os.path.join(folder, name))
        c = 0
        for row in rows: c = (c * 31 + zlib.crc32(b"".join(bytes((row[x + 2], row[x + 1], row[x], 255)) for x in range(0, w * 3, 3)))) & 0xFFFFFFFF
        shown = pictures(text[:text.index("say: Saved " + name)])[-1]
        need(h == 224 and (w, "%08X" % c) == shown[1:], "%s: %d x %d, %08X, but the picture shown was %s" % (name, w, h, c, shown))
        widths.append(w)
    need(widths[0] == 512 and widths[1:] == [256, 256], "widths %s" % widths)
    run(folder, Script(TITLE).key("F12").at(5).do("quit"))
    need(sorted(os.listdir(folder + "/screenshots")) == ["dkc2-000%d.png" % i for i in (1, 2, 3, 4)], "after a restart: %s" % os.listdir(folder + "/screenshots"))
    return "3 of 3 are the picture shown, widths %s" % widths


def tv_look():
    """Scanlines: dark between the lines, the lines themselves as before. CRT: coloured stripes, too. A small window: as Sharp. Normally Sharp"""
    got = {}
    for mode in ("sharp", "scanlines", "crt"):
        folder = fresh("tv_" + mode)
        open(folder + "/dkc2.ini", "w").write("scaling = %s\n" % mode)
        s = Script(TITLE)
        for size in ("1195x896", "400x300"): s.do("size=" + size, "hush").at(3).do("shot=%s/tv_%s_%s.png" % (SHOTS, mode, size)).at(3)
        run(folder, s.do("quit"))
        need(setting(folder, "scaling") == mode, "scaling is " + setting(folder, "scaling"))
        got[mode] = [png("%s/tv_%s_%s.png" % (SHOTS, mode, size))[2] for size in ("1195x896", "400x300")]
    light = lambda rows, y: sum(rows[y]) / len(rows[y])
    big = {m: got[m][0] for m in got}
    ys = [y for y in range(200, 420, 4) if light(big["sharp"], y + 1) > 20]                 # four rows for each line of the console
    need(len(ys) > 20, "nothing to see")
    def share(mode, k): return sum(light(big[mode], y + k) for y in ys) / sum(light(big["sharp"], y + k) for y in ys)
    rows = [share("scanlines", k) for k in range(4)]                                 # 1 - 0.45 * (distance from the line's middle) cubed, the lowest row darkest
    need(all(abs(v - w) < 0.01 for v, w in zip(rows, (0.944, 1, 0.944, 0.55))), "scanlines: light of a line's rows: %s" % rows)
    need(share("crt", 3) < share("crt", 1) - 0.2, "crt: no gaps")
    stripes = [sum(big["crt"][y + 1][x * 3 + c] for y in ys for x in range(300, 900) if x // 2 % 3 == k) for c in range(3) for k in range(3)]
    need(all(stripes[c * 3 + c] > 1.05 * max(stripes[c * 3 + k] for k in range(3) if k != c) for c in range(3)), "crt: no stripes: %s" % stripes)
    need(got["scanlines"][1] == got["sharp"][1] == got["crt"][1], "a window without room for gaps is not left alone")
    return "light of a line's four rows: %s" % ", ".join("%.2f" % v for v in rows)


def slot(folder, name): return data("%s/states/%s.state" % (folder, name))
def lasting(d): return d and d[32:]                    # a state without its checksum and time

def autosave():
    """a state at the start of each level, the last three, newest first; none for a demonstration, a bonus room, the same level again (it replaces) or when
    switched off; the battery memory stays; each can be loaded"""
    folder = fresh("autosave")
    s, levels = Script(1), (3, 9, 12, 12, 21, 111)                                  # 9: a boss; 111: a bonus room
    for i, n in enumerate(levels):
        s.do("level=%d" % n).at(1700)
        if i == 2: s.do("battery=77")
        s.do("reset").at(5)
    text = run(folder, s.do("quit"), env={"DKC2_RANDOM": 1, "DKC2_TRACE": 1}, timeout=200)
    saved = re.findall(r"^autosave: level (\w+), kind (\d), (\w+)", text, re.M)
    need(saved == [("3", "0", "ok"), ("9", "3", "ok"), ("C", "0", "ok"), ("C", "0", "ok"), ("15", "0", "ok")], "saved: %s" % saved)
    for m in re.finditer(r"^autosave", text, re.M):                                  # right at the beginning, and in the light
        before = [l for l in re.findall(r"^CHECK .* mode (\w+)", text[:m.start()], re.M)][-120:]
        need(before[-1] == "8819" and before[0] != "8819", "not the start of a level: %s" % before[:3])
    need(sorted(os.listdir(folder + "/states")) == ["level-1.state", "level-2.state", "level-3.state"], "files: %s" % os.listdir(folder + "/states"))
    battery = data(folder + "/dkc2.srm")
    text = run(folder, Script(200).do("load=9").at(60).do("load=10").at(60).do("load=11").at(60).do("memory", "quit"), env={"DKC2_TRACE": 1})
    seen = [int(re.search(r"^CHECK \d+ \w+ level (\d+)", part, re.M)[1]) for part in text.split("say: Loaded: ")[1:]]
    need(seen == [21, 12, 9], "in the files: levels %s" % seen)
    need(re.findall("Loaded: (.*)", text) == ["Latest level", "Level before", "Two levels ago"], "names: %s" % re.findall("Loaded: (.*)", text))
    need(data(folder + "/dkc2.srm") == battery, "the battery memory changed")
    folder = fresh("autosave_off")
    open(folder + "/dkc2.ini", "w").write("autosave = off\n")
    text = run(folder, Script(1700).do("quit"), env={"DKC2_RANDOM": 1, "DKC2_LEVEL": 3})
    need("autosave" not in text and "stopped: where 1, nothing" in text and not os.path.exists(folder + "/states"), "switched off: %s" % text[-300:])
    folder = fresh("autosave_demo")                                                 # nobody touches anything: the title, then demonstrations
    text = run(folder, Script(5200).do("where", "quit"), env={"DKC2_TRACE": 1}, timeout=120)
    need(re.search(r"^CHECK .* mode 8819", text, re.M), "no demonstration was seen")
    need("autosave" not in text and "nothing to go on" in text and not os.path.exists(folder + "/states"), "a demonstration was saved")
    return "levels %s kept" % seen


def autosave_killed():
    """killed at every step of saving a level's start, and with a full disk: every file is whole, and nothing that was there is lost but the oldest"""
    s = Saving("levels", "levels", "states/level-1.state", None)
    subprocess.run(["gcc", "-shared", "-fPIC", "-O1", "-o", OUT + "/levels.so", OUT + "/levels.c", "-ldl"], check=True) if open(OUT + "/levels.c", "w").write(FAULTS) else None
    # three levels are there, and a state in the menu before the fourth, so that each try is short
    p = Script(1)
    for n in (3, 9, 12): p.do("level=%d" % n).at(1500).do("reset").at(5)
    p.at(900).do("save=1").at(5).do("quit")
    run(s.start, p, env={"DKC2_RANDOM": 1}, timeout=150)
    names = ["level-1", "level-2", "level-3"]
    old = [slot(s.start, n) for n in names]
    need(all(old), "no three levels to begin with")
    s.script = Script(150).do("level=21", "load=1").at(700).do("quit")
    folder, text, new = s.go("whole", DKC2_RANDOM="1")
    need("autosave: level 15, kind 0, ok" in text, "the fourth level was not saved: %s" % text[-500:])
    now = [slot(folder, n) for n in names]
    need(now[1:] == old[:2] and lasting(now[0]) not in [lasting(o) for o in old], "they did not move on")
    steps = open(folder + ".log").read().splitlines()
    def one(k):
        folder, text, _ = s.go(str(k), DKC2_RANDOM="1", FAULT_AT=k)
        have = [slot(folder, n) for n in names]
        for h in have: need(h is None or h in old or lasting(h) == lasting(now[0]), "step %d of %d (%s): a broken file" % (k, len(steps), steps[k - 1]))
        need(old[0] in have and old[1] in have, "step %d of %d (%s): an older level is lost" % (k, len(steps), steps[k - 1]))
        shutil.rmtree(folder)
    with ThreadPoolExecutor(args.jobs) as pool: list(pool.map(one, range(1, len(steps) + 1)))
    first = next(i for i, l in enumerate(steps) if "level-new" in l) + 1
    folder, text, _ = s.go("full", DKC2_RANDOM="1", FAULT_AT=first, FAULT_FULL="1")
    need([slot(folder, n) for n in names] == old and "could not be saved" in text, "disk full: %s" % text[-400:])
    return "%d steps" % len(steps)


def go_on():
    """closed in the middle of a game: the next start offers to go on and does so exactly there; or not; asked again if the window is closed at the question;
    also closed on the map, while a level loads, when frozen; not asked after the title"""
    ask = {"DKC2_NEW": None}
    env = {"DKC2_RANDOM": 1, "DKC2_TRACE": 1, "DKC2_LEVEL": 3}
    folder, n = fresh("go_on"), 0
    whole = run(fresh("go_on_whole"), Script(2300).do("quit"), env=env)
    text = run(folder, Script(1700).do("battery=5").at(40).do("quit"), env=env)
    need(setting(folder, "stopped") == "on" and slot(folder, "when-you-quit"), "nothing was kept: %s" % text[-300:])
    kept = data(folder + "/dkc2.srm")
    run(folder, Script(700).do("quit"))                                             # the game puts its battery memory in order at the title, as it always does
    battery = data(folder + "/dkc2.srm")                                            # newer than what the state has inside: the state must not bring the old one back
    need(battery != kept, "the game left the rubbish alone: nothing to tell the two apart by")
    settings = ini(folder)
    open(folder + "/dkc2.ini", "w").write(re.sub(r"(?m)^stopped = off", "stopped = on ", settings))
    text = run(folder, Script(20).do("shot=%s/welcome.png" % SHOTS, "quit"), env=ask)
    need("Welcome back / Go on" in text and setting(folder, "stopped") == "on", "closed at the question: it is not asked again")
    text = run(folder, Script(20).key("Return").at(60).do("quit"), env=ask)
    need("Loaded" not in text and setting(folder, "stopped") == "on", "closed right after Go on: it is not asked again")
    text = run(folder, Script(20).key("Return").at(500).do("quit"), env=dict(env, **ask))
    need("say: Loaded: When you quit" in text, "Go on does not: %s" % text[-300:])
    after = text[text.index("say: Loaded"):]
    lines = [l for l in checks(after) if l[0] <= checks(whole)[-1][0]]
    n = same_from(checks(whole), lines, "after going on: memory", 200)
    need(data(folder + "/dkc2.srm") == battery, "the battery memory changed")
    need(not slot(folder, "before-loading"), "the empty title was kept")
    need(setting(folder, "stopped") == "on", "going on and closing again: no offer the next time")
    text = run(folder, Script(20).key("Down", "Return").at(400).do("where", "quit"), env=ask)
    need("Loaded" not in text and "where: 0" in text and setting(folder, "stopped") == "off", "Start from the title does not")
    text = run(folder, Script(20).do("where", "quit"), env=ask)
    need("Welcome" not in text, "asked after closing at the title")
    # other moments
    loading = int(re.search(r"^CHECK (\d+) .* mode 87E1", whole, re.M)[1])          # there is a checkpoint here, but the level begins 150 pictures later
    for name, s in (("loading", Script(loading).do("quit")), ("frozen", Script(1700).key("P").at(5).do("quit")), ("menu", Script(1700).key("Escape", "Up", "Return", "Down", "Return").at(5))):
        folder = fresh("go_on_" + name)
        text = run(folder, s, env=env)
        need("stopped: where 1, kept" in text, "%s: %s" % (name, text[-300:]))
        text = run(folder, Script(20).key("Return").at(300).do("where", "quit"), env=ask)
        need("Loaded: When you quit" in text and "where: 1" in text, "%s, then: %s" % (name, text[-300:]))
    folder = fresh("go_on_map")
    presses = Script(700)
    for i in range(16): presses.key("Return", gap=43)
    text = run(folder, presses.at(60).do("where", "quit"))
    need("where: 2" in text and "stopped: where 2, kept" in text, "on the map: %s" % text[-400:])
    text = run(folder, Script(20).key("Return").at(200).do("where", "quit"), env=ask)
    need("where: 2" in text, "back on the map: %s" % text[-300:])
    open(folder + "/states/when-you-quit.state", "r+b").write(b"rubbish")
    text = run(folder, Script(20).at(200).do("memory", "quit"), env=ask)
    need("Welcome" not in text and memory(text), "a damaged file is offered")
    return "%d frames of logic after going on as in the uninterrupted run; also while loading, frozen, from the menu, on the map" % n


def freeze():
    """P holds the game, N goes on by one picture, P lets go: not one frame is lost or added; silent; Select and Start still open the menu; a state loaded meanwhile is shown"""
    env = {"DKC2_RANDOM": 2, "DKC2_TRACE": 1, "DKC2_LEVEL": 3}
    whole = run(fresh("freeze_whole"), Script(2000).do("quit"), env=env)
    folder = fresh("freeze")
    s = Script(1600).key("P").at(30).do("where", "shot=%s/frozen.png" % SHOTS).at(100).do("where")
    for i in range(5): s.key("N").at(6).do("where")
    s.key("N", "N", "N", gap=8).do("where").key("Pause").at(100).do("where").at(300).do("quit")
    text = run(folder, s, env=env)
    frames = [int(f) for f in re.findall(r"where: \d, frame (\d+)", text)]
    steps = [b - a for a, b in zip(frames, frames[1:])]
    need(steps[:7] == [0, 1, 1, 1, 1, 1, 3] and steps[7] > 80, "pictures between: %s" % steps)
    n = same_from(checks(whole), [l for l in checks(text) if l[0] <= checks(whole)[-1][0]], "frozen", 500)
    need([l for l in re.findall(r"^SOUND .*", whole, re.M)][:1500] == [l for l in re.findall(r"^SOUND .*", text, re.M)][:1500], "the sound differs")
    s = Script(TITLE).do("save=1").at(1100).key("P").at(10).do("load=1").at(20).do("shot=%s/frozen_loaded.png" % SHOTS, "where").at(30).do("where", "pad+").at(10)
    s.do("button+back", "button+start", gap=1).at(45).do("button-back", "button-start").at(5).button("b").at(10).do("where", "quit")
    text = run(folder, s, env=dict(env, DKC2_RANDOM=0))
    frames = [int(f) for f in re.findall(r"where: \d, frame (\d+)", text)]
    need(len(set(frames)) == 1 and frames[0] < 600, "frozen, then loaded: frames %s" % frames)
    need(text.count("menu: open") == 1 and "menu: closed" in text, "Select and Start do not open the menu of a frozen game")
    return "%d frames of logic as without" % n


MAPPING = "%s,Turned pad,a:b1,b:b0,x:b2,y:b3,back:b4,guide:b5,start:b6,leftstick:b7,rightstick:b8,leftshoulder:b9,rightshoulder:b10,dpup:b11,dpdown:b12,dpleft:b13,dpright:b14," \
          "leftx:a0,lefty:a1,rightx:a2,righty:a3,lefttrigger:a4,righttrigger:a5,platform:%s,\n"

def controllers():
    """Select and Start held for half a second, not shorter; gamecontrollerdb.txt in the player's folder and beside the program; unplugged: the menu, for player 2, too;
    plugged in again at any time, also in the menu"""
    folder = fresh("controllers")
    hold = lambda s, n: s.do("button+back", "button+start", gap=1).at(n).do("button-back", "button-start").at(12)
    s = hold(Script(300).do("pad+").at(10), 20)
    s.do("memory")
    s = hold(s, 34).button("b").at(5).do("quit")
    text = run(folder, s)
    ident, system = re.search(r"pad: (\w+), (\w+)", text).groups()
    need("menu: open" not in text[:text.index("memory:")] and text.count("menu: open") == 1, "Select and Start: %s" % re.findall("menu: .*", text))
    press = Script(300).do("pad+").at(10).do("button+a").at(4).do("pads", "button-a").at(6).do("quit")
    need(re.findall(r"pads: (\w+)", run(folder, press)) == ["8000"], "the lower button is not B")
    open(folder + "/gamecontrollerdb.txt", "w").write("# mine\n" + MAPPING % (ident, system))
    text = run(folder, press)
    need(re.findall(r"pads: (\w+)", text) == ["0080"] and "Turned pad" in text, "gamecontrollerdb.txt in the player's folder is not read: %s" % text[-300:])
    beside = fresh("controllers_program", rom=False)
    program = shutil.copy(PROGRAM, beside)
    open(beside + "/gamecontrollerdb.txt", "w").write(MAPPING % (ident, system))
    need(re.findall(r"pads: (\w+)", run(fresh("controllers_beside"), press, program=program)) == ["0080"], "gamecontrollerdb.txt beside the program is not read")
    # two pads: the second one goes while player 1 is on the keyboard; it comes back in the menu; then once more while playing
    folder = fresh("controllers_gone")
    s = Script(300).do("pad=1", "pad+").at(5).do("pad=2", "pad+").at(5).button("b").do("key+Right").at(5).do("key-Right").at(3).do("pad-").at(10).do("pad+").at(5)
    s.key("Escape").at(5).do("button+b").at(3).do("pads", "button-b").at(5).do("pad=1", "pad-").at(5).key("Escape").at(20).do("pad+").at(5).do("button+dpup").at(3).do("pads", "button-dpup").at(5).do("quit")
    text = run(folder, s)
    need(text.count("menu: open") >= 1 and "Player 2's controller is gone" in text[:text.index("menu: open")], "player 2's pad: %s" % re.findall("(?:menu|say): .*", text))
    need(re.findall(r"pads: (\w+ \w+)", text) == ["0000 0080", "0800 0000"], "plugged in again: %s" % re.findall("pads: .*", text))
    return "%s, %s" % (ident, system)


def screen_saver():
    """off while the game runs, allowed in the menu, in the background and when frozen"""
    s = Script(300).do("where").key("Escape").at(5).do("where").key("Escape").at(5).do("where", "focus-").at(10).do("where", "focus+").at(10).do("where").key("P").at(10).do("where").key("P").at(10).do("where", "quit")
    got = re.findall(r"screen saver (\w+)", run(fresh("saver"), s))
    need(got == ["off", "allowed", "off", "allowed", "off", "allowed", "off"], "%s" % got)


def window_place():
    """size, place, maximized and fullscreen after a restart, on the screen it was on; never outside, whatever has become of the screens"""
    two, one, small = "1920x1040+0+0,2560x1400+1920+0", "1920x1040+0+0", "1280x680+0+0"
    left = "1920x1040+0+0,1600x860+-1600+100"
    folder = fresh("place")
    def start(screens, *actions):
        text = run(folder, Script(TITLE if "key=F11" in actions else 60).do(*actions, gap=5).at(5).do("quit"), env={"DKC2_SCREENS": screens})
        m = re.search(r"window: (-?\d+),(-?\d+) (\d+)x(\d+) on screen (\d)(.*)", text)
        return tuple(int(v) for v in m.groups()[:5]) + (m[6],)
    need(start(two) == (512, 184, 896, 672, 0, ""), "the very first start is not in the middle")
    need(start(two, "size=1000x750", "move=2500:300")[:2] == (512, 184), "it remembers a place nobody chose")
    for i in range(3): need(start(two) == (2500, 300, 1000, 750, 1, ""), "not where it was, start %d: %s" % (i, start(two)))
    keep = ini(folder)
    def again(screens, wanted, *actions):
        open(folder + "/dkc2.ini", "w").write(keep)
        got = start(screens, *actions)
        need(got == wanted, "on %s: %s, not %s" % (screens, got, wanted))
    again(one, (460, 145, 1000, 750, 0, ""))                                      # that screen is gone
    again(small, (341, 116, 597, 448, 0, ""))      # and the other one is too small
    again("1920x1040+0+0,1024x768+1920+0", (1944, 18, 1000, 750, 1, ""))          # the second one has become smaller
    again(two, (2500, 300, 1000, 750, 1, ""), "move=4000:-50")
    need(start(two) == (3480, 0, 1000, 750, 1, ""), "hanging over the edge: %s" % (start(two),))
    again(two, (2500, 300, 1000, 750, 1, ""), "move=1700:300")                     # across two: three quarters are on the second
    need(start(two) == (1920, 300, 1000, 750, 1, ""), "across two screens: %s" % (start(two),))
    again(left, (460, 145, 1000, 750, 0, ""), "move=-1500:200")
    need(start(left) == (-1500, 200, 1000, 750, 1, ""), "on a screen to the left: %s" % (start(left),))
    again(two, (2500, 300, 1000, 750, 1, ""), "maximize", "move=1920:0")
    need(start(two) == (2500, 300, 1000, 750, 1, ", maximized"), "maximized: %s" % (start(two),))
    need(start(two, "move=0:0", "unmaximize") == (2500, 300, 1000, 750, 1, ", maximized"), "maximized, second start")
    need(start(two) == (460, 145, 1000, 750, 0, ""), "maximized on the other screen: %s" % (start(two),))
    again(two, (2500, 300, 1000, 750, 1, ""), "key=F11", "move=0:0")
    need(start(two) == (460, 145, 1000, 750, 0, ", fullscreen"), "fullscreen on the other screen: %s" % (start(two),))
    need(start(two, "key=F11") == (460, 145, 1000, 750, 0, ", fullscreen") and start(two)[5] == "", "fullscreen left again")
    r, inside = random.Random(3), 0
    for i in range(12):                                                             # any place on any screens
        screens = [(r.randrange(800, 3000), r.randrange(600, 2000), 0, 0)]
        screens += [(r.randrange(800, 3000), r.randrange(600, 2000), r.choice((-3000, screens[0][0])), r.randrange(-500, 500)) for _ in range(r.randrange(3))]
        open(folder + "/dkc2.ini", "w").write("window_x = %d\nwindow_y = %d\nwindow_width = %d\nwindow_height = %d\n" % (r.randrange(-9000, 9000), r.randrange(-3000, 3000), r.randrange(100, 4000), r.randrange(100, 3000)))
        x, y, w, h, n, _ = start(",".join("%dx%d+%d+%d" % s for s in screens))
        sw, sh, sx, sy = screens[n]
        need(sx <= x and sy <= y and x + w <= sx + sw and y + h <= sy + sh and w >= 256 and h >= 224, "%s is outside of %s" % ((x, y, w, h), screens))
        inside += 1
    return "%d of 12 invented ones wholly on a screen" % inside


def new_keys():
    """freezing, the next picture and the screenshot: other keys and buttons, in the file, after a restart; a file from before they existed keeps the player's own keys"""
    folder = fresh("new_keys")
    s = Script(TITLE).key("Escape", *["Down"] * 5).key("Return").key(*["Down"] * 18).key("Return").at(5).key("K").at(5).key("Down", "Return").at(5).key("J").at(5).key("Down", "Return").at(5).key("H").at(5)
    text = run(folder, s.key("Escape", "Escape").at(5).do("quit"))
    need([setting(folder, "key_" + k) for k in ("freeze", "advance", "screenshot")] == ["K", "J", "H"], "in the file: %s\n%s" % ([setting(folder, "key_" + k) for k in ("freeze", "advance", "screenshot")], re.findall("menu: Controls.*", text)[-8:]))
    s = Script(TITLE).key("P", "N", "F12").do("where").at(20).do("where").key("K").at(10).do("where").key("J").at(10).do("where").key("H").at(10).do("where").key("K").at(20).do("where", "quit")
    text = run(folder, s)
    f = [int(v) for v in re.findall(r"where: \d, frame (\d+)", text)]
    need(f[1] > f[0] + 15 and f[3] == f[2] + 1 and f[4] == f[3] and f[5] > f[4] + 10 and text.count("Saved screenshots") == 1, "frames %s" % f)
    folder = fresh("new_keys_old_file")
    open(folder + "/dkc2.ini", "w").write("key_b = P\nkey_y = Pause, F12\npad_x = a\n")
    run(folder, Script(60).do("size=900x700").at(5).do("quit"))                    # so that there is something to write
    need([setting(folder, k) for k in ("key_b", "key_y", "key_freeze", "key_screenshot", "key_advance", "pad_x", "pad_b")] == ["P", "Pause, F12", "none", "none", "N", "a", "none"],
         "an older file: %s" % [setting(folder, k) for k in ("key_b", "key_y", "key_freeze", "key_screenshot", "key_advance", "pad_x", "pad_b")])


def all_together():
    """a play with everything new switched on and used equals the same play with nothing of it: memory, picture and sound of each frame"""
    env = {"DKC2_RANDOM": 4, "DKC2_TRACE": 1, "DKC2_LEVEL": 21}
    plain, busy, n = fresh("all_plain"), fresh("all_busy"), 3400
    open(plain + "/dkc2.ini", "w").write("autosave = off\nless_delay = off\n")
    one = run(plain, Script(n).do("quit"), env=env, program=args.old or PROGRAM, timeout=150)
    open(busy + "/dkc2.ini", "w").write("scaling = crt\nautosave = on\n")
    s, r = Script(100).do("size=1100x800", "move=300:200"), random.Random(4)
    while s.t < 4200:
        what = r.choice(("key=F12", "move=%d:%d" % (r.randrange(900), r.randrange(500)), "key=P", "size=%dx%d" % (r.randrange(300, 1500), r.randrange(230, 1000)), "maximize", "unmaximize", "key=F11", "key=Escape"))
        if what in ("key=P", "key=Escape") and s.t < 1300: continue                   # before that, frames of logic are far apart, and the second press would be lost
        s.at(r.randrange(20, 120)).do(what)
        if what == "key=P": s.at(8).key(*["N"] * r.randrange(4), gap=7).key("P")
        if what == "key=Escape": s.at(9).key("Escape")
    two = run(busy, s.do("quit"), env=env, timeout=200)
    need(two.count("Saved screenshots") > 5 and "autosave: level 15" in two and "stopped: where 1, kept" in two, "nothing was used")
    a, b = checks(one), checks(two)
    m = min(len(a), len(b))
    need(m > 1500 and a[:m] == b[:m], "memory differs, %d frames of logic: %s" % (m, next((x for x in zip(a, b) if x[0] != x[1]), None)))
    a, b = pictures(one), pictures(two)
    p = min(len(a), len(b))
    need(p > 3000, "only %d pictures" % p)
    told = sooner(a, b, "pictures")                                                   # less button delay is on here
    a, b = re.findall(r"^SOUND .*", one, re.M), re.findall(r"^SOUND .*", two, re.M)
    k = min(len(a), len(b))
    need(a[:k] == b[:k], "sound differs")
    return told + "; %d frames of logic, %d pictures, %d pieces of sound equal%s; %d screenshots, %d pictures of the menu or standing still" % (m, p, k, " to the older program's" if args.old else "", two.count("Saved screenshots"), s.t - p)


def older_program():
    """--old PROGRAM: states and settings of an older version are taken over, and its states go on as they did there"""
    if not args.old: return "NOT RUN: no --old PROGRAM given"
    env, folder = {"DKC2_RANDOM": 3, "DKC2_TRACE": 1, "DKC2_LEVEL": 9}, fresh("older_program")
    s = Script(TITLE).do("save=0").at(1100)
    for i in range(1, 7): s.do("save=%d" % i).at(90)
    first = run(folder, s.do("load=3").at(400).do("quit"), env=env, program=args.old)
    first = first[:first.index("say: Loaded")]
    need(first.count("say: Saved") == 7, "the older program saved %d" % first.count("say: Saved"))
    before, n = ini(folder), 0
    for i in range(8):
        text = run(folder, Script(30).do("load=%d" % i).at(300).do("quit"), env=env)
        need("Not loaded" not in text and "say: Loaded" in text, "slot %d: %s" % (i, re.findall("say: .*", text)))
        if i == 7: continue                                                         # "before loading" lies behind the end of the older run
        lines = [l for l in checks(text[text.index("say: Loaded"):]) if l[0] < checks(first)[-1][0]]
        n += same_from(checks(first), lines, "slot %d of the older program" % i, 3)
    # "stopped" is no choice of the player but the mark that a state to go on with was kept; each closing writes it anew (go_on looks at it)
    for line in before.splitlines(): need(line in ini(folder) or line.startswith("stopped"), "a line of the older dkc2.ini is gone: " + line)
    return "8 of 8 states, %d frames of logic as in the older program" % n


# ---- comforts that belong to playing (pc/src/ui_play.c) ----------------------------------------------------------------

def sounds(text): return re.findall(r"^SOUND (\d+) (\w+)", text, re.M)

def sooner(plain, shown, what):
    """with "less button delay" on: each picture is the one `plain` (the same play with it off) shows next, or, where no copy was made or a picture is not
    decided yet, its present one; a few lie between the two (docs/frontend.md: the sea, a button in this very picture). tools/check_early.py says why for each"""
    a, count = {l[0]: l[1:] for l in plain}, [0, 0, 0]
    for l in shown:
        if l[0] in a and l[0] + 1 in a: count[0 if l[1:] == a[l[0] + 1] else 1 if l[1:] == a[l[0]] else 2] += 1
    told = "%d pictures one sooner, %d not, %d others" % tuple(count)
    need(count[0] > 700 and count[1] <= 40 and count[2] <= 12, "%s: %s" % (what, told))
    return told

def fast_forward():
    """held: every frame of the game as without, only sooner; so much sooner as the setting says; what waits for the sound card stays in bounds, no gap; afterwards all is as before"""
    env = {"DKC2_RANDOM": 1, "DKC2_TRACE": 1, "DKC2_LEVEL": 3}
    folders = [fresh("fast_whole"), fresh("fast"), fresh("fast_sooner"), fresh("fast_sooner_whole")]
    for f in folders[:2]: open(f + "/dkc2.ini", "w").write("less_delay = off\n")
    script = Script(300).do("key+Tab").at(500).do("key-Tab").at(300).do("key+Tab").at(700).do("key-Tab").at(800).do("quit")
    whole = run(folders[0], Script(2620).do("quit"), env=env)                         # each action takes 5 more
    text = run(folders[1], script, env=env)
    a, b = dict((l[0], l) for l in pictures(whole)), pictures(text)
    need(all(a[l[0]] == l for l in b), "pictures differ")
    held = sum(300 < l[0] < 795 or 1110 < l[0] < 1805 for l in b)
    need(len(a) - len(b) > 800 and held > 250, "one in four is drawn while the key is held: %d of %d pictures, %d of them then" % (len(b), len(a), held))
    for what, of in (("memory", checks), ("sound", sounds)):
        need(len(of(whole)) > 1500 and of(whole) == of(text), "%s differs" % what)
    text = run(folders[2], script, env=env)                                           # and with less button delay, which rests while the key is held
    need(checks(whole) == checks(text) and sounds(whole) == sounds(text), "memory or sound differs with less button delay")
    a = dict((l[0], l) for l in pictures(run(folders[3], Script(2620).do("quit"), env=env)))
    b = [l for l in pictures(text) if not (300 < l[0] < 810 or 1110 < l[0] < 1820)]
    need(len(b) > 1200 and all(a[l[0]] == l for l in b), "pictures differ with less button delay, first %s" % next((l for l in b if a[l[0]] != l), None))
    told = ["%d pictures equal with less button delay" % len(b)]
    for speed in (2, 4, 10):                                                        # by the computer's clock
        folder, tries = fresh("fast_%d" % speed), []
        open(folder + "/dkc2.ini", "w").write("fast_speed = %d\n" % speed)
        for _ in range(12):
            text = run(folder, Script(1390).do("pad+", "realtime").at(100).do("axis=righttrigger:100").at(120 * speed).do("axis=righttrigger:-100").at(200).do("where", "quit"), env={"DKC2_LEVEL": 3, "DKC2_SOUND_CLOCK": 0})
            m = re.findall(r"fast: (\d+), frame (\d+), (\d+) ms, sound waiting (\d+) of (\d+), gaps (\d+)", text)
            need(len(m) == 2 and m[0][0] == str(speed) and m[1][0] == "0", "the key: %s" % m)
            rate = (int(m[1][1]) - int(m[0][1])) / (int(m[1][2]) - int(m[0][2])) * 1000 / 60.0988
            gaps = int(re.search(r"end: sound gaps (\d+)", text)[1]) - int(m[0][5])
            most, target = int(re.search(r"at most (\d+)", text)[1]), int(re.search(r"end: .* of (\d+), at most", text)[1])
            tries.append("%.2f times, %d gaps, at most %d of %d waiting" % (rate, gaps, most, target))
            if abs(rate - speed) < 0.03 * speed and not gaps and most < 2.5 * target + 1000: break
        else: raise Failed("speed %d: %s" % (speed, "; ".join(tries)))
        told.append(" / ".join(tries))
    return "%d frames of logic as without; " % len(checks(whole)) + "; ".join(told)


def retry():
    """F2 and the right stick: exactly the level's first checkpoint again; only while it is this attempt; a rewind takes it back; the battery memory stays"""
    env = {"DKC2_RANDOM": 1, "DKC2_TRACE": 1, "DKC2_LEVEL": 3}
    whole = run(fresh("retry_whole"), Script(2400).do("quit"), env=env)
    first = int(re.search(r"^CHECK (\d+) .* mode 8819", whole, re.M)[1])
    folder = fresh("retry")
    text = run(folder, Script(1500).do("battery=9").at(20).key("F2").at(300).do("pad+").at(5).button("rightstick").at(500).do("quit"), env=env)
    need(text.count("say: Back at the start") == 2, "not twice: %s" % re.findall("say: .*", text))
    n = 0
    for part in text.split("say: Back at the start")[1:]:
        lines = [l for l in checks(part) if l[0] <= checks(whole)[-1][0]]
        need(lines[0][0] == first + 1, "goes on at frame %d, the level began at %d" % (lines[0][0], first))
        n += same_from(checks(whole), lines, "after a retry", 250)
    need(data(folder + "/dkc2.srm") == bytes((9 + i * 7) & 255 for i in range(2048)), "the battery memory changed")
    # taken back: rewinding leads across the retry to the frames before it
    text = run(fresh("retry_rewind"), Script(1500).key("F2").at(40).do("key+R").at(120).do("key-R").at(200).do("quit"), env=env)
    before = checks(text[:text.index("say: Back at the start")])
    after = checks(text[text.index("say: Back at the start"):])
    turn = max(i for i in range(1, len(after)) if after[i][0] < after[i - 1][0])     # the last step back; the retry had only got to first + 45
    need(first + 60 < after[turn][0] < before[-1][0] and "wrong 0" in text, "rewinding does not lead back: %s, %s" % (after[turn], text[-200:]))
    m = same_from(checks(whole), [l for l in after[turn:] if l[0] <= checks(whole)[-1][0]], "after taking it back", 100)
    # when it is not offered: title, map after the level, another attempt's state, a state from before the program was started
    folder = fresh("retry_not")
    s = Script(TITLE).key("F2").at(1000).do("save=1").at(5).key("F2").at(30).do("load=1").at(60).key("F2").at(40).do("reset").at(1600).do("save=2").at(5).do("load=1").at(60).key("F2").at(5).do("load=2").at(60).key("F2").at(40).do("quit")
    text = run(folder, s, env=env)
    got = re.findall(r"say: (Back|Retry works|The start of this)", text)
    need(got == ["Retry works", "Back", "Back", "The start of this", "Back"], "offered: %s" % got)
    text = run(folder, Script(TITLE).do("load=1").at(60).key("F2").at(5).do("quit"), env=env)
    need("The start of this attempt is not known" in text, "a state from the last time")
    return "%d frames after two retries as in the uninterrupted run, %d after taking one back" % (n, m)


def rumble():
    """off: the pad stays still. On: it shakes for a Kong lost, a life lost, a long fall, as the game's memory says; nothing in the game changes"""
    seen, n = set(), 0
    for seed, level in ((1, 3), (4, 21), (2, 12), (3, 9)):
        env = {"DKC2_RANDOM": seed, "DKC2_TRACE": 1, "DKC2_LEVEL": level}
        got = []
        for on in ("off", "on"):
            folder = fresh("rumble_" + on)
            open(folder + "/dkc2.ini", "w").write("rumble = %s\n" % on)
            text = run(folder, Script(300).do("pad+").at(4500).do("quit"), env=env, timeout=300)
            events, shakes = re.findall(r"rumble: ([\w ]+), frame (\d+)", text), [int(v) for v in re.findall(r"shakes: (\d+)", text)]
            got.append((checks(text), events, [v for v in shakes if v]))
        need(got[0][0] == got[1][0], "the game changes")
        need(not got[0][2] and len(got[1][2]) == len(got[1][1]), "off: %s; on: %s for %s" % (got[0][2], got[1][2], got[1][1]))
        seen |= {e for e, _ in got[1][1]}
        n += len(got[1][1])
    need({"Kong lost", "life lost"} <= seen, "only %s" % seen)
    return "%d times: %s" % (n, ", ".join(sorted(seen)))


def wave(path):                                        # DKC2_WAVE: 16 bits, stereo, as the console makes it
    d = open(path, "rb").read()
    return struct.unpack("<%dh" % (len(d) // 2), d)

def volumes():
    """music and effects apart. 100 and 100: every sample as before. Each alone, added up: the whole. In a stretch without effects, effects 0 changes nothing and music 0 is silence"""
    got = {}
    for name, music, effects in (("both", 100, 100), ("music", 100, 0), ("effects", 0, 100), ("half", 70, 70)):
        folder = fresh("volumes_" + name)
        open(folder + "/dkc2.ini", "w").write("music_volume = %d\neffects_volume = %d\n" % (music, effects))
        text = run(folder, Script(3000).do("quit"), env={"DKC2_RANDOM": 1, "DKC2_LEVEL": 3, "DKC2_TRACE": 1, "DKC2_WAVE": folder + "/wave"})
        got[name] = (checks(text), sounds(text), wave(folder + "/wave"), [int(v) for v in re.findall(r"^EFFECTS (\d+)", text, re.M)])
    need(all(got[n][0] == got["both"][0] for n in got), "the game's memory or the sound chip's changes")
    if args.old:
        text = run(fresh("volumes_old"), Script(3000).do("quit"), env={"DKC2_RANDOM": 1, "DKC2_LEVEL": 3, "DKC2_TRACE": 1}, program=args.old)
        need(sounds(text) == got["both"][1], "100 and 100 is not the older program's sound")
        need(checks(text) == got["both"][0], "the sound chip's memory is not the older program's")
    # The effects have an echo of their own beside the chip's. If every note counts as an effect's (the flags are read from the sound program's code, 8 bytes that
    # are not 0), it must be the whole echo: effects 0 then leaves nothing but what rounding makes
    folder = fresh("volumes_echo")
    open(folder + "/dkc2.ini", "w").write("effects_volume = 0\n")
    run(folder, Script(3000).do("quit"), env={"DKC2_RANDOM": 1, "DKC2_LEVEL": 3, "DKC2_TRACE": 1, "DKC2_WAVE": folder + "/wave", "DKC2_EFFECT_FLAGS": "0768"})
    left = max(map(abs, wave(folder + "/wave")))
    need(left <= 4, "the second echo is not the chip's: %d left over" % left)
    both, music, effects, half = (got[n][2] for n in ("both", "music", "effects", "half"))
    need(len(both) == len(music) == len(effects), "lengths")
    worst = max(abs(a - b - c) for a, b, c in zip(both, music, effects) if abs(a) < 32000)
    loud = max(map(abs, both))
    need(worst <= 40 and loud > 3000, "the two together are off by %d of %d" % (worst, loud))
    need(max(abs(h - 0.49 * a) for a, h in zip(both, half) if abs(a) < 32000) <= 1, "both at 70: not 0.49 of it")
    quiet = got["both"][3].index(1)                      # pictures before the first effect
    k = sum(int(n) for n, _ in got["both"][1][:quiet - 1]) * 2
    need(quiet > 60 and music[:k] == both[:k] and not any(effects[:k]), "before the first effect")
    size, at, free, still, most = [int(n) for n, _ in got["both"][1]], 0, 0, 0, 0      # long after an effect only the tune sounds: nothing may be left of the effects
    for one, flag in zip(size, got["both"][3]):
        free = 0 if flag else free + 1
        if free > 90: still += 1; most = max(most, max(map(abs, effects[at * 2:(at + one) * 2])))
        at += one
    need(still > 300 and most <= 8, "%d pictures long after an effect, up to %d" % (still, most))
    need(max(map(abs, effects)) > 1000 and max(map(abs, music)) > 1000, "one of them is always silent")
    return "%d samples; the two together off by at most %d of %d; %d pictures long after an effect: the effects' part at most %d; the echo is right to %d" % (len(both) // 2, worst, loud, still, most, left)


def all_sprites():
    """without the limit: the same memory; pictures differ only where the console drops sprites, and there are such; the limit is there again when it is switched off"""
    n = more = 0
    for seed, level in ((1, 107), (4, 21)):                                         # 107: more than 34 tiles on a line (docs/video.md)
        got = []
        for on in ("off", "on"):
            folder = fresh("sprites_" + on)
            open(folder + "/dkc2.ini", "w").write("all_sprites = %s\n" % on)
            got.append(run(folder, Script(3500).do("quit"), env={"DKC2_RANDOM": seed, "DKC2_TRACE": 1, "DKC2_LEVEL": level}, timeout=300))
        need(checks(got[0]) == checks(got[1]), "the game changes")
        a, b = pictures(got[0]), pictures(got[1])
        dropped = {int(f) for f in re.findall(r"^DROPPED (\d+)", got[0], re.M)}
        need(len(a) == len(b) and dropped == {int(f) for f in re.findall(r"^DROPPED (\d+)", got[1], re.M)}, "other pictures")
        differ = {x[0] for x, y in zip(a, b) if x != y}
        need(differ <= dropped, "pictures differ where nothing was dropped: %s" % sorted(differ - dropped)[:5])
        n += len(a); more += len(differ)
    need(more > 0, "no picture shows more: the test shows nothing")
    return "%d of %d pictures show more" % (more, n)


def play_together():
    """everything of ui_play.c switched on and used, against the play without: the game's memory and the sound chip's at every checkpoint"""
    env = {"DKC2_RANDOM": 4, "DKC2_TRACE": 1, "DKC2_LEVEL": 21}
    plain, busy = fresh("play_plain"), fresh("play_busy")
    open(plain + "/dkc2.ini", "w").write("autosave = off\n")
    one = run(plain, Script(3400).do("quit"), env=env, program=args.old or PROGRAM, timeout=300)
    open(busy + "/dkc2.ini", "w").write("all_sprites = on\nrumble = on\nmusic_volume = 60\neffects_volume = 30\nfast_speed = 7\nscaling = crt\nwide_view = 16:9\n")
    s, r = Script(100).do("pad+"), random.Random(5)
    while s.t < 3300: s.at(r.randrange(20, 200)).do("key+Tab").at(r.randrange(5, 200)).do("key-Tab")
    two = run(busy, s.at(40).do("quit"), env=env, timeout=300)
    a, b = checks(one), checks(two)
    m = min(len(a), len(b))
    need(m > 1500 and a[:m] == b[:m], "memory differs, %d frames of logic: %s" % (m, next((x for x in zip(a, b) if x[0] != x[1]), None)))
    need(two.count(" fast: 7") > 5 and "shakes: " in two, "nothing was used")
    return "%d frames of logic equal%s" % (m, " to the older program's" if args.old else "")


# ---- time ------------------------------------------------------------------------------------------------------------

def quiet_moment(what, once):
    """once() returns (good, text). Up to four tries, all of them told: a computer busy with other things stops the program now and then for longer than the
    sound lasts (the log says for each gap how much of the time was our own work); a fault of the program is there in every try"""
    tries = []
    for _ in range(4):
        good, text = once()
        tries.append(text)
        if good: return "%s: %s%s" % (what, text, " (try %d; before: %s)" % (len(tries), " | ".join(tries[:-1])) if len(tries) > 1 else "")
    raise Failed("%s, 4 tries: %s" % (what, " | ".join(tries)))

def pace():
    """60.0988 pictures a second by the clock, with vsync on and off"""
    def once(vsync):
        folder = fresh("pace_" + vsync)
        open(folder + "/dkc2.ini", "w").write("vsync = %s\n" % vsync)
        text = run(folder, Script(120).do("memory").at(900).do("memory", "quit"), real_time=True)
        (f0, t0), (f1, t1) = [(int(a), float(b)) for a, b in re.findall(r"frame (\d+), sound \w+, clock ([\d.]+)", text)]
        rate, late = (f1 - f0) / (t1 - t0), int(re.search(r"late (\d+)", text)[1])
        return abs(rate - 60.0988) < 0.02 and not late, "%.4f a second, much too late %d times" % (rate, late)
    return "; ".join(quiet_moment("vsync " + v, lambda: once(v)) for v in ("off", "on"))

def sound():
    """no gaps, and a steady delay, with sound cards whose clocks are 0.3 % fast and slow; the device goes away and comes back"""
    def once(clock):
        text = run(fresh("sound_%d" % clock), Script(60).at(1200).do("quit"), real_time=True, env={"DKC2_SOUND_CLOCK": clock})
        gaps, level, target, most, late = re.search(r"sound gaps (\d+), waiting (\d+) of (\d+), at most (\d+); late (\d+)", text).groups()
        whose = ", ".join("%s ms, ours %s" % g for g in re.findall(r"gap in the sound: (\d+) ms .* of which (\d+) ms", text))
        return gaps == "0" and 0.5 < int(level) / int(target) < 1.6, "%s gaps%s, %s of %s waiting" % (gaps, " (%s)" % whose if whose else "", level, target)
    told = [quiet_moment("clock %+d" % c, lambda: once(c)) for c in (0, 3000, -3000)]
    text = run(fresh("sound_gone"), Script(100).do("noaudio").at(20).do("memory").at(200).do("memory", "quit"), real_time=True)
    seen = re.findall(r"sound (on|off), clock", text)
    need(len(seen) == 2 and seen[1] == "on", "the device went away and did not come back: %s" % seen)
    return "; ".join(told)

def timing_log():
    """the timing log (pc/src/sdl_log.c): none while the setting is off; on, it tells what the computer is like, names the picture that was kept waiting on purpose and the
    ones that came late after it, and names no folder; the log of the start before is kept; the menu begins one; a play is the same play with it"""
    folder, stall = fresh("timing_log"), 70
    s = Script(TITLE).at(200)
    at = s.t
    s.do("stall=%d" % stall).at(420).do("quit")
    env = {"DKC2_SOUND_CLOCK": 0, "DKC2_DISPLAY_HZ": 60}
    run(folder, s, real_time=True, env=env)
    need(not [f for f in os.listdir(folder) if "log" in f], "a log although the setting is off: %s" % os.listdir(folder))
    open(folder + "/dkc2.ini", "w").write("timing_log = on\nframe_pacing = original\n")      # lateness is against the console's clock; with the display's pace: frame_pacing
    run(folder, s, real_time=True, env=env)
    log = open(folder + "/dkc2-log.txt", encoding="utf-8").read()
    for wanted in ("timing log, begun 20", "program: built ", "SDL_Delay(1) lasted", "display 1 of 1:", " Hz", "renderer software", "setting vsync off", "sound dummy, 48000 Hz", "less button delay on",
                   "rewind on", "wide view 4:3", "the log ends"):
        need(wanted in log, "the log lacks \"%s\":\n%s" % (wanted, log[:3000]))
    kept = re.search(r"picture %d  frame \d+ .*?([\d.]+) of work;.* keys ([\d.]+) " % at, log)
    need(kept and float(kept[1]) >= stall and float(kept[2]) >= stall, "picture %d was kept for %d ms, and the log says: %s" % (at, stall, re.findall(r".*  picture .*", log)[:6]))
    late = re.search(r"picture %d  frame \d+  late: the wait ended ([\d.]+) after its time; ([\d.]+) after the picture before" % (at + 1), log)
    need(late and float(late[1]) > stall - 20 and float(late[2]) >= stall, "picture %d came late, and the log says: %s" % (at + 1, re.findall(r".*  picture .*", log)[:6]))
    sums = [(int(n), float(rate), int(shown), int(lates)) for n, rate, shown, lates in re.findall(r"(\d+) pictures in [\d.]+ s \(([\d.]+) a second\): shown (\d+), left out \d+, late (\d+)", log)]
    need(len(sums) >= 3 and all(n == shown for n, _, shown, _ in sums), "summaries: %s" % sums)
    need(sum(n for n, *_ in sums) > at + 380 and sum(l for *_, l in sums) >= 1, "summaries count %d pictures, %d late" % (sum(n for n, *_ in sums), sum(l for *_, l in sums)))
    need(any(abs(rate - 60.0988) < 0.02 for _, rate, _, _ in sums), "no summary at the console's rate: %s" % sums)
    need("worked out, not seen: a display with 60.00 pictures a second" in log, "the imagined display is missing")
    private = [w for w in (folder, HERE, os.path.expanduser("~"), os.environ.get("USER") or "?", os.environ.get("LOGNAME") or "?", "players", "\\", "/home", "Users") if w in log]
    need(not private and len(log) < 60000, "the log names %s, or is long: %d bytes" % (private, len(log)))
    run(folder, Script(60).do("quit"), real_time=True, env=env)
    need(data(folder + "/dkc2-log-before.txt") == log.encode() and "the log ends" in open(folder + "/dkc2-log.txt").read(), "the log of the start before was not kept")
    menu = fresh("timing_log_menu")
    run(menu, Script(TITLE).key("Escape").key(*["Down"] * 6).key("Return").key(*["Down"] * 5).key("Right").key("Escape", "Escape").at(330).do("quit"), env=env)
    need(setting(menu, "timing_log") == "on" and re.search(r"\d+ pictures in", data(menu + "/dkc2-log.txt").decode()), "switched on in the menu: %s" % os.listdir(menu))
    plays = []
    for word in ("off", "on"):
        f = fresh("timing_log_" + word)
        open(f + "/dkc2.ini", "w").write("timing_log = %s\n" % word)
        text = run(f, Script(1700).do("quit"), env={"DKC2_RANDOM": 4, "DKC2_TRACE": 1, "DKC2_LEVEL": 21}, timeout=150)
        need(os.path.exists(f + "/dkc2-log.txt") == (word == "on"), "the log with the setting %s" % word)
        plays.append((checks(text), pictures(text), sounds(text)))
    need(plays[0] == plays[1] and len(plays[0][0]) > 1200 and len(plays[0][1]) > 1600, "a play with the log differs from one without: %s" % [[len(x) for x in p] for p in plays])
    return "picture %d kept for %s ms and %d late pictures noted; %d summaries; %d frames of logic, %d pictures, %d pieces of sound equal with and without" % (
        at, kept[2], sum(l for *_, l in sums), len(sums), len(plays[0][0]), len(plays[0][1]), len(plays[0][2]))

def frame_pacing():
    """the setting "Frame pacing" (pc/src/sdl_pace.c) with pretended displays (DKC2_DISPLAY_HZ: the program is kept waiting as vsync does): at 59.94, 60, 120 and 240 Hz the display
    sets the pace, at 75, 144 and 165 Hz and with a vsync that does not wait the console's clock does, and the log says which and why; with the setting on "original" always the clock;
    the game is the same game frame by frame; fast forward, freezing, single frames, rewinding and the menu work with it; which mode a display is asked for in fullscreen"""
    def play(name, hz, ini="", ticks=1000, script=None, **env):
        folder = fresh("pacing_" + name)
        open(folder + "/dkc2.ini", "w").write("timing_log = on\n" + ini)
        e = {"DKC2_SOUND_CLOCK": 0, "DKC2_DISPLAY_HZ": hz}
        e.update(env)
        text = run(folder, script or Script(ticks).do("quit"), real_time=True, env=e, timeout=150)
        log = open(folder + "/dkc2-log.txt", encoding="utf-8").read()
        rates = [float(r) for r in re.findall(r"\d+ pictures in [\d.]+ s \(([\d.]+) a second\)", log)[1:]]       # the first 5 seconds: it still measures
        return text, log, rates, re.findall(r"steady pictures \w+\. (.*)", log)[-1]
    def one(case):                                                                    # measures time: on a busy computer up to three tries, as in quiet_moment
        for again in range(3):
            try: return once(case) + (" (try %d)" % (again + 1) if again else "")
            except Failed:
                if again == 2: raise
    def once(case):
        hz, each = case
        text, log, rates, status = play("%s" % hz, hz)
        if each:
            need("The display sets the pace: %.3f pictures a second" % hz in status and "vsync asked of the renderer: yes" in log, "%s Hz: %s" % (hz, status))
            # never faster than the display; slower by up to 0.5 % counts, because on a busy computer a picture now and then misses its turn and waits for the display's next one
            need(any(-0.3 < r - hz / each < 0.03 for r in rates), "%s Hz: the game ran at %s pictures a second" % (hz, rates))
            need("%.2f %% slower" % (100 - hz / each / 60.0988 * 100) in status, "%s Hz: %s" % (hz, status))
        else:
            need("The console's clock sets the pace: the display shows %.2f pictures a second" % hz in status, "%s Hz: %s" % (hz, status))
            need(any(abs(r - 60.0988) < 0.02 for r in rates), "%s Hz: the game ran at %s pictures a second" % (hz, rates))
        return "%s Hz: %s" % (hz, "the display, %d for each frame" % each if each else "the clock")
    with ThreadPoolExecutor(args.jobs) as pool: told = list(pool.map(one, [(59.94, 1), (60, 1), (75, 0), (120, 2), (144, 0), (165, 0), (240, 4)]))
    text, log, rates, status = play("off", 60, "frame_pacing = original\n")
    need(status == "The console's clock sets the pace: 60.0988 pictures a second." and "vsync asked of the renderer: no" in log and any(abs(r - 60.0988) < 0.02 for r in rates), "the setting off: %s, %s" % (status, rates))
    text, log, rates, status = play("loose", 60, DKC2_DISPLAY_LOOSE=1)
    need(("vsync does not wait" in status or "stopped holding the pictures back" in status) and all(abs(r - 60.0988) < 0.05 for r in rates), "a vsync that does not wait: %s, %s" % (status, rates))
    text, log, rates, status = play("parity", 60, "", 1000, None, DKC2_PROFILE="parity")
    need("The console's clock" in status and any(abs(r - 60.0988) < 0.02 for r in rates), "parity: %s, %s" % (status, rates))
    # the same game, frame by frame
    env = {"DKC2_RANDOM": 4, "DKC2_TRACE": 1, "DKC2_LEVEL": 21}
    def trace(ini): return play("same_" + ini.split()[-1], 60, ini, 1750, None, **env)
    with ThreadPoolExecutor(args.jobs) as pool: (a, la, ra, sa), (b, lb, rb, sb) = list(pool.map(trace, ("frame_pacing = display\n", "frame_pacing = original\n")))
    need("The display sets the pace" in sa and "The console's clock" in sb, "the two plays: %s / %s" % (sa, sb))
    same = [(checks(x), pictures(x), sounds(x)) for x in (a, b)]
    m = [min(len(same[0][i]), len(same[1][i])) for i in range(3)]
    need(m[0] > 1200 and m[1] > 1600 and all(same[0][i][:m[i]] == same[1][i][:m[i]] for i in range(3)), "the game with the display's pace is another game: %s" % m)
    # everything a player does with it
    s = Script(1560).do("key+Tab").at(60).do("key-Tab").at(30).do("memory").key("P").at(8).key("N", "N", "N", gap=7).key("P").at(30).do("random=0", "key+R").at(60).do("key-R").at(20).do("focus-").at(70).do("focus+").at(20).key("Escape").at(20).key("Escape").at(330).do("memory", "quit")
    text, log, rates, status = play("used", 60, "", script=s, DKC2_RANDOM=4, DKC2_LEVEL=21)
    frames = [f for _, f in memory(text)]
    need("The display sets the pace" in status and " fast: 4" in text and "wrong 0" in text and len(frames) == 2 and frames[1] > frames[0] + 200 and "menu: closed" in text, "used: %s, frames %s\n%s" % (status, frames, text[-600:]))
    need(abs(rates[-2] - 60) < 0.03, "after all that the game ran at %s" % rates)
    # the mode asked for in fullscreen
    for modes, wanted in (("165 144 120 60", "120"), ("144 60 50", "60"), ("60 120", None), ("165 144 100 75", None), ("240 144 120", None)):
        folder = fresh("pacing_modes")
        open(folder + "/dkc2.ini", "w").write("fullscreen = on\nfullscreen_rate = game\n")
        asked = re.findall(r"fullscreen: the display is asked for (\d+)", run(folder, Script(30).do("quit"), env={"DKC2_DISPLAY_MODES": modes}))
        need(asked == ([wanted] if wanted else []), "a display with %s: asked for %s" % (modes, asked))
    return "; ".join(told) + "; %d frames of logic, %d pictures, %d pieces of sound equal with the display's pace and the console's" % tuple(m)

def background():
    """focus lost: the game stands still and says so; it goes on with the focus, and with the setting off it never stops; minimised"""
    folder, seen = fresh("focus"), []
    for name in ("background", "background_going_on"):
        s = Script(200).do("focus-").at(10).do("memory", "shot=%s/%s.png" % (SHOTS, name)).at(50).do("memory", "focus+").at(50).do("memory", "minimise").at(50).do("memory", "restore").at(5).do("quit")
        frames = [f for _, f in memory(run(folder, s))]
        w, h, rows = png("%s/%s.png" % (SHOTS, name))
        seen.append((frames, sum(any(row[x * 3:x * 3 + 3]) for row in rows[:h // 8] for x in range(w // 2, w))))        # the game's picture is black at the top right here
        open(folder + "/dkc2.ini", "w").write("pause_unfocused = off\n")
    (still, note), (going, none) = seen
    need(still[0] == still[1] and still[2] > still[1] + 30 and still[3] > still[2] + 30, "frames: %s" % still)
    need(going[1] > going[0] + 30, "with the setting off: %s" % going)
    need(note > 1000 and none == 0, "the note: %d and %d pixels" % (note, none))


# ---- the game itself -------------------------------------------------------------------------------------------------

def as_headless():
    """the window program is the same machine as the headless one, which is compared with Mesen2: work memory at three moments; a reset starts the same game again"""
    text = run(fresh("same"), Script(3300).do("reset").at(700).do("quit"), env={"DKC2_TRACE": 1}, timeout=120)
    lines = [(int(a), b) for a, b in re.findall(r"^LOGIC (\d+) (\w+)", text, re.M)]
    mine = dict(lines)
    for n in (300, 1100, 1900):
        out = subprocess.run([HEADLESS, "--parity", ROM], stdout=subprocess.PIPE, env=dict(os.environ, DUMP_AT=str(n), FULL_DUMP="1", FRAMES="3200"), timeout=90).stdout.decode()
        h = "%08X" % zlib.crc32(bytes.fromhex("".join(re.findall(r"^DUMP W \w+ (\w+)", out, re.M))))
        need(mine.get(n) == h, "logic frame %d: %s, headless %s" % (n, mine.get(n), h))
    at = text.index("say: Reset")
    before, after = re.findall(r"^LOGIC \d+ (\w+)", text[:at], re.M), re.findall(r"^LOGIC \d+ (\w+)", text[at:], re.M)
    need(len(after) > 300, "after the reset: %d frames" % len(after))
    return "3 of 3 identical; after the reset %d of %d frames as after switching on" % (sum(a == b for a, b in zip(before, after)), len(after))

def state_complete():
    """no member of the console's memory is missing in the state (savestate.c, state_unlisted)"""
    text = run(fresh("complete"), Script(20).do("quit"))
    need("state: complete" in text, re.findall("state: .*", text)[0])


# ---- where the player's files are: beside the program; those of earlier versions move there ----------------------------------

def tree(folder, but=()):
    """{name in the folder: bytes; a folder's name ends in a slash}"""
    found = {}
    for where, folders, files in os.walk(folder):
        inside = os.path.relpath(where, folder).replace(os.sep, "/")
        inside = "" if inside == "." else inside + "/"
        if inside.split("/")[0] in but: folders[:] = []; continue
        if inside: found[inside] = None
        for f in files:
            if not inside and f in but: continue
            found[inside + f] = data(os.path.join(where, f)) if not os.path.islink(os.path.join(where, f)) else "link"
    return found

def differing(a, b): return sorted(n for n in set(a) | set(b) if a.get(n, 0) != b.get(n, 0))

WINDOWS = PROGRAM.endswith(".exe")
GO_ON = Script(TITLE).key("F7").at(60).do("memory", "quit")      # loads the state that was saved before

def earlier_files():
    """-> a folder with all that an earlier version left in the system's usual place: assets, settings, battery memory, a state, and files of the player's own.
    Made once, by the program itself, and never run in again; what the program changes by going on in a copy of it"""
    made = os.path.join(OUT, "players", "earlier")
    if hasattr(earlier_files, "before"): return made
    if True:                                                     # anew in each run of the tests: the program may be another
        folder = fresh("earlier")
        run(folder, Script(TITLE).do("battery=5").at(60).key("F5").at(30).do("quit"))
        need(data(folder + "/dkc2.srm") and data(folder + "/states/quick.state") and os.path.isdir(folder + "/assets"), "the program did not leave its files: %s" % os.listdir(folder))
        os.makedirs(folder + "/screenshots"); open(folder + "/screenshots/dkc2-0001.png", "wb").write(b"a picture" * 100)
        os.makedirs(folder + "/my own/deeper"); open(folder + "/my own/deeper/Ö 海.txt", "wb").write(b"mine")
        open(folder + "/notes.txt", "wb").write(b"")                 # an empty file moves, too
        os.makedirs(folder + "/empty folder")
        for n in range(2):
            shutil.rmtree(made + "_after%d" % n, ignore_errors=True); shutil.copytree(folder, made + "_after%d" % n)
            earlier_files.memory = memory(run(made + "_after%d" % n, GO_ON))
        need(earlier_files.memory, "going on in the old place: no memory")
        earlier_files.before = tree(made)
        earlier_files.after = tree(made + "_after0")
        earlier_files.own = set(differing(earlier_files.after, tree(made + "_after1"))) | {"dkc2.ini"}       # files with the time in them
    return made

def places(name, earlier=True):
    """-> the program in a folder of its own, the system's usual folder for it (filled as by an earlier version), the environment that makes it that"""
    folder, home = fresh(name + "_program", rom=False), fresh(name + "_home", rom=False)
    program = shutil.copy(PROGRAM, folder)
    if WINDOWS:
        import getpass
        usual = os.path.join(args.wine, "drive_c/users", getpass.getuser(), "AppData/Roaming/dkc2")
        need(not os.path.exists(usual), "there are files in %s: the test does not touch them" % usual)
    else: usual = home + "/data/dkc2"
    if earlier: shutil.copytree(earlier_files(), usual)
    return folder, program, usual, {"HOME": home, "XDG_DATA_HOME": home + "/data"}

def spoiled(now):
    """names of the files from before that the program does not write when it goes on, and that are not as they were"""
    return [n for n, d in earlier_files.before.items() if d == earlier_files.after.get(n, 0) and now.get(n, 0) != d]

def beside(folder): return tree(folder, but=(os.path.basename(PROGRAM), "dkc2-moving"))

def moved_whole(folder, usual, text, what, but=()):
    """all that was in the old place is beside the program, byte for byte but for what the program writes when it goes on; the old place is gone; the game went on"""
    now, wanted = beside(folder), earlier_files.after
    lost = [n for n in differing(now, wanted) if (n not in earlier_files.own or n not in now) and n not in but]
    need(not lost, "%s: beside the program these are missing or different: %s" % (what, lost[:8]))
    need(not os.path.exists(usual), "%s: the old folder is still there with %s" % (what, os.listdir(usual)[:8] if os.path.isdir(usual) else "a file"))
    need(not os.path.exists(folder + "/dkc2-moving"), what + ": dkc2-moving is left")
    need(memory(text) == earlier_files.memory, "%s: the game did not go on from the battery memory and the state: memory %s, in the old place %s" % (what, memory(text), earlier_files.memory))

def files_fresh():
    """a first start with nothing from before: all files beside the program, nothing in the system's usual folder, no word about moving"""
    folder, program, usual, env = places("files_fresh", earlier=False)
    shutil.copy(ROM, folder + "/my game.sfc")
    text = run(folder, Script(TITLE).do("battery=5").at(60).key("F5").at(30).do("memory", "quit"), program=program, forced=False, env=env)
    need(memory(text) and "earlier versions" not in text, "no game, or a word about files from before:\n" + text[-600:])
    now = beside(folder)
    need({"assets/", "assets/contents.txt", "dkc2.ini", "dkc2.srm", "states/quick.state", "my game.sfc"} <= set(now), "beside the program: %s" % sorted(n for n in now if not n.startswith("assets/")))
    need(not os.path.exists(usual), "something is in the usual folder: %s" % usual)
    return "%d files beside the program" % sum(1 for n in now if not n.endswith("/"))

def files_moved():
    """files of an earlier version in the system's usual folder: they move to the program, whole, and the game goes on from them without the ROM"""
    folder, program, usual, env = places("files_moved")
    text = run(folder, GO_ON, program=program, forced=False, env=env)
    need("are beside the program now" in text and "start screen" not in text, "nothing about the move, or the ROM is asked for:\n" + text[-600:])
    moved_whole(folder, usual, text, "moved")
    before = beside(folder)
    text = run(folder, GO_ON, program=program, forced=False, env=env)             # the next start: nothing more to move, nothing new in the usual place
    need("earlier versions" not in text and memory(text) == earlier_files.memory and not os.path.exists(usual), "the start after the move:\n" + text[-600:])
    need(not spoiled(beside(folder)), "the start after the move spoiled %s" % spoiled(beside(folder))[:8])
    return "%d files and %d folders moved, memory %s as in the old place" % (sum(1 for n, d in earlier_files.before.items() if d is not None), sum(1 for d in earlier_files.before.values() if d is None), memory(text)[0][0])

def files_both():
    """files in both places: those beside the program count, the others are left alone. A single name that is taken beside the program stays behind"""
    folder, program, usual, env = places("files_both")
    os.remove(usual + "/dkc2.sfc")                    # the copy of the ROM that versions before the asset files kept there is removed by a rule of its own (first_start)
    for n in ("assets", "states"): shutil.copytree(usual + "/" + n, folder + "/" + n)
    for n in ("dkc2.ini", "dkc2.srm"): shutil.copy(usual + "/" + n, folder)
    open(usual + "/dkc2.srm", "wb").write(bytes(2048)); open(usual + "/only here.txt", "w").write("x")
    old = tree(usual)
    text = run(folder, GO_ON, program=program, forced=False, env=env)
    need("earlier versions" not in text and memory(text) == earlier_files.memory, "both places: the files beside the program were not used:\n" + text[-600:])
    need(tree(usual) == old, "both places: the old folder was changed: %s" % differing(tree(usual), old)[:8])
    need(not os.path.exists(folder + "/only here.txt") and not os.path.exists(folder + "/dkc2-moving"), "both places: something was moved")
    if WINDOWS: shutil.rmtree(usual)                  # under Wine there is one usual folder for all tests: what this test put there goes
    folder, program, usual, env = places("files_name_taken")
    open(folder + "/dkc2.srm", "wb").write(data(usual + "/dkc2.srm")); open(folder + "/notes.txt", "w").write("the program folder's own")
    text = run(folder, GO_ON, program=program, forced=False, env=env)
    need("are beside the program now, but not dkc2.srm, the game's own saves" in text and memory(text) == earlier_files.memory, "a name taken: no move, or no word about the save left behind:\n" + text[-600:])
    need(tree(usual) == {"notes.txt": b"", "dkc2.srm": earlier_files.before["dkc2.srm"]}, "a name taken: what stayed behind: %s" % sorted(tree(usual)))
    need(data(folder + "/notes.txt") == b"the program folder's own", "a name taken: the file beside the program was replaced")
    lost = [n for n in differing(beside(folder), earlier_files.after) if n not in earlier_files.own and n not in ("notes.txt", "dkc2.srm")]
    need(not lost, "a name taken: missing or different beside the program: %s" % lost[:8])
    if WINDOWS: shutil.rmtree(usual)
    return "the old folder untouched; with two names taken those two stay behind"

def files_closed():
    """the program's folder cannot be written: the system's usual folder as before, nothing moves. And a link in the old folder: nothing moves, said so"""
    if WINDOWS: return "not under Wine"
    folder, program, usual, env = places("files_closed")
    os.remove(usual + "/dkc2.sfc")                    # as in files_both
    os.chmod(folder, 0o555)
    try: text = run(folder, GO_ON, program=program, forced=False, env=env)
    finally: os.chmod(folder, 0o755)
    need("earlier versions" not in text and memory(text) == earlier_files.memory, "a closed folder:\n" + text[-600:])
    need(os.listdir(folder) == [os.path.basename(PROGRAM)], "a closed folder: %s" % os.listdir(folder))
    odd = [n for n in differing(tree(usual), earlier_files.after) if n not in earlier_files.own and n != "dkc2.sfc"]
    need(not odd, "a closed folder: the files in the usual place are not as after a start there: %s" % odd[:8])
    folder, program, usual, env = places("files_link")
    open(os.path.dirname(usual) + "/elsewhere.txt", "w").write("not the program's")
    os.symlink(os.path.dirname(usual) + "/elsewhere.txt", usual + "/a link")
    text = run(folder, GO_ON, program=program, forced=False, env=env)
    need("could not be moved" in text and memory(text) == earlier_files.memory, "a link: not said, or the game does not go on in the old place:\n" + text[-600:])
    need(os.listdir(folder) == [os.path.basename(PROGRAM)], "a link: beside the program: %s" % os.listdir(folder))
    need(os.path.islink(usual + "/a link") and data(os.path.dirname(usual) + "/elsewhere.txt") == b"not the program's", "a link: it or what it points to was touched")
    return "the usual folder is used; with a link in it nothing moves"

def files_move_killed():
    """the program killed at steps of the move, and no room at steps of it: afterwards the old set is whole or the new one is, and the next start ends with all beside the program"""
    if WINDOWS: return "not under Wine"
    folder, program, usual, env = places("files_steps")
    steps = re.search(r"folder: moved in (\d+) steps", run(folder, GO_ON, program=program, forced=False, env=env))
    need(steps, "the program does not say how many steps the move had")
    steps, old, new = int(steps[1]), 0, 0
    r = random.Random(5)
    for n in sorted({1, 2, 3, steps - 60, steps - 31, steps - 30, steps - 29, steps - 16, steps - 15, steps - 14, steps - 2, steps - 1, steps} | set(r.sample(range(4, steps), 12))):
        folder, program, usual, env = places("files_killed")
        run(folder, GO_ON, program=program, forced=False, env=dict(env, DKC2_MOVE_STOP=n), code=9)
        old_whole = os.path.isdir(usual) and tree(usual) == earlier_files.before
        new_whole = beside(folder) == earlier_files.before
        need(old_whole or new_whole, "killed at step %d of %d: neither set is whole. Old: %s; new: %s" % (n, steps, differing(tree(usual) if os.path.isdir(usual) else {}, earlier_files.before)[:5], differing(beside(folder), earlier_files.before)[:5]))
        old += old_whole; new += not old_whole
        moved_whole(folder, usual, run(folder, GO_ON, program=program, forced=False, env=env), "the start after a kill at step %d of %d" % (n, steps))
    full = sorted({1, 2, steps // 3} | set(r.sample(range(3, steps // 3), 3)))
    for n in full:
        folder, program, usual, env = places("files_full")
        text = run(folder, GO_ON, program=program, forced=False, env=dict(env, DKC2_MOVE_FULL=n))
        need("could not be moved" in text and memory(text) == earlier_files.memory, "no room at step %d: not said, or the game does not go on in the old place:\n%s" % (n, text[-600:]))
        need(os.listdir(folder) == [os.path.basename(PROGRAM)], "no room at step %d: left beside the program: %s" % (n, os.listdir(folder)))
        # dkc2.sfc: a start in the usual folder removes the copy of the ROM that versions before the asset files kept there (remove_old_copy in sdl_main.c; first_start)
        odd = [x for x in differing(tree(usual), earlier_files.after) if x not in earlier_files.own and x != "dkc2.sfc"]
        need(not odd, "no room at step %d: the old files are not whole: %s" % (n, odd[:8]))
        moved_whole(folder, usual, run(folder, GO_ON, program=program, forced=False, env=env), "the start after no room at step %d" % n, but=("dkc2.sfc", "dkc2.srm.bak"))     # the start in the old place made a copy of the battery memory
    return "%d steps; killed at %d of them: %d times the old set was whole, %d times the new one; no room at %d steps: all stays in the old place" % (steps, old + new, old, new, len(full))


TESTS = [first_start, first_start_quit, rom_beside_program, files_fresh, files_moved, files_both, files_closed, files_move_killed, not_writable, ini_by_hand, settings_restart, pages_small, pages_normal, pages_large, pages_fullscreen, menu_mouse,
         menu_pad, bindings, two_players, pad_2_plugging, presses, killed, disk_full, battery, older_state, state_complete, states_title, states_play, states_other_timing, widths, wide_view, zoom_view, tall_window,
         damaged_states, rewind_same, less_delay, rewind_size, pace, sound, timing_log, frame_pacing, background, as_headless,
         screenshot, tv_look, autosave, autosave_killed, go_on, freeze, controllers, screen_saver, window_place, new_keys, all_together, older_program,
         fast_forward, retry, rumble, volumes, all_sprites, play_together]

def main():
    if args.list: print("\n".join(t.__name__ for t in TESTS)); return 0
    unknown = set(args.names) - {t.__name__ for t in TESTS}
    if unknown: sys.exit("no such test: " + " ".join(sorted(unknown)))
    for d in (OUT, SHOTS, OUT + "/logs", OUT + "/players"): os.makedirs(d, exist_ok=True)
    failed = 0
    for t in TESTS:
        if args.names and t.__name__ not in args.names: continue
        log, start = None, time.time()
        try: said, word = t(), "ok"
        except Failed as e: said, word = str(e), "FAILED"; failed += 1
        except Exception as e: said, word = "the test itself: %s: %s" % (type(e).__name__, e), "FAILED"; failed += 1
        print("%-6s %-20s %5.1f s  %s" % (word, t.__name__, time.time() - start, said or ""), flush=True)
    print("check_window: %s" % ("%d FAILED" % failed if failed else "all passed"))
    return failed > 0

if __name__ == "__main__": sys.exit(main())
