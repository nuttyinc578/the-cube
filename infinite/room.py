"""Two-player, host-authoritative workshops for a trusted IPv4 LAN."""
import ipaddress
import secrets
import select
import socket
import time


NETWORKS = tuple(map(ipaddress.ip_network, ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16", "127.0.0.0/8")))


def local(address):
    ip = ipaddress.IPv4Address(address)
    return any(ip in net for net in NETWORKS)


def interface():
    try:
        choices = socket.gethostbyname_ex(socket.gethostname())[2]
        return next(ip for ip in choices if local(ip) and not ip.startswith("127."))
    except (OSError, StopIteration):
        return "127.0.0.1"


class Room:
    def __init__(self, game):
        self.game = game
        self.listener = self.peer = None
        self.side = 0
        self.connected = self.joining = False
        self.outgoing = self.buffer = b""
        self.next_send = 0

    def close(self, message=""):
        for sock in (self.peer, self.listener):
            if sock:
                sock.close()
        if self.connected or not message:
            self.game.room(3)
        else:
            self.game.room(5, message.encode())
        self.__init__(self.game)

    def host(self, address=None):
        address = address or interface()
        self.listener = socket.socket()
        self.listener.bind((address, 0))
        self.listener.listen(1)
        self.listener.setblocking(False)
        self.pin = str(100000 + secrets.randbelow(900000))
        port = self.listener.getsockname()[1]
        code = f"{address}:{port}:{self.pin}"
        self.game.room(0, code.encode())
        self.game.room(4, b"Waiting for a guest. Share this code privately." if address != "127.0.0.1"
                       else b"Local play only. No private LAN address found.")
        self.side = 1
        return code

    def join(self, code):
        ip, port, pin = code.split(":")
        if not local(ip) or not 1024 <= int(port) <= 65535 or not pin.isdigit() or len(pin) != 6:
            raise ValueError("Invalid room")
        self.pin = pin
        self.side = 2
        self.peer = socket.socket()
        self.prepare()
        self.joining = True
        self.peer.connect_ex((ip, int(port)))
        self.game.room(4, b"Connecting to workshop...")

    def prepare(self):
        self.peer.setblocking(False)
        self.peer.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
        self.last_received = self.window = time.monotonic()
        self.received = 0
        self.outgoing = self.buffer = b""

    def line(self, data):
        if not self.connected:
            expected = b"CPE7.2 " + self.pin.encode() if self.side == 1 else b"CPE7.2 OK"
            if data != expected:
                raise ValueError("Wrong code or version")
            if self.side == 1:
                self.outgoing = b"CPE7.2 OK\n"
                self.listener.close()
                self.listener = None
            self.game.room(self.side)
            self.connected = True
        else:
            if b"\0" in data:
                raise ValueError("Bad packet")
            self.game.room(6, data)

    def tick(self):
        request = (self.game.flags() >> 4) & 15
        try:
            if request == 3:
                self.close()
            elif request == 1:
                self.host()
            elif request == 2:
                self.join(self.game.code())
            self.pump()
        except (ValueError, OSError, OverflowError):
            if self.listener and self.peer and not self.connected:
                self.peer.close()
                self.peer = None
            else:
                self.close("Could not connect. Check the code, network and game version.")

    def pump(self):
        if self.listener and not self.peer:
            try:
                self.peer, (ip, _) = self.listener.accept()
            except BlockingIOError:
                return
            if not local(ip):
                raise ValueError("Private networks only")
            self.prepare()
        if not self.peer:
            return
        now = time.monotonic()
        if now - self.last_received > (15 if self.connected else 6):
            raise TimeoutError()
        if self.joining:
            _, writable, errors = select.select([], [self.peer], [self.peer], 0)
            if errors:
                raise ConnectionError()
            if not writable:
                return
            self.joining = False
            self.outgoing = b"CPE7.2 " + self.pin.encode() + b"\n"
        try:
            chunk = self.peer.recv(262144 if self.side == 2 else 16384)
            if not chunk:
                raise ConnectionError()
            self.buffer += chunk
        except BlockingIOError:
            pass
        limit = 3_500_000 if self.side == 2 else 4096
        if now - self.window >= 1:
            self.received = 0
            self.window = now
        for _ in range(8):
            if b"\n" not in self.buffer:
                break
            data, self.buffer = self.buffer.split(b"\n", 1)
            self.received += 1
            if self.received > 60 or len(data) > limit:
                raise ValueError("Room traffic limit")
            self.line(data)
            self.last_received = now
        if len(self.buffer) > limit:
            raise ValueError("Oversized packet")
        if self.connected and not self.outgoing and now >= self.next_send:
            data = self.game.send()
            if not data or len(data) > (4096 if self.side == 2 else 3_500_000):
                raise ValueError("Invalid room state")
            self.outgoing = data + b"\n"
            self.next_send = now + 1 / 30
        if self.outgoing:
            try:
                n = self.peer.send(self.outgoing)
                self.outgoing = self.outgoing[n:]
            except BlockingIOError:
                pass
