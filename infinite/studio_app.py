"""Desktop entry point for The Cube Infinite Studios. No lobby or multiplayer client."""
import ctypes as ct
import os
from pathlib import Path
import sys

import pygame as pg

from app import Game, dll, engine, run
from physics import Body


def self_test(folder):
    os.environ["SDL_VIDEODRIVER"] = "dummy"
    folder.mkdir(parents=True, exist_ok=False)
    pg.display.init()
    editor = Game(folder / "profile", editor=True)
    try:
        if editor.network is not None:
            raise RuntimeError("Unexpected room in Studios")
        pg.image.save(editor.draw(.016), str(folder / "studios-login.png"))
        editor.input(0, 13)
        editor.input(0, ord("B"))
        flags = editor.flags()
        if not flags & 1024 or not flags & 2048 or flags & 1:
            raise RuntimeError("Expected the Studios account gate")
        if getattr(sys, "frozen", False) and not flags & 4096:
            raise RuntimeError("Invalid Studios installation")
        editor.input(0, 27)
        if not editor.flags() & 1:
            raise RuntimeError("Could not exit Studios")
        (folder / "report.txt").write_text("PASS Studios desktop startup, account gate and exit\n")
    finally:
        editor.close()
        pg.quit()


if __name__ == "__main__":
    if not dll.startup(engine.callback, ct.sizeof(Body)):
        raise SystemExit(1)
    try:
        if len(sys.argv) == 3 and sys.argv[1] == "--self-test":
            self_test(Path(sys.argv[2]).resolve())
        else:
            run(editor=True)
    finally:
        dll.shutdown_game()
