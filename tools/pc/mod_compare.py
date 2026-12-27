#!/usr/bin/env python3
"""Plays the game with a C mod and with the script that mod_to_lua.py made of it, side by side with the same buttons, and names the first
frame that differs.

  mod_compare.py C_MOD SCRIPT_MOD [--replay FILE.yfmreplay] [--game PROGRAM] [--disc FILE.bin]

C_MOD is the mod's folder with its built library (build_mod.py), SCRIPT_MOD the folder that mod_to_lua.py wrote. The buttons are those of a
replay that you recorded with Game > Record replay from boot..., in the places where the mod does something: that is the comparison that says
most. Without one the game goes to some of its screens and presses buttons at random.

Every frame's picture as the game draws it has to be the same in both, every line that the mod logs, all of the game's memory now and then,
the files that the mod keeps (mod-data) and, with windows (which is without --headless), what the mods draw over the picture. A state is saved
and loaded again every few seconds in both, and when a replay is over the two go back to states of earlier in it and on from there. A third game without the mod says whether the mod did anything at all in what was played: what it never did was not compared.

The game runs with settings, saves and mods of its own in a folder that --out names (a temporary one without it); yours are not touched."""
from __future__ import annotations

import argparse
import glob
import json
import os
import random
import re
import shutil
import socket
import subprocess
import sys
import tempfile
import time
import zipfile

SCREENS = ["debug", "animated battle", "campaign", "duel", "library", "map", "free duel", "build deck", "menu", "name entry", "password", "options", "game over",
           "", "trade", "credits", "two players"]  # the low five bits of the mode
BUTTONS = [0x4000] * 6 + [0x10, 0x20, 0x40, 0x80] * 3 + [0x8000, 0x8000, 0x2000, 0x2000, 0x1000, 0x1000, 0x400, 0x800, 0x100, 0x200, 0x1, 0x2, 0x4, 0x8, 0x4400, 0x820]
TOUR = [("duel 1 1-40", 1800), ("library", 300), ("build_deck", 300), ("map", 300), ("free_duel", 300), ("password", 200), ("duel 4 1-40", 900)]
SAVE_EVERY, BACK_EVERY, PICTURE_EVERY = 240, 900, 60  # in frames
KEPT, GO_ON = range(2, 8), 180  # the places of the states that a replay goes back to when it is over, and for how many frames from each
SIDES = {"c": "the C mod", "lua": "the script", "none": "no mod"}


# Where the game puts together what it draws (gGraphics_abPacketBuffers): a script's own drawing is copied there, a C mod's may stay in its library.
PACKETS = range(0xA5768, 0xA5768 + 2 * 140000)
OF_THE_HOST = {0xFE278}  # USTACK: libgs keeps the address of a local variable there, which goes by how deep the call was


class Ended(Exception):
    """One of the games does not answer any more."""


