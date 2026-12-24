"""The Cube Infinite. Pygame owns the window, input and frame presentation."""
import ctypes as ct
import json
import os
from pathlib import Path
import sys
import time
import traceback

os.environ["PYGAME_HIDE_SUPPORT_PROMPT"] = "1"
import pygame as pg
from physics import InfiniteCPE

VERSION = "7.0.0-nightly.5"
ROOT = Path(getattr(sys, "_MEIPASS", Path(__file__).resolve().parents[1] / "build"))
dll = ct.CDLL(str(ROOT / "infinite_native.dll"))
engine = InfiniteCPE()
Ptr, Int, Float = ct.c_void_p, ct.c_int, ct.c_float
for name, result, args in (
    ("startup", Int, [Ptr, Int]), ("shutdown_game", None, []),
    ("test_game", Int, [ct.c_wchar_p]), ("create_game", Ptr, [ct.c_wchar_p, Int]),
    ("destroy_game", None, [Ptr]), ("game_flags", Int, [Ptr]),
    ("drop_project", Int, [Ptr, ct.c_wchar_p]),
    ("draw_game", Int, [Ptr, ct.c_double, Ptr]),
    ("input_game", Int, [Ptr, Int, Int, Float, Float]),
    ("room_code", ct.c_char_p, [Ptr]), ("room_update", Int, [Ptr, Int, ct.c_char_p]),
    ("room_send", ct.c_char_p, [Ptr]), ("world_view", ct.c_char_p, [Ptr]),
):
    fn = getattr(dll, name)
    fn.restype, fn.argtypes = result, args


class Game:
    def __init__(self, profile=None, *, editor=False):
        self.handle = dll.create_game(str(profile) if profile else None, editor)
        if not self.handle:
            raise RuntimeError("Unable to open the game profile")
        self.buffer = (ct.c_ubyte * (1280 * 720 * 4))()
        self.image = pg.image.frombuffer(self.buffer, (1280, 720), "BGRA")
        self.image.set_alpha(None)
        self.network = None
        if not editor:
            from room import Room
            self.network = Room(self)

    def close(self):
        if self.network:
            worker = self.network.online
            self.network.close()
            if worker:
                worker.thread.join(4)
        dll.destroy_game(self.handle)

    def flags(self):
        return dll.game_flags(self.handle)

    def code(self):
        return dll.room_code(self.handle).decode("ascii")

    def room(self, action, data=b""):
        if not dll.room_update(self.handle, action, data):
            raise ValueError("Invalid workshop message")

    def send(self):
        return dll.room_send(self.handle)

    def input(self, kind, key=0, x=0, y=0):
        if not dll.input_game(self.handle, kind, key, x, y):
            raise RuntimeError("Input error")

    def draw(self, dt):
        if not dll.draw_game(self.handle, dt, self.buffer):
            raise RuntimeError(engine.error or "Frame rendering failed")
        return self.image


