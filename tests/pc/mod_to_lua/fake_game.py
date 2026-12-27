#!/usr/bin/env python3
"""Stands in for the game where tools/pc/mod_compare.py is tested: its control channel, and a picture that is a number. A mod is a folder of
the user's mods with a "does" file, whose words say what it does: "shows" changes the picture while cross is held, "late" makes it another
from frame 700 on, "log" logs a line at frame 500, "memory" changes a byte then, "ends" is a script that ends, "loses" forgets a load, "unbuilt" is a library for another game. "saves" writes a file at frame 500 and "byte" another byte in it, "open" has it whole
only as the game ends, "counts" shows how often cross was pressed, and "stale" does not get that back from a load."""
import os, socket, struct, sys

user = os.environ["MEMORIES_USER_DIR"]
does, mod = set(), ""
with open(os.environ["MEMORIES_SETTINGS"]) as handle:
    on = dict(line.strip().split("=", 1) for line in handle)
for name in os.listdir(os.path.join(user, "mods")):
    if on.get(f"mod.{name}") == "1":
        mod = name
        with open(os.path.join(user, "mods", name, "does")) as handle:
            does = set(handle.read().split())
manifest = open(os.path.join(user, "mods", mod, "mod.json")).read() if mod else ""
if '"library"' in manifest and "unbuilt" not in does:
    print(f"memories-pc: mods: {mod} loaded its code (x.o)", flush=True)
if '"script"' in manifest:
    print(f"[t 1 us frame 0 vb 0 mods] {mod} runs main.lua", flush=True)
frame = jumps = pad = loaded = pressed = 0
drawn = shown = ""  # a picture is on the screen a frame after it was drawn
kept = {}


def write(data):
    folder = os.path.join(user, "mod-data", mod)
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, "scores.sav"), "wb") as out:
        out.write(data)


def picture():
    return f"{frame * 31 + pressed * 1000 * ('counts' in does) + pad * 7 + (99 if 'shows' in does and pad & 0x4000 else 0) + ('late' in does and frame >= 700) + ('loses' in does and loaded and frame > loaded + 40)}"


def answer(line):
    global frame, jumps, pad, loaded, pressed, drawn, shown
    what, *rest = line.split()
    if what == "step":
        for _ in range(int(rest[0])):
            frame += 1
            drawn, shown = picture(), drawn
        if frame == 500 and "log" in does:
            print(f"[t 1 us frame {frame} vb {frame} mods] {mod}: here", flush=True)
        if frame == 500 and "ends" in does:
            print(f"memories-pc: mod {mod}: script error: main.lua:3: no", flush=True)
        if frame == 500 and "saves" in does:
            write(b"abcd" if "open" in does else b"abcXefgh" if "byte" in does else b"abcdefgh")
        return f"ok frame {frame} vblank {frame}"
    if what == "pad":
        pressed += rest[0] == "1" and int(rest[1], 16) == 0x4000 and pad != 0x4000
        pad = int(rest[1], 16) if rest[0] == "1" else pad
    elif what == "hash":
        return f"ok {picture()}"
    elif what == "shot":
        with open(line.split(" ", 1)[1].rstrip("\n"), "w") as out:
            out.write(shown)
    elif what == "info":
        return f"ok frame {frame} vblank {frame} mode {3 if jumps else 8} build 1 jumps {jumps} clock x"
    elif what == "jump":
        jumps += 1
    elif what == "peek":
        return "ok 80" if frame % 100 < 50 else "ok 00"
    elif what == "savemem":
        kept[rest[0]] = pressed
    elif what == "loadmem":
        pressed = pressed if "stale" in does else kept[rest[0]]
        return f"ok frame {frame} vblank {frame}"
    elif what == "quit":
        if "open" in does:
            write(b"abcdefgh")
    elif what in ("save", "load"):
        if what == "save":
            with open(line.split(" ", 1)[1].rstrip("\n"), "wb") as out:
                memory = bytearray(64)
                memory[9] = "memory" in does and frame >= 500
                out.write(b"\0" * 16 + struct.pack("<16sI", b"memory", 64) + memory)
        else:
            loaded = loaded or frame
    return "ok"


with socket.socket() as listener:
    listener.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    listener.bind(("127.0.0.1", int(os.environ["MEMORIES_CONTROL"])))
    listener.listen(1)
    connection, _ = listener.accept()
    connection.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    for line in connection.makefile("r", encoding="utf-8"):
        connection.sendall((answer(line) + "\n").encode())
        if line.startswith("quit"):
            break
sys.exit(0)