class Game:
    """A game that this program drives by its control channel (notes/agent-control.md)."""

    def __init__(self, options, side, mod, mod_id, settings, progress):
        self.side, self.id, self.out = side, mod_id, os.path.join(options.out, side)
        self.buffer, self.frame, self.vblank = b"", 0, 0
        user = os.path.join(self.out, "user")
        self.data = os.path.join(user, "mod-data", mod_id)
        mods = os.path.join(user, "mods")
        os.makedirs(mods)
        for place, data in progress.items():
            os.makedirs(os.path.dirname(os.path.join(user, place)), exist_ok=True)
            with open(os.path.join(user, place), "wb") as handle:
                handle.write(data)
        settings = dict(settings)
        for path in glob.glob(os.path.join(os.path.dirname(options.game), "mods", "*", "mod.json")):
            settings[f"mod.{os.path.basename(os.path.dirname(path))}"] = 0  # the ones that come with the game
        if mod:
            shutil.copytree(mod, os.path.join(mods, mod_id), dirs_exist_ok=True)
            settings[f"mod.{mod_id}"] = 1
        with open(os.path.join(self.out, "settings.txt"), "w", encoding="utf-8") as handle:
            handle.write("".join(f"{key}={value}\n" for key, value in settings.items()))
        environment = {key: value for key, value in os.environ.items() if not key.startswith("MEMORIES_")}
        with socket.socket() as probe:
            probe.bind(("127.0.0.1", 0))
            port = probe.getsockname()[1]
        environment.update(
            MEMORIES_CONTROL=str(port), MEMORIES_CONTROL_WAIT="-1", MEMORIES_DETERMINISTIC="1", MEMORIES_NO_AUDIO="1", MEMORIES_NO_GAMEPAD="1",
            MEMORIES_NO_UPDATE_CHECK="1", MEMORIES_NO_MONITOR="1", MEMORIES_WATCHDOG="0", MEMORIES_SHOW_HUD="0", MEMORIES_TRACE="mods",
            MEMORIES_SETTINGS=os.path.join(self.out, "settings.txt"), MEMORIES_USER_DIR=user)
        if options.disc:
            environment["MEMORIES_DISC"] = options.disc
        if options.headless:
            environment["MEMORIES_HEADLESS"] = "1"
        else:
            environment["MEMORIES_SDL_SCRIPT"] = ",".join(f"{frame}:shot" for frame in range(PICTURE_EVERY, 60000, PICTURE_EVERY))
        self.output = open(os.path.join(self.out, "game.log"), "wb")
        self.process = subprocess.Popen([options.game], cwd=os.path.dirname(options.game), env=environment, stdout=self.output, stderr=subprocess.STDOUT,
                                        stdin=subprocess.DEVNULL)
        end = time.monotonic() + 90
        while True:
            try:
                self.connection = socket.create_connection(("127.0.0.1", port), timeout=5)
                break
            except OSError:
                if self.process.poll() is not None or time.monotonic() > end:
                    self.close()
                    raise Ended(f"the game with {SIDES[side]} did not start: {self.last_words()}") from None
                time.sleep(0.1)
        self.connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self.connection.settimeout(300)

    def send(self, *lines):
        self.waiting = len(lines)
        try:
            self.connection.sendall("".join(line + "\n" for line in lines).encode("utf-8"))
        except OSError:
            pass  # its answers do not come, and say so

    def answers(self):
        """What the game says to each line that was sent."""
        while self.buffer.count(b"\n") < self.waiting:
            try:
                part = self.connection.recv(1 << 20)
            except OSError:
                part = b""
            if not part:
                raise Ended(f"the game with {SIDES[self.side]} ended at frame {self.frame}: {self.last_words()}")
            self.buffer += part
        *lines, self.buffer = self.buffer.split(b"\n", self.waiting)
        said = [line.decode("utf-8", "replace") for line in lines]
        for line in said:
            found = re.match(r"ok frame (\d+) vblank (\d+)", line)
            if found:
                self.frame, self.vblank = int(found[1]), int(found[2])
        return said

    def log(self):
        with open(os.path.join(self.out, "game.log"), encoding="utf-8", errors="replace") as handle:
            return handle.read().splitlines()

    def last_words(self):
        said = [line for line in self.log() if line.strip()]
        return " / ".join(said[-3:]) or "it said nothing"

    def trouble(self):
        """What the game says of a mod that does not run."""
        return next((line.split(f"mod {self.id}: ", 1)[1] for line in self.log() if re.search(rf"mod {re.escape(self.id)}: .*(error|cannot|failed|could not|refused)", line)), "")

    def runs(self):
        """Whether the mod's code is there and running."""
        said = f"mods: {self.id} loaded its code" if self.side == "c" else f"] {self.id} runs "
        return any(said in line for line in self.log())

    def told(self):
        """The lines that the mod logged."""
        found = (re.match(rf"\[[^\]]* mods\] {re.escape(self.id)}: (.*)", line) for line in self.log())
        return [one[1] for one in found if one and not re.fullmatch(r"loaded \S+\.\w+", one[1])]

    def files(self):
        """{name: bytes} of what the mod has in its own folder of files."""
        found = {}
        for folder, _, names in os.walk(self.data):
            for name in names:
                path = os.path.join(folder, name)
                with open(path, "rb") as handle:
                    found[os.path.relpath(path, self.data).replace(os.sep, "/")] = handle.read()
        return found

    def quit(self):
        """The game ends by itself, so that the mod's end is done and its files are closed."""
        try:
            self.send("quit")
            self.answers()
        except Ended:
            pass
        try:
            self.process.wait(30)
        except subprocess.TimeoutExpired:
            pass

    def pictures(self):
        """{frame: file} of the window's pictures."""
        found = {}
        for path in glob.glob(os.path.join(self.out, "user", "screenshots", "*")):
            number = re.search(r"-(\d+)\.\w+$", path)
            if number:
                found[int(number[1])] = path
        return found

    def close(self):
        if self.process.poll() is None:
            self.process.kill()
        self.process.wait()
        self.output.close()


