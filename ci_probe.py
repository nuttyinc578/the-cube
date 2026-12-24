"""CI only. Exchange one synthetic invite over a separate ID-pinned bootstrap channel."""
import asyncio, json, sys, time
from pathlib import Path
import iroh
sys.path.insert(0, "infinite")
from online import Online

class Game:
    def __init__(self, host):
        self.host, self.code, self.done = host, "", False
        self.world = {"infinite":True, "camera":18, "pieces":[[1,0,8,4,0,0,0,0,0]]}

    def room(self, action, data=b""):
        if action == 0:
            self.code = data.decode()
        if action != 6:
            return
        msg = json.loads(data)
        if self.host:
            if msg["edits"]:
                x, y = msg["edits"][0][1:3]
                assert (x,y) == (840,340)
                if len(self.world["pieces"]) == 1:
                    self.world["pieces"].append([2,0,(x-640)/40+18,y/40,0,0,0,0,0])
                self.done = True
        else:
            assert msg["world"]["infinite"]
            if len(msg["world"]["pieces"]) == 2:
                assert msg["world"]["pieces"][1][2:4] == [23,8.5]
                self.done = True

    def send(self):
        msg = {"pointer":[840,340,True]}
        if self.host:
            msg["world"] = self.world
        else:
            msg["edits"] = [] if self.done else [[0,840,340,0,0,0,False]]
        return json.dumps(msg).encode()

async def run():
    alp = b"cube-qa-bootstrap-3"
    if sys.argv[1]=="create":
        key = iroh.SecretKey.generate()
        Path("test.key").write_bytes(key.to_bytes())
        ep = await iroh.Endpoint.bind(iroh.EndpointOptions(secret_key=key.to_bytes()))
        await ep.online()
        Path("public.json").write_text(json.dumps([ep.id().to_bytes().hex(), ep.addr().relay_url()]))
        await ep.close()
        return
    host = sys.argv[1]=="host"
    our, home = json.loads(Path("public.json").read_text())
    other, relay = json.loads(Path("other/public.json").read_text())
    assert home in iroh.RelayMode.default_mode().relay_map().urls()
    assert relay in iroh.RelayMode.default_mode().relay_map().urls()
    ep = await iroh.Endpoint.bind(iroh.EndpointOptions(secret_key=Path("test.key").read_bytes(),
        relay_mode=iroh.RelayMode.custom_from_urls([home]), alpns=[alp]))
    await ep.online()
    peer = iroh.EndpointId.from_bytes(bytes.fromhex(other))
    game = Game(host)
    async def wait(room, predicate):
        while not predicate():
            room.poll(game)
            await asyncio.sleep(.01)
    if host:
        room = Online(1)
        await wait(room, lambda: bool(game.code))
        while True:
            incoming = await ep.accept_next()
            conn = await (await incoming.accept()).connect()
            if conn.remote_id().to_bytes() == peer.to_bytes():
                break
            conn.close(1, b"Rejected")
        stream = await conn.accept_bi()
        assert await stream.recv().read_exact(2)==b"QA"
        await stream.send().write_all(game.code.encode())
    else:
        for attempt in range(10):
            try:
                conn = await asyncio.wait_for(ep.connect(iroh.EndpointAddr(peer,relay,[]),alp), 8)
                break
            except Exception:
                await asyncio.sleep(2)
        else:
            raise RuntimeError("No bootstrap connection")
        assert conn.remote_id().to_bytes()==peer.to_bytes()
        stream = await conn.open_bi()
        await stream.send().write_all(b"QA")
        game.code=(await stream.recv().read_exact(69)).decode()
        room = Online(2, game.code)
    try:
        await wait(room, lambda: game.done)
        await stream.send().write_all(b"OK")
        if host:
            while True:
                rx=asyncio.create_task(stream.recv().read_exact(2))
                await wait(room, rx.done)
                assert rx.result()==b"OK"
                break
        else:
            assert await stream.recv().read_exact(2)==b"OK"
        print("PASS independent Windows runner:",sys.argv[1],"invite, edit, camera and updated world")
        await asyncio.sleep(1)
    finally:
        room.stop()
        room.thread.join(5)
        await ep.close()

asyncio.run(asyncio.wait_for(run(), 160))
