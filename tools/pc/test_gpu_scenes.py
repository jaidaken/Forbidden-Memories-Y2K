#!/usr/bin/env python3
"""Live test of mods' own .glb scenes (built game with the OpenGL picture and user-supplied disc; notes/gpu-scenes.md).

A script mod draws walls made here, of one bright colour that nothing of the game has, in a duel with 3D Monsters' ten monsters:
behind them, before them, in the field's place and over it. The picture must have the wall whole where it stands before a monster
or a card, and the monster where the wall is behind it. VRAM must be what it is without the mod, frame by frame; where no scene is
shown (Internal 1x, the setting off, the software picture) the picture must be the game's own, too, and the game's memory what it is where one is.
Then a state is saved with a scene on and loaded, in the same game and in another.

No window opens (SDL's offscreen driver). --gles needs a library path with OpenGL ES 3 for the executable's word size.

    python3 tools/pc/test_gpu_scenes.py [--executable PATH] [--scale 2] [--gles] [--code] [--set msaa=4 ...]
"""
import argparse
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys

from test_gpu_models import mod_target
from yfm_control import Game

ROOT = Path(__file__).resolve().parents[2]
sys.dont_write_bytecode = True  # nothing beside the example: the SDK takes its folder whole
sys.path.insert(0, str(ROOT / "examples/mods/lua-scene"))
from make_scene import Mesh, write  # noqa: E402

OUT = ROOT / "tmp/pc/gpu-scenes-test"
DECK = [1, 35, 58, 4, 9, 16, 21, 38, 70, 82] * 4
WALL = (255, 0, 255)
# Where the game draws the ten monsters and nothing of its interface, seen across: in pixels of 320 x 240.
MIDDLE = (70, 62, 250, 136)
# Where the first card played lies, seen from above.
CARD = (6, 58, 58, 112)

SCRIPT = """
local scenes = {}
function frame()
    local say = yfm.files.read("say")
    if not say or say == "" or not yfm.model.field() then return end
    local name, rest = say:match("^(%S+)%s*(.*)$")
    if name == "free" then -- all but one more to be drawn
        for other, scene in pairs(scenes) do yfm.model.free(scene) scenes[other] = nil end
        name, rest = rest:match("^(%S+)%s*(.*)$")
    end
    scenes[name] = scenes[name] or assert(yfm.model.load(name))
    local where = {}
    for key, value in rest:gmatch("(%w+)=(%S+)") do
        if value == "true" then where[key] = true else where[key] = tonumber(value) end
    end
    yfm.model.draw(scenes[name], where)
end
"""

# What is drawn: how much of the middle has to be the wall, least and most, in the picture that shows it.
CASES = {
    "nothing": ("", 0, 0),
    "behind the monsters": ("wall.glb z=420", 0.2, 0.9),
    "before the monsters": ("wall.glb z=-190", 0.99, 1),  # a wing may reach through it
    "before them, but behind=true": ("wall.glb z=-190 behind=true", 0.2, 0.9),
    "over the field": ("wall.glb z=420 over=true", 0.2, 0.9),
    "half gone": ("wall.glb z=-190 fade=128", 0, 0),
    "on the ground": ("floor.glb", 0.1, 0.8),
    "far off": ("wall.glb z=420 scale=300", 0, 0.1),
    "far off, over the field": ("wall.glb z=420 scale=300 over=true", 0, 0.1),
}


def make_code_mod(walls, executable):
    """The same wall by a mod in C."""
    folder = walls.parent / "own-scene"
    folder.mkdir()
    shutil.copy(ROOT / "tests/pc/mod_fixtures/own_scene.c", folder)
    shutil.copy(walls / "wall.glb", folder)
    (folder / "mod.json").write_text(json.dumps({"id": "own-scene", "name": "Own scene", "library": "own-scene", "enabled": True}))
    subprocess.run([sys.executable, str(ROOT / "tools/pc/build_mod.py"), str(folder), "--target", mod_target(executable)], check=True, stdout=subprocess.DEVNULL)


def make_mod(out):
    folder = out / "user/mods/walls"
    folder.mkdir(parents=True)
    wall, floor = Mesh(), Mesh()
    wall.grid(4, 4, lambda u, v: (12 * u - 6, 12 * v - 6, 0, u, v))
    wall.triangles = [(a, c, b) for a, b, c in wall.triangles]  # towards the player
    floor.grid(4, 4, lambda u, v: (12 * u - 6, 0, 12 * v - 6, u, v))
    paint = [{"pbrMetallicRoughness": {"baseColorFactor": [1, 0, 1, 1]}, "extensions": {"KHR_materials_unlit": {}}}]
    for name, mesh in (("wall", wall), ("floor", floor)):
        write(folder / f"{name}.glb", [(name, 0, mesh, (0, 0, 0))], paint, [])
    (folder / "main.lua").write_text(SCRIPT)
    (folder / "say").write_text("")
    (folder / "mod.json").write_text(json.dumps({"id": "walls", "name": "Walls", "script": "main.lua", "enabled": True}))
    return folder