def everybody(games, *lines):
    for game in games:
        game.send(*lines)
    return [game.answers() for game in games]


def read(path):
    with open(path, "rb") as handle:
        return handle.read()


def memory_of(path):
    """The game's memory in a save state."""
    with open(path, "rb") as handle:
        data = handle.read()
    at = 16
    while at + 20 <= len(data):
        tag, size = data[at:at + 16].split(b"\0")[0], int.from_bytes(data[at + 16:at + 20], "little")
        if tag == b"memory":
            return data[at + 20:at + 20 + size]
        at += 20 + size
    return b""


def other_places(a, b):
    """The places of the game's memory that are another, but for the drawing's packets and what points at them."""
    found = []
    for block in range(0, min(len(a), len(b)), 4096):
        if a[block:block + 4096] == b[block:block + 4096]:
            continue
        for at in range(block, block + 4096, 4):
            x, y = int.from_bytes(a[at:at + 4], "little"), int.from_bytes(b[at:at + 4], "little")
            if x != y and at not in PACKETS and at not in OF_THE_HOST and x & 0xFFFFFF not in PACKETS and y & 0xFFFFFF not in PACKETS:
                found.append(at)
    return found


def user_folder():
    home = os.path.expanduser("~")
    roots = {"win32": [os.path.join(os.environ.get("OneDrive", home), "Documents", "My Games"), os.path.join(home, "Documents", "My Games")],
             "darwin": [os.path.join(home, "Library", "Application Support")]}
    return [os.path.join(root, "YFM Re-Decomp") for root in roots.get(sys.platform, [os.environ.get("XDG_DATA_HOME") or os.path.join(home, ".local", "share")])]


def find_game():
    """The program that this folder of tools came with."""
    folder = os.path.dirname(os.path.abspath(__file__))
    for _ in range(4):
        for name in ("memories-pc.exe", "memories-pc", "YFM Re-Decomp.app/Contents/MacOS/memories-pc"):
            if os.path.isfile(os.path.join(folder, name)):
                return os.path.join(folder, name)
        folder = os.path.dirname(folder)
    return None


def find_disc(game):
    if os.environ.get("MEMORIES_DISC"):
        return os.environ["MEMORIES_DISC"]
    for folder in (os.path.join(os.path.dirname(game), "user"), *user_folder()):
        try:
            with open(os.path.join(folder, "disc-path.txt"), encoding="utf-8") as handle:
                path = handle.read()
            if os.path.isfile(path):
                return path
        except (OSError, ValueError):
            pass
    beside = [os.path.dirname(game), os.path.join(os.path.dirname(game), "game"), *(os.path.join(folder, "game") for folder in user_folder())]
    found = [path for folder in beside for path in sorted(glob.glob(os.path.join(glob.escape(folder), "*.[bB][iI][nN]")))]
    if not found:
        sys.exit("mod_compare: where is the disc? --disc names its .bin")
    return found[0]


