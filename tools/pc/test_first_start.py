#!/usr/bin/env python3
"""What resolution an install starts at, in the built game (user-supplied disc; notes/pc-build.md, "What a new install
starts at"): Internal 2x where nothing of the player's is there yet, and what it had everywhere else.

Each case is a user directory and one or more starts in it, with a window that does not open (SDL's offscreen driver)
and no settings file named. The size of the picture at the boot logos and the resolution in settings.txt are looked at.
--gles tries OpenGL ES 3, and its context lost in the first run.

    python3 tools/pc/test_first_start.py [--executable PATH] [--gles] [--jobs N]
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import shutil
import sys

from yfm_control import Game

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "tmp/pc/first-start-test"
LOGO = 200      # a frame of the boot's 320x240 pictures (the movie after them is never scaled)
QUIET = "a new install without the 2x picture"
TOLD = "refused ("

# name: (what is in the user directory, [(variables, the scale seen, the one saved, in the log, not in it)])
NOTHING, PLAYED = None, {"reports/last-session.log": "x\n"}
CASES = {
    "new": (NOTHING, [({}, 2, 2, "", QUIET), ({}, 2, 2, "", QUIET)]),
    "played, no settings": (PLAYED, [({}, 1, None, "", QUIET), ({}, 1, None, "", QUIET)]),
    "settings without the key": ({"settings.txt": "volume=40\n"}, [({}, 1, None, "", QUIET), ({}, 1, None, "", QUIET)]),
    "1x chosen": ({"settings.txt": "internal_scale=1\n"}, [({}, 1, 1, "", QUIET)]),
    "4x chosen": ({"settings.txt": "internal_scale=4\n"}, [({}, 4, 4, "", QUIET)]),
    "no OpenGL picture": (NOTHING, [({"MEMORIES_GL_PICTURE": "0"}, 1, 1, QUIET, TOLD), ({}, 1, 1, "", QUIET)]),
    "2x refused": (NOTHING, [({"MEMORIES_GL_FAIL_SCALE": "2"}, 1, 1, QUIET, "\0"), ({}, 1, 1, "", QUIET)]),
    "2x refused to a player": ({"settings.txt": "internal_scale=2\n"}, [({"MEMORIES_GL_FAIL_SCALE": "2"}, 1, 2, TOLD, QUIET), ({}, 2, 2, "", QUIET)]),
    "a variable": (NOTHING, [({"MEMORIES_INTERNAL_SCALE": "4"}, 4, 2, "", QUIET), ({}, 2, 2, "", QUIET)]),
    "the console look": (NOTHING, [({"MEMORIES_ORIGINAL_LOOK": "1"}, 1, 2, "", QUIET), ({}, 2, 2, "", QUIET)]),
    "headless": (NOTHING, [({"MEMORIES_HEADLESS": "1"}, 1, None, "", QUIET)]),
}
LOST = {
    "context lost": (NOTHING, [({"MEMORIES_TEST_GL_RESET": "100"}, 2, 2, "device was reset", QUIET), ({}, 2, 2, "", QUIET)]),
    "context lost for good": (NOTHING, [({"MEMORIES_TEST_GL_RESET": "100fail"}, 1, 1, QUIET, "\0"), ({}, 1, 1, "", QUIET)]),
}


def saved(user):
    path = user / "settings.txt"
    lines = dict(line.split("=", 1) for line in path.read_text().split() if "=" in line) if path.is_file() else {}
    if "new_install" in lines:
        return "a new install's mark"
    return int(lines["internal_scale"]) if "internal_scale" in lines else None


def run(arguments, name, files, starts):
    out = OUT / name.replace(" ", "-").replace(",", "")
    shutil.rmtree(out, ignore_errors=True)
    user, wrong = out / "player", []
    for path, text in (files or {}).items():
        (user / path).parent.mkdir(parents=True, exist_ok=True)
        (user / path).write_text(text)
    for at, (env, scale, kept, said, unsaid) in enumerate(starts):
        env = {"SDL_VIDEODRIVER": "offscreen", "SDL_AUDIODRIVER": "dummy", "MEMORIES_DUMP_PICTURE": "1", "MEMORIES_TRACE": "menu",
               "MEMORIES_SETTINGS": "", "MEMORIES_USER_DIR": str(user), **({"MEMORIES_GLES": "1"} if arguments.gles else {}), **env}
        with Game(arguments.executable, out=out / f"start-{at}", env=env, headless=False, timeout=600) as game:
            game.wait_until(lambda g: g.frame >= LOGO, 3000, every=10, what="the logos")
            size = game.shot("logo.ppm").read_bytes()[:20].split()[1:3]
        log = (out / f"start-{at}/game.log").read_text(errors="replace")
        seen = tuple(map(int, size))
        if seen != (320 * scale, 240 * scale):
            wrong.append(f"start {at}: the picture is {seen}, not {scale}x")
        if saved(user) != kept:
            wrong.append(f"start {at}: {saved(user)} is saved, not {kept}")
        if said not in log or unsaid in log:
            wrong.append(f"start {at}: the log lacks {said!r} or has {unsaid!r}")
    print(f"{name}: {'; '.join(wrong) or 'ok'}", flush=True)
    return not wrong


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--executable", type=Path, default=ROOT / "tmp/pc/game32/memories-pc")
    parser.add_argument("--gles", action="store_true")
    parser.add_argument("--jobs", type=int, default=2)
    arguments = parser.parse_args()
    cases = {**CASES, **(LOST if arguments.gles else {})}
    with ThreadPoolExecutor(arguments.jobs) as pool:
        good = list(pool.map(lambda case: run(arguments, case[0], *case[1]), cases.items()))
    print("test_first_start:", "passed" if all(good) else "FAILED")
    return 0 if all(good) else 1


if __name__ == "__main__":
    sys.exit(main())