def share(picture, where=MIDDLE, colour=WALL):
    """How much of the middle, or of another part, is the wall's colour, or another."""
    data = picture.read_bytes()
    head = re.match(rb"P6\s+(\d+)\s+(\d+)\s+255\s", data)
    w, h = int(head[1]), int(head[2])
    aside = (w - h * 4 // 3) // 2  # a widescreen picture's sides
    x1, y1, x2, y2 = (v * h // 240 for v in where)
    found = all_ = 0
    for y in range(y1, y2, 2):
        row = data[head.end() + (y * w + aside + x1) * 3:head.end() + (y * w + aside + x2) * 3]
        found += sum(row[i:i + 3] == bytes(colour) for i in range(0, len(row), 6))
        all_ += len(range(0, len(row), 6))
    return found / all_


class Run:
    def __init__(self, arguments, name, settings, monsters=True, mod=True, code=False, extra=None):
        self.out = OUT / name
        shutil.rmtree(self.out, ignore_errors=True)
        self.folder = make_mod(self.out)
        if code:
            make_code_mod(self.folder, arguments.executable)
        env = {"SDL_VIDEODRIVER": "offscreen", "SDL_AUDIODRIVER": "dummy", "MEMORIES_TRACE": "frames,mods", "MEMORIES_DUMP_PICTURE": "1", **(extra or {})}
        if arguments.gles:
            env["MEMORIES_GLES"] = "1"
        if monsters:
            env["MEMORIES_MOD_3D_MONSTERS_TEST"] = "1"
        self.game = Game(arguments.executable, out=self.out, env=env, headless=False, timeout=300, settings={
            "menu_scale": 1, "touch_controls": 0, "internal_scale": arguments.scale, "gpu_models": 1, "mod.3d-monsters": int(monsters), "mod.walls": int(mod), "mod.own-scene": int(code),
            **dict(item.split("=", 1) for item in arguments.set), **settings})

    def __enter__(self):
        self.game.__enter__()
        self.game.goto("duel", opponent=1, deck=DECK)
        self.game.duel_ready()
        self.game.wait_turn(("hand",))
        self.game.step(40)
        return self

    def __exit__(self, *error):
        return self.game.__exit__(*error)

    def say(self, words, frames=4):
        (self.folder / "say").write_text(words)
        self.game.step(frames)

    def log(self):
        return (self.out / "game.log").read_text(errors="replace")


def cases(arguments, name, settings, mod=True, monsters=True, extra=None):
    """The hash and the picture of each case, and the log."""
    seen = {}
    with Run(arguments, name, settings, mod=mod, monsters=monsters, extra=extra) as run:
        for number, (case, (words, _, _)) in enumerate(CASES.items()):
            run.say(words)
            # The first picture of a scene, too, and the first without it: neither may have both fields, or none.
            seen[case] = run.game.hash(), run.game.shot(f"{number}.ppm")
        run.say(CASES["before the monsters"][0], 260)  # for the log's line of 120
        memory = None if monsters else bytes(run.game.peek(0x80010000, 0x1D0000))
    return seen, memory, run.log()


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--executable", type=Path, default=ROOT / "tmp/pc/game32/memories-pc")
    parser.add_argument("--scale", type=int, default=2)
    parser.add_argument("--gles", action="store_true")
    parser.add_argument("--set", nargs="*", default=[], metavar="KEY=VALUE", help="settings for all, as msaa=4")
    parser.add_argument("--code", action="store_true", help="a mod in C, too (it takes build_mod.py's compiler)")
    arguments = parser.parse_args()
    problems = []

    def expect(what, text):
        if not what:
            problems.append(text)
            print("WRONG:", text, flush=True)

    without, _, log = cases(arguments, "without", {}, mod=False)
    expect("mods' scenes" not in log, "without a scene something of one was made")
    shown, _, log = cases(arguments, "shown", {})
    for case, (_, least, most) in CASES.items():
        part = share(shown[case][1])
        print(f"{case}: {part:.1%} of the middle is the wall", flush=True)
        expect(least <= part <= most, f"{case}: {part:.1%} of the middle is the wall, not {least:.0%} to {most:.0%}")
        expect(shown[case][0] == without[case][0], f"{case}: VRAM is not what it is without the mod")
    empty, field = (share(shown[case][1], colour=(0, 0, 0)) for case in ("far off", "far off, over the field"))
    expect(empty > field + 0.2, f"the game's field is not left out: {empty:.1%} of the middle is empty, and {field:.1%} with the field")
    expect(shown["nothing"][1].read_bytes() == without["nothing"][1].read_bytes(), "a mod with nothing drawn changes the picture")
    drawn = [tuple(map(int, found)) for found in re.findall(r"mods' scenes over 120 replays: (\d+) drawn, .*? (\d+) runs tested, (\d+) apart", log)]
    expect(drawn and drawn[-1][0] >= 118, f"the log has {drawn} for the scenes drawn, tested and apart")
    expect(sum(d[1] for d in drawn) > 0 and not sum(d[2] for d in drawn), f"runs were not tested against the scene: {drawn}")
    expect("not shown for now" not in log and "script error" not in log, "the log has an error")

    # Not shown: the game's own field, and nothing of it in the log.
    for name, settings, extra in (("off", {"gpu_models": 0}, {}), ("low", {"internal_scale": 1}, {}), ("software", {"internal_scale": 2}, {"MEMORIES_GL_PICTURE": "0"})):
        plain, _, _ = cases(arguments, name + "-without", settings, mod=False, extra=extra)
        hidden, _, log = cases(arguments, name, settings, extra=extra)
        expect(all(hidden[c][0] == plain[c][0] and hidden[c][1].read_bytes() == plain[c][1].read_bytes() for c in CASES),
               f"{name}: the picture is not the game's own")
        expect("mods' scenes" not in log, f"{name}: something of a scene was made")

    # The game's memory, up to the sound driver's, which goes by the clock: the same whether the picture shows it or not.
    _, one, _ = cases(arguments, "memory-shown", {}, monsters=False)
    _, other, _ = cases(arguments, "memory-off", {"gpu_models": 0}, monsters=False)
    apart = [0x80010000 + i for i, (a, b) in enumerate(zip(one, other)) if a != b]
    expect(not apart, f"the game's memory knows: {len(apart)} bytes differ, {[hex(a) for a in apart[:40]]}")

    # One scene for another as the game runs, let go and loaded again, up to one whose vertices 16 bits cannot number.
    with Run(arguments, "changed", {}) as run:
        fine = Mesh()
        fine.grid(299, 299, lambda u, v: (12 * u - 6, 12 * v - 6, 0, u, v))
        fine.triangles = [(a, c, b) for a, b, c in fine.triangles]
        write(run.folder / "fine.glb", [("fine", 0, fine, (0, 0, 0))], [{"pbrMetallicRoughness": {"baseColorFactor": [1, 0, 1, 1]},
                                                                        "extensions": {"KHR_materials_unlit": {}}}], [])
        for number, name in enumerate(("wall", "fine", "wall", "fine", "floor", "wall")):
            run.say(f"free {name}.glb z=-190", 4)
            part = share(run.game.shot(f"{number}-{name}.ppm"))
            expect(name == "floor" or part >= 0.99, f"scene {number}, {name}.glb in the last one's place: {part:.1%} of the middle is the wall")
        expect("script error" not in run.log(), "the script ended as it changed scenes")

    # A state, in the same game and in another.
    with Run(arguments, "state", {}) as run:
        run.say(CASES["before the monsters"][0], 8)
        state = run.game.save("scene.state")
        run.say("", 8)
        expect(share(run.game.shot("gone.ppm")) == 0, "the wall stays when it is not drawn any more")
        run.say(CASES["before the monsters"][0], 1)
        run.game.load(state)
        run.game.step(2)
        expect(share(run.game.shot("loaded.ppm")) >= 0.99, "the scene is not there after a load")
    with Run(arguments, "state-again", {}) as run:
        run.say(CASES["before the monsters"][0], 0)
        run.game.load(state)
        run.game.step(2)
        expect(share(run.game.shot("loaded.ppm")) >= 0.99, "the scene is not there after a load in another game")

    # A card, seen from above: a flat picture of the game's, and its cursor. The ground is under them.
    with Run(arguments, "above", {}, monsters=False) as run:
        run.say(CASES["on the ground"][0], 8)
        run.game.play_card(0, face_up=True)
        run.game.wait_turn(("field",))
        run.game.step(20)
        above = run.game.shot("above.ppm")
        expect(share(above) >= 0.9 and share(above, CARD) <= 0.3, f"from above {share(above):.1%} is the ground, and {share(above, CARD):.1%} where the card lies")
        # Seen across, the cards of both sides: polygons, and their shadows, the wall before them and behind them.
        run.game.end_turn()
        run.say(CASES["behind the monsters"][0], 8)
        cards = share(run.game.shot("cards.ppm"))
        run.say(CASES["before the monsters"][0], 8)
        hidden = share(run.game.shot("cards-hidden.ppm"))
        expect(0.5 < cards < 0.995 and hidden == 1, f"cards before the wall: {cards:.2%} of the middle is the wall; behind it: {hidden:.2%}")

    if arguments.code:
        with Run(arguments, "code", {}, mod=False, code=True) as run:
            expect(share(run.game.shot("code.ppm")) >= 0.99, "the wall of the mod in C is not there")

    print("gpu scenes:", f"{len(problems)} wrong" if problems else "ok")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
