"""Invite-only two-player CPE rooms over Iroh QUIC. No network activity on import."""
import asyncio
import base64
import os
import queue
import re
import secrets
import threading
import time
import zlib

ALPN = b"nuttyinc/the-cube/workshop/3"
LIMIT = {1: 3_500_000, 2: 4096}
INVITE = re.compile(r"C3-[A-Za-z0-9_-]{66}")


def encode(endpoint_id, relay, secret):
    raw = bytes([relay]) + endpoint_id + secret
    return "C3-" + base64.urlsafe_b64encode(raw).decode().rstrip("=")


def decode(code):
    if not INVITE.fullmatch(code):
        raise ValueError("Expected an Infinite invite")
    raw = base64.urlsafe_b64decode(code[3:] + "==")
    if len(raw) != 49 or encode(raw[1:33], raw[0], raw[33:]) != code:
        raise ValueError("Invalid invite")
    return raw[1:33], raw[0], raw[33:]


def unpack(data, limit):
    decoder = zlib.decompressobj()
    packet = decoder.decompress(data, limit + 1)
    if not decoder.eof or decoder.unused_data or len(packet) > limit or not packet or b"\0" in packet:
        raise ValueError("Malformed room frame")
    return packet


class Online:
    """A single worker owns the endpoint. Only the game thread touches the native world."""

    def __init__(self, side, code="", *, loopback=False):
        self.side = side
        self.invite = None if side == 1 else decode(code)
        self.loopback = loopback
        self.events = queue.Queue(16)
        self.outbox = queue.Queue(2)
        self.done = threading.Event()
        self.error = ""
        self.next_send = 0
        self.connected = False
        self.thread = threading.Thread(target=self.run, name="Infinite online", daemon=True)
        self.thread.start()

    def stop(self):
        self.done.set()

    def poll(self, game):
        for _ in range(8):
            try:
                kind, data = self.events.get_nowait()
            except queue.Empty:
                break
            if kind == "invite":
                game.room(0, data.encode())
                game.room(4, b"Waiting for one guest. Only share the invite privately.")
            elif kind == "ready":
                game.room(self.side)
                self.connected = True
            else:
                game.room(6, data)
        if self.error:
            raise ConnectionError(self.error)
        now = time.monotonic()
        if self.connected and now >= self.next_send and not self.outbox.full():
            data = game.send()
            if not data or len(data) > LIMIT[self.side]:
                raise ValueError("Workshop is too large")
            self.outbox.put_nowait(data)
            self.next_send = now + .05

    def run(self):
        try:
            asyncio.run(self.session())
        except Exception as exc:
            if not self.done.is_set():
                self.error = type(exc).__name__

    async def session(self):
        task = asyncio.create_task(self.serve())
        try:
            while not self.done.is_set():
                if task.done():
                    await task
                    raise ConnectionError("Room closed")
                await asyncio.sleep(.05)
        finally:
            task.cancel()
            await asyncio.gather(task, return_exceptions=True)

    async def serve(self):
        import iroh

        if self.loopback:
            mode = iroh.RelayMode.disabled()
        elif url := os.getenv("CUBE_RELAY_URL"):
            if not url.startswith("https://"):
                raise ValueError("Relay URL must be HTTPS")
            mode = iroh.RelayMode.custom_from_urls([url])
        else:
            mode = iroh.RelayMode.default_mode()
        relays = sorted(mode.relay_map().urls())
        options = iroh.EndpointOptions(alpns=[ALPN] if self.side == 1 else [], relay_mode=mode,
                                       bind_addr="127.0.0.1:0" if self.loopback else None)
        ep = await asyncio.wait_for(iroh.Endpoint.bind(options), 10)
        try:
            if not self.loopback:
                await asyncio.wait_for(ep.online(), 25)
            if self.side == 1:
                secret = secrets.token_bytes(16)
                if self.loopback:
                    self.address = next(x for x in ep.addr().direct_addresses() if x.startswith("127.0.0.1:"))
                    index = 0
                else:
                    index = relays.index(ep.addr().relay_url())
                self.events.put_nowait(("invite", encode(ep.id().to_bytes(), index, secret)))
                conn, stream = await asyncio.wait_for(self.accept(ep, secret), 600)
            else:
                key, index, secret = self.invite
                # An invite cannot specify an arbitrary server, URL or local IP.
                relay = None if self.loopback else relays[index]
                addr = iroh.EndpointAddr(iroh.EndpointId.from_bytes(key), relay,
                                         [self.loopback] if self.loopback else [])
                async with asyncio.timeout(28):
                    conn = await ep.connect(addr, ALPN)
                    stream = await conn.open_bi()
                    await stream.send().write_all(secret)
                    if await stream.recv().read_exact(2) != b"OK":
                        raise ConnectionError("Invite rejected")
            try:
                self.events.put_nowait(("ready", None))
                async with asyncio.TaskGroup() as tasks:
                    tasks.create_task(self.reader(stream.recv()))
                    tasks.create_task(self.writer(stream.send()))
            finally:
                conn.close(0, b"Workshop closed")
        finally:
            await asyncio.wait_for(ep.close(), 3)

    async def accept(self, ep, secret):
        while True:
            incoming = await ep.accept_next()
            if incoming is None:
                raise ConnectionError("Endpoint closed")
            conn = None
            try:
                async with asyncio.timeout(6):
                    conn = await (await incoming.accept()).connect()
                    stream = await conn.accept_bi()
                    if not secrets.compare_digest(await stream.recv().read_exact(16), secret):
                        raise ValueError("Invite rejected")
                    await stream.send().write_all(b"OK")
                    return conn, stream
            except Exception:
                if conn is not None:
                    conn.close(1, b"Invalid invite")

    async def reader(self, rx):
        limit = LIMIT[3 - self.side]
        window, count = time.monotonic(), 0
        while True:
            async with asyncio.timeout(15):
                size = int.from_bytes(await rx.read_exact(4), "big")
                if not 0 < size <= limit + 2048:
                    raise ValueError("Invalid packet size")
                data = await rx.read_exact(size)
            if time.monotonic() - window >= 1:
                window, count = time.monotonic(), 0
            count += 1
            if count > 60:
                raise ValueError("Room traffic limit")
            self.events.put_nowait(("packet", unpack(data, limit)))

    async def writer(self, tx):
        last, sent = None, 0
        while True:
            if self.outbox.empty():
                await asyncio.sleep(.008)
                continue
            packet = self.outbox.get_nowait()
            # Repeated guest edits are significant. Only coalesce idle host snapshots.
            if self.side == 1 and last == packet and time.monotonic() - sent < 2:
                continue
            last, sent = packet, time.monotonic()
            data = zlib.compress(packet, 1)
            await asyncio.wait_for(tx.write_all(len(data).to_bytes(4, "big") + data), 12)
