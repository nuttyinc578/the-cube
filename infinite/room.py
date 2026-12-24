"""Two-player, host-authoritative workshops over the internet or a trusted LAN."""
from online import Online
import pygame as pg
import ipaddress
import secrets
import select
import socket
import time


ANNOUNCE = 47633
PREFIX = b"CUBE-INFINITE-4 "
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
        self.online = self.beacon = self.scanner = None
        self.announce_at = self.stop_at = 0

    def close(self, message=""):
        if self.online:
            self.online.stop()
        for sock in (self.peer, self.listener, self.beacon, self.scanner):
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
        if not address.startswith("127."):
            try:
                self.beacon = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
                self.beacon.setsockopt(socket.SOL_SOCKET, socket.SO_BROADCAST, 1)
                self.beacon.bind((address, 0))
                self.beacon.setblocking(False)
            except OSError:
                self.disable_beacon()
        return code

    def disable_beacon(self):
        if self.beacon:
            self.beacon.close()
            self.beacon = None

    def find_lan(self):
        # Only listen for Cube room announcements. No probes or PIN broadcasts.
        self.scanner = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.scanner.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        self.scanner.bind(("", ANNOUNCE))
        self.scanner.setblocking(False)
        self.stop_at = time.monotonic() + 5
        self.game.room(0)
        self.game.room(4, b"Listening for nearby Cube workshops...")

    def discover(self):
        try:
            msg, (source, _) = self.scanner.recvfrom(100)
        except BlockingIOError:
            msg, source = b"", ""
        port = msg[len(PREFIX):]
        if msg.startswith(PREFIX) and port.isdigit() and 1024 <= int(port) <= 65535 and local(source):
            self.game.room(0, f"{source}:{int(port)}:".encode())
            self.game.room(5, b"Room found. Type the six-digit PIN from the host.")
        elif time.monotonic() >= self.stop_at:
            self.game.room(5, b"No room found. Enter the full LAN code instead.")
        else:
            return
        self.scanner.close()
        self.scanner = None

    def internet(self, side, code="", *, loopback=False):
        self.side = side
        self.online = Online(side, code, loopback=loopback)
        if side == 1:
            self.game.room(0)
        self.game.room(4, b"Opening an online room..." if side == 1 else b"Joining online workshop...")

    def join(self, code):
        if code.startswith("C4-"):
            self.internet(2, code)
            return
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
            expected = b"CPE7.4 " + self.pin.encode() if self.side == 1 else b"CPE7.4 OK"
            if data != expected:
                raise ValueError("Wrong code or version")
            if self.side == 1:
                self.outgoing = b"CPE7.4 OK\n"
                self.disable_beacon()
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
            elif request == 4:
                self.internet(1)
            elif request == 5:
                try:
                    pg.scrap.put_text(self.game.code())
                    self.game.room(4, b"Copied. Send the code privately to one friend.")
                except pg.error:
                    self.game.room(4, b"Clipboard unavailable. Try copying again.")
            elif request == 6:
                self.find_lan()
            if self.online:
                self.online.poll(self.game)
                self.connected = self.online.connected
            elif self.scanner:
                self.discover()
            else:
                self.pump()
        except (ValueError, OSError, OverflowError):
            if self.listener and self.peer and not self.connected:
                self.peer.close()
                self.peer = None
            else:
                self.close("Check the invite and internet connection, then retry." if self.online
                           else "Could not connect. Check the code and network.")

    def pump(self):
        if self.beacon and time.monotonic() >= self.announce_at:
            self.announce_at = time.monotonic() + 1
            try:
                self.beacon.sendto(PREFIX + str(self.listener.getsockname()[1]).encode(),
                                   ("255.255.255.255", ANNOUNCE))
            except OSError:
                self.disable_beacon()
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
            self.outgoing = b"CPE7.4 " + self.pin.encode() + b"\n"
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
