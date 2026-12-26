#!/usr/bin/env python3
"""Stands in for the game where tools/pc/mod_compare.py is tested: its control channel, and a picture that is a number. A mod is a folder of
the user's mods with a "does" file, whose words say what it does: "shows" changes the picture while cross is held, "late" makes it another
from frame 700 on, "log" logs a line at frame 500, "memory" changes a byte then, "ends" is a script that ends, "loses" forgets a load, "unbuilt" is a library for another game."""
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
frame = jumps = pad = loaded = 0
kept = {}


def answer(line):
    global frame, jumps, pad, loaded
    what, *rest = line.split()
    if what == "step":
        frame += int(rest[0])
        if frame == 500 and "log" in does:
            print(f"[t 1 us frame {frame} vb {frame} mods] {mod}: here", flush=True)
        if frame == 500 and "ends" in does:
            print(f"memories-pc: mod {mod}: script error: main.lua:3: no", flush=True)
        return f"ok frame {frame} vblank {frame}"
    if what == "pad":
        pad = int(rest[1], 16) if rest[0] == "1" else pad
    elif what == "hash":
        return f"ok {frame * 31 + pad * 7 + (99 if 'shows' in does and pad & 0x4000 else 0) + ('late' in does and frame >= 700) + ('loses' in does and loaded and frame > loaded + 40)}"
    elif what == "info":
        return f"ok frame {frame} vblank {frame} mode {3 if jumps else 8} build 1 jumps {jumps} clock x"
    elif what == "jump":
        jumps += 1
    elif what == "peek":
        return "ok 80" if frame % 100 < 50 else "ok 00"
    elif what in ("save", "load"):
        if what == "save":
            with open(rest[0], "wb") as out:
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
    for line in connection.makefile("r"):
        connection.sendall((answer(line) + "\n").encode())
sys.exit(0)