def read_replay(path):
    """(its settings, {file of the user's folder: bytes}, {VBlank: (pad 1, pad 2)}, [(VBlank, a command)], {VBlank: the picture then}, how long it is)."""
    names = {}
    if os.path.isdir(path):
        for folder, _, files in os.walk(path):
            for name in files:
                with open(os.path.join(folder, name), "rb") as handle:
                    names[os.path.relpath(os.path.join(folder, name), path).replace(os.sep, "/")] = handle.read()
    else:
        with zipfile.ZipFile(path) as archive:
            for one in archive.infolist():
                if not one.is_dir() and not re.search(r"(^|/)\.\.(/|$)|^/|\\|:", one.filename):
                    names[one.filename] = archive.read(one)
    said = json.loads(names["replay.json"])
    if said["start"]["kind"] != "boot":
        sys.exit(f"mod_compare: {path} begins at a save state, which holds what the mod it was recorded with kept: record one with Game > Record replay from boot...")
    lines = names[said.get("recording", "recording.txt")].decode("utf-8", "replace").splitlines()
    pads, commands, shown, end, left = {}, [], {}, 0, set()
    for line in lines:
        kind, _, rest = line.partition(" ")
        if kind == "I":
            index, one, _, two, *_ = rest.split()
            pads[int(index)] = (one, two)
        elif kind in ("H", "E"):
            end = max(end, int(rest.split()[0]))
            if kind == "H":
                shown[int(rest.split()[0])] = rest.split()[2]
        elif kind == "C":  # a session of a program's, not a player's
            index, _, command = rest.split(" ", 2)
            commands.append((int(index), command))
        elif kind in ("A", "P"):
            left.add({"A": "the deck slots were used", "P": "a setting was changed"}[kind])
    for one in sorted(left):
        print(f"while it was recorded {one}: that is left out here, so the game may go another way than it went then (the same one for the mod and the script)")
    header, progress = said.get("header", {}), {}
    for name, data in names.items():
        if said.get("progress") and name.startswith(said["progress"] + "/"):
            progress[name[len(said["progress"]) + 1:]] = data
        elif name.startswith("mod-data/"):
            progress[name] = data
    return {**header.get("settings", {}), **header.get("mod_settings", {})}, progress, pads, commands, shown, end


class Differs(Exception):
    pass