class Display:
    def __init__(self, full=False):
        self.full = full
        w, h = pg.display.get_desktop_sizes()[0]
        width = min(1280, int(min(w, (h - 90) * 16 / 9) * .95))
        self.size = (width, width * 9 // 16)
        self.open()

    def open(self):
        self.screen = pg.display.set_mode((0, 0) if self.full else self.size,
                                          pg.FULLSCREEN if self.full else pg.RESIZABLE)
        self.surface = None
        self.layout()

    def layout(self):
        size = self.screen.get_size()
        if self.surface is None or size != self.surface.get_size():
            self.surface = pg.Surface(size)
            self.dest = pg.Rect(0, 0, 1280, 720).fit(self.surface.get_rect())
            if not self.full:
                self.size = size

    def point(self, pos):
        x, y = pos
        r = self.dest
        return (x - r.x) * 1280 / max(1, r.w), (y - r.y) * 720 / max(1, r.h)

    def show(self, image, full):
        if self.full != full:
            self.full = full
            self.open()
        self.layout()
        # Compose the entire letterboxed frame before touching the visible window.
        r = self.dest
        if r.w < 1 or r.h < 1:
            return
        if r.size != image.get_size():
            image = pg.transform.smoothscale(image, r.size)
        self.surface.blit(image, r)
        self.screen.blit(self.surface, (0, 0))
        pg.display.flip()


KEYS = {pg.K_ESCAPE: 27, pg.K_RETURN: 13, pg.K_KP_ENTER: 13, pg.K_SPACE: 32,
        pg.K_F11: 122, pg.K_F1: 112, pg.K_HOME: 36, pg.K_LEFT: 37, pg.K_RIGHT: 39,
        pg.K_LSHIFT: 16, pg.K_RSHIFT: 16}


def handle(game, display, ev):
    if ev.type == pg.QUIT:
        return False
    if ev.type == pg.DROPFILE:
        dll.drop_project(game.handle, ev.file)
        return True
    if ev.type == pg.TEXTINPUT:
        for char in ev.text:
            game.input(6, ord(char))
    if ev.type in (pg.KEYUP, pg.KEYDOWN):
        key = KEYS.get(ev.key, ev.key - 32 if 97 <= ev.key <= 122 else ev.key)
        if ev.type == pg.KEYDOWN and game.flags() & 8:
            code = game.code()
            if ev.key == pg.K_BACKSPACE:
                game.room(0, b"" if code.startswith("C4-") else code[:-1].encode())
                return True
            if ev.key == pg.K_v and ev.mod & pg.KMOD_CTRL:
                from online import INVITE
                try:
                    value = pg.scrap.get_text().strip()
                except pg.error:
                    value = ""
                if INVITE.fullmatch(value) or (0 < len(value) <= 32 and all(c in "0123456789.:" for c in value)):
                    game.room(0, value.encode())
                return True
            if ev.unicode and ev.unicode in "0123456789.:" and len(code) < 32:
                game.room(0, (code + ev.unicode).encode())
                return True
        game.input(int(ev.type == pg.KEYUP), key, bool(ev.mod & pg.KMOD_CTRL))
    if ev.type == pg.MOUSEMOTION:
        game.input(3, 0, *display.point(ev.pos))
    if ev.type == pg.MOUSEBUTTONDOWN and ev.button in (1, 2, 3):
        game.input(2, {1: 0, 2: 2, 3: 1}[ev.button], *display.point(ev.pos))
    if ev.type == pg.MOUSEBUTTONUP:
        game.input(4)
    if ev.type == pg.WINDOWFOCUSLOST:
        game.input(5)
    return True


def run(*, editor=False):
    pg.display.init()
    title = "The Cube Infinite Studios" if editor else "The Cube Infinite  |  Spring Update"
    pg.display.set_caption(title + " " + VERSION)
    icon = ROOT / ("studios.png" if editor else "spring.png")
    if icon.exists():
        pg.display.set_icon(pg.image.load(icon))
    game = Game(editor=editor)
    try:
        display = Display(bool(game.flags() & 2))
        clock = pg.time.Clock()
        while not game.flags() & 1:
            dt = min(.1, clock.tick(30 if game.flags() & 4 else 60) / 1000)
            for ev in pg.event.get():
                if not handle(game, display, ev):
                    return
            if game.network:
                game.network.tick()
            display.show(game.draw(dt), bool(game.flags() & 2))
    finally:
        game.close()
        pg.quit()


def online_test(host, guest, folder, public=False):
    """Use real endpoints and two game states. The default test needs no internet."""
    import socket
    from room import PREFIX, ANNOUNCE
    from online import decode, unpack
    import zlib

    def wait_for(condition, seconds=12):
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            host.network.tick()
            guest.network.tick()
            if condition():
                return
            time.sleep(.006)
        raise AssertionError("Room timed out")

    for game in host, guest:
        game.input(0, ord("P"))
        game.draw(.01)
    guest.network.find_lan()
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as local:
        local.sendto(b"not a game", ("127.0.0.1", ANNOUNCE))
        local.sendto(PREFIX + b"48235", ("127.0.0.1", ANNOUNCE))
    wait_for(lambda: guest.code() == "127.0.0.1:48235:")
    guest.room(0)
    host.network.internet(1, loopback=not public)
    wait_for(lambda: host.code().startswith("C4-"), 40)
    invite = host.code()
    assert len(decode(invite)[0]) == 32
    try:
        unpack(zlib.compress(b"z" * 8192), 4096)
    except ValueError:
        pass
    else:
        raise AssertionError("Invalid frame accepted")
    guest.room(0, invite.encode())
    if public:
        guest.network.join(invite)
    else:
        guest.network.internet(2, invite, loopback=host.network.online.address)
    wait_for(lambda: host.network.connected and guest.network.connected, 65)
    before = len(json.loads(host.send())["world"]["pieces"])
    host.input(2, 0, 360, 340)
    host.input(4)
    guest.input(2, 0, 840, 340)
    guest.input(4)
    wait_for(lambda: len(json.loads(host.send())["world"]["pieces"]) == before + 2)
    host.input(0, ord("D"))
    host.draw(.08)
    host.input(5)
    expected = json.loads(host.send())["world"]
    wait_for(lambda: json.loads(dll.world_view(guest.handle)) == expected)
    assert expected["camera"] > 16
    pg.image.save(guest.draw(.016), str(folder / "online.png"))
    guest.network.close()
    wait_for(lambda: not host.network.connected)


def test(folder, public=False):
    os.environ["SDL_VIDEODRIVER"] = "dummy"
    folder = folder.resolve()
    if folder.exists():
        return 2
    result = dll.test_game(str(folder))
    report = folder / "report.txt"
    if result:
        if engine.error:
            with report.open("a") as f:
                f.write(engine.error)
        return result
    try:
        pg.display.init()
        display = Display()
        reader = Game(folder / "drop-test")
        try:
            reader.input(0, 27)
            project = folder / "studio-data" / "studios" / "studio-map-1.json"
            handle(reader, display, pg.event.Event(pg.DROPFILE, file=str(project)))
            reader.input(0, 13)
            assert json.loads(dll.world_view(reader.handle))["terrain"]["seed"] == 1
        finally:
            reader.close()
        host, guest = Game(folder / "host"), Game(folder / "guest")
        try:
            for frame in range(112):
                if frame == 42:
                    display.screen = pg.display.set_mode((815, 510), pg.RESIZABLE)
                display.show(host.draw(.1), False)
                light = pg.transform.average_color(display.screen, display.dest)[:3]
                assert 5 < sum(light) / 3 < 245, (frame, light)
            pg.image.save(display.screen, str(folder / "display.png"))
            host.input(0, 27)
            guest.input(0, 27)
            host.input(0, ord("P"))
            guest.input(0, ord("P"))
            code = host.network.host("127.0.0.1")
            guest.network.join(code)

            def pump(seconds=.22):
                end = time.monotonic() + seconds
                while time.monotonic() < end:
                    host.network.tick()
                    guest.network.tick()
                    time.sleep(.003)

            pump()
            assert host.network.connected and guest.network.connected
            initial = json.loads(host.send())["world"]
            assert initial["infinite"]
            host.input(2, 0, 480, 200)
            host.input(4)
            guest.input(0, ord("8"))
            guest.input(2, 0, 720, 200)
            guest.input(4)
            pump()
            state = json.loads(host.send())["world"]
            assert len(state["pieces"]) == len(initial["pieces"]) + 2
            if getattr(sys, "frozen", False):
                assert state["pieces"][-1][9][0] == 6
            for player, name in [(host, "host"), (guest, "guest")]:
                display.show(player.draw(.016), False)
                pg.image.save(display.screen, str(folder / (name + ".png")))
            guest.input(2, 1, 480, 200)
            guest.input(4)
            pump()
            assert len(json.loads(host.send())["world"]["pieces"]) == len(initial["pieces"]) + 1
            host.input(0, 32)
            for _ in range(12):
                display.show(host.draw(.016), False)
            pump()
            assert json.loads(host.send())["world"]["pieces"][-1][3] > 5
            try:
                host.room(6, b'{"pointer":[0,0,true],"edits":[[0,400,240,99,2,0,false]]}')
            except ValueError:
                pass
            else:
                raise AssertionError("Invalid edit accepted")
            guest.network.close()
            pump()
            assert not host.network.connected
            online_test(host, guest, folder, public)
        finally:
            host.close()
            guest.close()
            pg.quit()
        with report.open("a") as f:
            f.write("PASS Online co-op, shared camera, two edits, LAN discovery and leave\n")
            f.write("PASS Pygame presentation, resizing, LAN pair, edits, run, rejection and disconnect\n")
        return 0
    except Exception:
        with report.open("a") as f:
            f.write(traceback.format_exc())
        return 1


if __name__ == "__main__":
    from physics import Body
    if not dll.startup(engine.callback, ct.sizeof(Body)):
        raise SystemExit(1)
    try:
        if len(sys.argv) == 3 and sys.argv[1] in ("--self-test", "--online-test"):
            raise SystemExit(test(Path(sys.argv[2]), sys.argv[1] == "--online-test"))
        run()
    finally:
        dll.shutdown_game()