class Comparison:
    def __init__(self, games, out):
        self.games, self.out = games, out
        self.c, self.lua = games[:2]
        self.marks = ["", ""]
        self.frames = self.loads = self.with_effect = self.next_save = self.next_back = 0
        self.where, self.saved_back, self.seen = "the start", False, {}
        self.pictures = self.pictures_with_effect = 0
        self.picture, self.parted = "", None  # the C mod's last one; where it left the recording
        self.steady = 0
        self.clock = 0  # the VBlank as a replay counts: a load moves the game's own count on by more than went by
        self.jumping = None
        self.states, self.keep_every, self.keep_next = [], 1, 0  # (its place, the replay's clock), the oldest first; one of so many checks
        self.where_at, self.loaded_at = {}, []  # the screen of each picture of the windows; the frames at which states were loaded
        self.unlike, self.line_ends = {}, set()  # files that may only be open yet: the frame when they were first seen so; those with other ends of lines

    def after_load(self, frame):
        """What to say beside a difference: a load before it is often what it comes from."""
        last = max((one for one in self.loaded_at if one <= frame), default=None)
        return "" if last is None else f"\n  the last state was loaded at frame {last}"

    def differ(self, what):
        frame, where = self.c.frame, self.where
        try:
            what += self.show()
        except Ended:
            pass
        raise Differs(f"at frame {frame}, in {where}: {what}{self.after_load(frame)}")

    def show(self):
        """The two pictures into files. What a game has just drawn is on its screen a frame or two later: on until they can be told apart."""
        paths = [os.path.join(self.out, f"{game.side}.png") for game in (self.c, self.lua)]
        for later in range(4):
            for game, path in zip((self.c, self.lua), paths):
                game.send(*["step 1"] * (later > 0), f"shot {path}")
                game.answers()
            if not all(os.path.exists(path) for path in paths):
                return ""
            if read(paths[0]) != read(paths[1]):
                when = ["then", "a frame later", "2 frames later", "3 frames later"][later]
                return f"\n  what the two showed {when}: {paths[0]}\n  {paths[1]}"
        return f"\n  what the two show is the same, 3 frames later too: {paths[0]}"

    def look(self):
        """After every step."""
        replies = everybody(self.games, "hash", "info")
        hashes = [one[0] for one in replies]
        self.picture = hashes[0].split()[-1]
        mode = re.search(r" mode (\d+)", replies[0][1])
        self.where = "the " + (SCREENS[int(mode[1]) & 31] if mode and int(mode[1]) & 31 < len(SCREENS) else "") if mode and self.frames > 600 else "the start"
        self.seen[self.where] = self.seen.get(self.where, 0) + 1
        self.where_at[self.c.frame // PICTURE_EVERY] = self.where
        self.frames += 1
        if len(hashes) > 2 and hashes[2] != hashes[0]:
            self.with_effect += 1
        if hashes[0] != hashes[1]:
            self.differ("the picture is another")
        if self.c.vblank != self.lua.vblank:
            self.differ(f"the C mod's game is at VBlank {self.c.vblank} and the script's at {self.lua.vblank}")

    def check(self, load=True):
        """Now and then: the log, the script, the game's memory; and a state saved and loaded."""
        trouble = self.lua.trouble()
        if trouble:
            self.differ(f"the script does not run any more: {trouble}")
        trouble = self.c.trouble()
        if trouble:
            sys.exit(f"mod_compare: the C mod does not run: {trouble}")
        if not self.c.runs():
            sys.exit("mod_compare: the C mod's code is not in the game. Is it built for this one? build_mod.py makes a library for each system and width. The game's log: "
                     + os.path.join(self.c.out, "game.log"))
        if not self.lua.runs():
            self.differ("the script was never started")
        self.compare_logs()
        self.compare_windows()
        self.compare_files()
        paths = [os.path.join(self.out, f"{game.side}.state") for game in self.games]
        for game, path in zip(self.games, paths):
            game.send(f"save {path}")
        if all(game.answers()[0].startswith("ok") for game in self.games):
            places = other_places(memory_of(paths[0]), memory_of(paths[1]))
            if places:
                self.differ(f"the game's memory is another, first at 0x{0x80000000 + places[0]:08X} ({len(places)} places); the picture is still the same")
            if load:
                self.load_again(paths)
        for path in paths:
            if os.path.exists(path):
                os.remove(path)

    def load_again(self, paths):
        before = self.c.frame
        for game, path in zip(self.games, paths):
            game.send(f"load {path}")
        said = [game.answers()[0] for game in self.games]
        self.clock += self.c.frame - before
        if not all(line.startswith("ok") for line in said):
            self.differ(f"the state is not loaded: {said}")
        self.loaded()
        self.look()

    def loaded(self):
        self.loads += 1
        self.loaded_at.append(self.c.frame)

    def compare_files(self, over=False):
        """What the two keep in their files. A C mod's file may be open and half written, and a script writes at the close: a file that only goes on further
        in one of them is a difference when the games are over."""
        a, b = self.c.files(), self.lua.files()
        for name in sorted({*a, *b}):
            x, y = a.get(name), b.get(name)
            if x == y:
                self.unlike.pop(name, None)
                continue
            if x is not None and y is not None and x.replace(b"\r\n", b"\n") == y.replace(b"\r\n", b"\n"):
                self.line_ends.add(name)
                continue
            first = self.unlike.setdefault(name, self.c.frame)
            shorter = min(len(x or b""), len(y or b""))
            at = next((i for i in range(shorter) if x[i] != y[i]), shorter)
            if at == shorter and not over:
                continue
            if x is None or y is None:
                what = f"only {SIDES['lua' if x is None else 'c']} wrote the file {name}"
            else:
                what = f"the mod's file {name} is another, first at byte {at}: " + " and ".join(
                    f"{SIDES[side]} has {f'0x{one[at]:02X}' if at < len(one) else 'no more'}" for side, one in (("c", x), ("lua", y)))
            self.differ(what + (f" (first seen at frame {first})" if first != self.c.frame else ""))

    def finish(self):
        """The games end, and what the mods do then is compared as well."""
        self.check(load=False)
        for game in self.games:
            game.quit()
        trouble = self.lua.trouble()
        if trouble:
            self.differ(f"the script fails as the game ends: {trouble}")
        self.compare_logs()
        self.compare_files(over=True)

    def compare_logs(self):
        a, b = self.c.told(), self.lua.told()
        for number, (x, y) in enumerate(zip(a, b)):
            if x != y:
                self.differ(f"line {number + 1} of the mod's log is another\n  C      {x}\n  script {y}")
        if abs(len(a) - len(b)) > 0:
            more, rest = (self.c, a[len(b):]) if len(a) > len(b) else (self.lua, b[len(a):])
            self.differ(f"{SIDES[more.side]} logged {len(rest)} lines more, the first: {rest[0]}")

    def compare_windows(self):
        """The windows' pictures so far, with the mods' own drawing in them. Only those that differ are kept."""
        some = [game.pictures() for game in self.games]
        for frame in sorted(set(some[0]).intersection(*some[1:])):
            files = [one[frame] for one in some]
            if frame > self.c.frame - 4:
                continue  # it may be half written
            said = []
            for path in files:
                with open(path, "rb") as handle:
                    said.append(handle.read())
            if said[0] != said[1]:
                raise Differs(f"at frame {frame}, in {self.where_at.get(frame // PICTURE_EVERY, self.where)}: what is drawn over the picture is another\n"
                              f"  {files[0]}\n  {files[1]}{self.after_load(frame)}")
            self.pictures += 1
            self.pictures_with_effect += said[0] != said[-1]
            for path in files:
                os.remove(path)

    def step(self, one="0000", two="0000", check=True):
        lines = [f"pad 1 {one}"] + ([f"pad 2 {two}"] if two != "0000" or self.marks[1] not in ("", "0000") else [])
        self.marks, before = [one, two], self.c.vblank
        everybody(self.games, *lines, "step 1")
        self.clock += self.c.vblank - before
        self.steady = self.steady + 1 if self.c.vblank - before == 1 else 0  # a movie's frames take more, and a load would lose count of them
        self.look()
        if check and self.steady > 4 and self.frames >= self.next_save:
            self.next_save = self.frames + SAVE_EVERY
            self.check()
            return True
        return False

    def keep(self):
        """A state to go back to when the replay is over. With all places taken every other one goes, and from then on they are twice as far apart."""
        self.keep_next -= 1
        if self.keep_next > 0:
            return
        if len(self.states) == len(KEPT):
            self.states = self.states[::2]
            self.keep_every *= 2
        self.keep_next = self.keep_every
        place = next(one for one in KEPT if one not in [taken for taken, _ in self.states])
        if all(said[0].startswith("ok") for said in everybody(self.games, f"savemem {place}")):
            self.states.append((place, self.clock))

    def go_back(self, pads, commands):
        """From each state kept, the latest first, on for some seconds with the buttons of then. A load at the moment of its save, as check() makes them, brings
        what is there already; here a script's old tables have other numbers in them than the new ones."""
        for place, clock in reversed(self.states):
            before = self.c.frame
            said = [one[0] for one in everybody(self.games, f"loadmem {place}")]
            if not all(line.startswith("ok") for line in said):
                self.differ(f"a state from earlier in the replay is not loaded: {said}")
            self.loaded()
            self.clock = clock + self.c.frame - before
            self.look()
            end = min([clock + GO_ON, *(one - 1 for one, _ in commands if one > clock)])
            while self.clock < end:
                held = [one for one in pads if one <= self.clock + 1]
                self.step(*(pads[max(held)] if held else ("0000", "0000")), check=False)
            self.next_save = self.frames + SAVE_EVERY
            self.check(load=False)

    def replay(self, pads, commands, shown, end):
        every, commands = list(commands), list(commands)
        now, times = ("0000", "0000"), sorted(pads)
        while self.clock < end:
            while times and times[0] <= self.clock + 1:
                now = pads[times.pop(0)]
            while commands and commands[0][0] <= self.clock:
                command = commands.pop(0)[1]
                self.jumping = self.jumps() if command.startswith("jump") else self.jumping
                everybody(self.games, command)
            if self.jumping and self.jumps() != self.jumping:
                self.jumping = None
            if self.step(*now, check=not self.jumping):  # a load would end a jump that is under way
                self.keep()
            if self.parted is None and self.picture != shown.get(self.clock, self.picture):
                self.parted = self.frames
        self.go_back(pads, every)

    def jumps(self):
        """How often each game went to another screen because it was told to."""
        return [re.search(r"jumps (\d+)", said[0])[1] for said in everybody(self.games, "info")]

    def leave_deck_screen(self):
        """The screen before a duel, where buttons at random would only take the deck apart: circle begins the duel."""
        there, place = False, "@gMain_bModeRunnerStep"
        pinned = re.search(r"at retail address ([0-9a-fA-F]{8})", everybody(self.games[:1], f"peek {place} 1")[0][0])
        place = pinned[1] if pinned else place
        for frame in range(1200):
            self.step("2000" if there and frame % 60 < 6 else "0000")
            now = everybody(self.games[:1], f"peek {place} 1")[0][0].split()[-1] == "80"
            if there and not now:
                break
            there = there or now
        for _ in range(400):  # the cards are dealt
            self.step()

    def tour(self, seed, turns):
        """Screens, and buttons at random. Now and then back to a state of some seconds ago."""
        chance, pad = random.Random(seed), 0
        for _ in range(300):
            self.step(check=False)
        for _ in range(turns):
            for target, frames in TOUR:
                jumps = self.jumps()
                if not all(said[0].startswith("ok") for said in everybody(self.games, f"jump {target}")):
                    continue
                for _ in range(3000):
                    self.step(check=False)
                    if self.jumps() != jumps:
                        break
                if target.startswith("duel"):
                    self.leave_deck_screen()
                self.saved_back = False
                self.next_back = self.frames + BACK_EVERY // 2
                for frame in range(frames):
                    if frame % 8 == 0:
                        pad = chance.choice(BUTTONS) if chance.random() < .6 else 0
                    self.step(f"{pad if frame % 8 < 6 else 0:04X}")
                    if self.frames >= self.next_back:
                        self.next_back = self.frames + BACK_EVERY // 2
                        said = everybody(self.games, "loadmem 1" if self.saved_back else "savemem 1")
                        if self.saved_back and said[0][0].startswith("ok"):
                            self.loaded()
                        self.saved_back = not self.saved_back


def mod_id_of(folder):
    try:
        with open(os.path.join(folder, "mod.json"), encoding="utf-8-sig") as handle:
            return json.load(handle)
    except (OSError, ValueError) as error:
        sys.exit(f"mod_compare: {folder}: no mod.json that can be read ({error})")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("c_mod", help="the C mod's folder, with its built library")
    parser.add_argument("script_mod", help="the script mod's folder")
    parser.add_argument("--replay", help="a replay recorded from boot, for its buttons")
    parser.add_argument("--game", help="the game's program (the one these tools came with)")
    parser.add_argument("--disc", help="the disc's .bin (the one the game knows)")
    parser.add_argument("--setting", action="append", default=[], metavar="KEY=VALUE", help="a setting of the mod's, for both")
    parser.add_argument("--headless", action="store_true", help="no windows: what mods draw over the picture is not made, and not compared")
    parser.add_argument("--seed", type=int, default=1, help="which buttons at random")
    parser.add_argument("--turns", type=int, default=1, help="how often through the screens")
    parser.add_argument("--out", help="a new folder for the runs, kept")
    options = parser.parse_args()
    options.game = options.game or find_game()
    if not options.game or not os.path.isfile(options.game):
        sys.exit("mod_compare: which game? --game names its program (memories-pc)")
    options.game = os.path.abspath(options.game)
    options.disc = os.path.abspath(options.disc) if options.disc else find_disc(options.game)
    c_manifest, lua_manifest = mod_id_of(options.c_mod), mod_id_of(options.script_mod)
    mod_id = c_manifest.get("id") or os.path.basename(os.path.abspath(options.c_mod))
    if not c_manifest.get("library") and not c_manifest.get("libraries") or not lua_manifest.get("script"):
        sys.exit("mod_compare: the C mod first, then the script")
    settings, progress, pads, commands, shown, end = read_replay(options.replay) if options.replay else ({}, {}, {}, [], {}, 0)
    settings = {key: value for key, value in settings.items() if not re.fullmatch(r"mod\.[^.]+", key)}
    for one in options.setting:
        key, _, value = one.partition("=")
        settings[f"mod.{mod_id}.{key}"] = value
    kept = bool(options.out)
    options.out = os.path.abspath(options.out or tempfile.mkdtemp(prefix="mod-compare-"))
    for side in SIDES:
        shutil.rmtree(os.path.join(options.out, side), ignore_errors=True)
    games, code, comparison = [], 0, None
    script_id = lua_manifest.get("id") or mod_id  # it may have another: its settings and files go by that
    script_settings = {re.sub(rf"^mod\.{re.escape(mod_id)}\.", lambda _: f"mod.{script_id}.", key): value for key, value in settings.items()}
    script_progress = {f"mod-data/{script_id}/" + place.split("/", 2)[2] if place.startswith(f"mod-data/{mod_id}/") else place: data for place, data in progress.items()}
    try:
        for side, mod, own, has, files in (("c", options.c_mod, mod_id, settings, progress), ("lua", options.script_mod, script_id, script_settings, script_progress),
                                           ("none", None, mod_id, settings, progress)):
            games.append(Game(options, side, mod, own, has, files))
        comparison = Comparison(games, options.out)
        if options.replay:
            comparison.replay(pads, commands, shown, end)
        else:
            comparison.tour(options.seed, options.turns)
        comparison.finish()
        message = ""
    except (Differs, Ended) as found:
        message, code = str(found), 1
    finally:
        for game in games:
            game.close()
    played = f"{comparison.frames:,} frames ({', '.join(f'{count:,} in {where}' for where, count in comparison.seen.items())}), {comparison.loads} states loaded" if comparison else ""
    if code:
        print(f"NOT the same: {message}\n{played}\nthe runs, with their logs: {options.out}")
        return 1
    print(f"the same in {played}; {comparison.pictures} pictures of the windows, {len(games[0].told())} lines of the mod's log, "
          f"{len(games[0].files())} files of the mod's.")
    if comparison.loaded_at:
        print(f"The last state was loaded at frame {comparison.loaded_at[-1]:,}, {comparison.c.frame - comparison.loaded_at[-1]:,} frames before the end.")
    if comparison.line_ends:
        print(f"Only the ends of lines are others in {', '.join(sorted(comparison.line_ends))}: a C mod on Windows that opens a file for text writes two characters there, a script one.")
    if comparison.with_effect or comparison.pictures_with_effect:
        print(f"The mod showed in {comparison.with_effect:,} of the frames and {comparison.pictures_with_effect} of the pictures. What it does elsewhere was not compared.")
    else:
        print("But the mod showed in none of them: without it the game was the same. This says nothing of the script yet. Record a replay where the mod does something.")
    if comparison.parted is not None:
        print(f"From frame {comparison.parted:,} on the game with the C mod did not go as it was recorded (another version of the game, other mods then, or a replay that a "
              "program made): see that the mod still did what you wanted compared.")
    if options.headless:
        print("Without windows, so what the mod draws over the picture was not compared.")
    if not kept:
        shutil.rmtree(options.out, ignore_errors=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
