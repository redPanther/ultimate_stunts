#!/usr/bin/env python3
"""A network game with the real server: first with somebody who sends wrong messages, then a race.

usage: networktest.py SERVER CLIENT CONFIGURATION_TEMPLATE DATA_FOLDER
Runs in the current folder.
"""
import os
import shutil
import socket
import subprocess
import sys
import time

server_program, client_program, template, data = sys.argv[1:5]
TEXT, CHOICE, CAR, INPUT, CHAT, CONFIRMATION, CHUNK = 8, 2, 5, 4, 7, 9, 10
failures = 0


def check(ok, what):
    global failures
    print("ok  " if ok else "FAIL", what, flush=True)
    if not ok: failures += 1


def configuration(name):
    folder = os.path.abspath(name).replace("\\", "/")
    shutil.rmtree(folder, ignore_errors=True)
    os.makedirs(folder + "/save/tracks")
    with open(template, encoding="utf-8") as f: text = f.read()
    text = text.replace("@usdatadir@", data + "/").replace("~/.ultimatestunts/saveddata/", folder + "/save/")
    with open(folder + "/test.conf", "w", encoding="utf-8") as f: f.write(text)
    return folder


def free_port():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.bind(("127.0.0.1", 0))
        return s.getsockname()[1]


class Peer:
    """Sends any bytes to the server"""
    def __init__(self, port, address="127.0.0.1"):
        self.socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.socket.settimeout(1.0)
        self.socket.bind((address, 0))
        self.port, self.counter = port, 0

    def send(self, kind, content, reliable=1):
        self.counter += 1
        header = bytes([kind, reliable, self.counter >> 8 & 255, self.counter & 255])
        self.socket.sendto(header + content, ("127.0.0.1", self.port))
        return self.counter

    def text(self, text):
        if isinstance(text, str): text = text.encode()
        return self.send(TEXT, bytes([len(text)]) + text)

    def receive(self, wanted, seconds=2.0):
        """The first message for which wanted(message) is true"""
        end = time.time() + seconds
        while time.time() < end:
            try: message = self.socket.recv(8192)
            except (socket.timeout, ConnectionError): continue
            if wanted(message): return message
        return None

    def result(self, counter, seconds=2.0):
        """What the server has answered to a message"""
        m = self.receive(lambda m: m[0] == CONFIRMATION and counter == m[5] * 256 + m[6], seconds)
        return None if m is None else m[7]

    def download(self, name):
        """The first piece of a file, or None"""
        self.text("GET" + name)
        name = name.encode()
        m = self.receive(lambda m: m[0] == CHUNK and m[5:5 + m[4]] == name, 1.5)
        return None if m is None else m[13 + m[4]:]


def main():
    port = free_port()
    here = configuration("server")
    shutil.copy(data + "/tracks/small.track", here + "/save/tracks/only-here.track")
    open(here + "/save/tracks/empty.track", "w").close()
    with open(here + "/secret.txt", "w") as f: f.write("secret")
    log = open("server.log", "w")
    server = subprocess.Popen([server_program, f"--conf={here}/test.conf", f"port={port}", "minPlayers=1",
                               "track=tracks/only-here.track"], stdin=subprocess.PIPE, stdout=log, stderr=log)
    try:
        time.sleep(1.0)
        attack(port)
        check(server.poll() is None, "the server is still running")
        race(server, port)
    finally:
        if server.poll() is None:
            try: server.communicate(b"exit\n", timeout=15)
            except subprocess.TimeoutExpired: server.kill()
        log.close()
    check(server.returncode == 0, f"the server has ended normally ({server.returncode})")
    sys.exit(1 if failures else 0)


def text(value):
    value = value.encode()
    return bytes([len(value)]) + value


def attack(port):
    peer = Peer(port)
    check(peer.download("tracks/only-here.track") is None, "no files for strangers")
    check(peer.result(peer.text("JOIN")) == 0, "joins")
    check((peer.download("tracks/only-here.track") or b"").startswith(b"TRACKFILE"), "downloads a track")
    check(peer.download("../secret.txt") is None, "doesn't get a file outside")
    check(peer.result(peer.text("GETtracks/empty.track")) == 0, "an empty file")

    # Messages that are too short, too long, or nonsense
    for kind in range(12):
        for content in (b"", b"\xff", b"\x00" * 3, b"\xff" * 40, bytes(range(256)) * 8):
            peer.send(kind, content)
    peer.socket.sendto(b"", ("127.0.0.1", port))
    peer.socket.sendto(b"\x08", ("127.0.0.1", port))

    # Cars that are none
    for file in ("../secret.txt", "tracks/small.track", "cars/../../secret.txt", "cars/none.conf"):
        check(peer.result(peer.send(CHOICE, bytes([CAR]) + text(file) + text("x") + b"\0")) == 255, "refuses the car " + file)

    # Leaving while a file is on its way: the number of the next client must not be used
    other = Peer(port)
    other.text("JOIN")
    for file in ("textures/road1.jpg", "tracks/default.track", "cars/generic/engine.wav") * 20: other.text("GET" + file)
    other.text("LEAVE")
    peer.text("LEAVE")

    # One who asks for a large file and never confirms it must not stop the downloads of others
    silent = Peer(port)
    silent.text("JOIN")
    silent.text("GETtextures/rock1.jpg")
    time.sleep(1.0)
    other = Peer(port)
    other.text("JOIN")
    check((other.download("tracks/only-here.track") or b"").startswith(b"TRACKFILE"), "somebody silent doesn't stop downloads")
    for p in (silent, other): p.text("LEAVE")

    # Who leaves gives the places for players back
    car = bytes([CAR]) + text("cars/diablo.conf") + text("x") + b"\0"
    for _ in range(9):
        guest = Peer(port)
        guest.text("JOIN")
        results = [guest.result(guest.send(CHOICE, car)) for _ in range(9)]
        guest.text("LEAVE")
        if results != list(results[:8]) + [255] or 255 in results[:8] or len(set(results)) != 9: break
    else: results = None
    check(results is None, "places for players are free again")

    # The clients of one computer can't take all places for players
    group = [Peer(port) for _ in range(3)]
    for p in group: p.text("JOIN")
    results = [p.result(p.send(CHOICE, car)) for p in group for _ in range(8)]
    check(255 not in results[:16] and results[16:] == [255] * 8, "at most 16 players of one address")
    if sys.platform == "linux":
        other = Peer(port, "127.0.0.2")
        other.text("JOIN")
        check(other.result(other.send(CHOICE, car)) != 255, "somebody else can still play")
        other.text("LEAVE")
    for p in group: p.text("LEAVE")

    # Joining again and again doesn't use up the places for others
    greedy = Peer(port)
    for _ in range(100): greedy.text("JOIN")
    time.sleep(0.5)
    others = [Peer(port) for _ in range(5)]
    check([p.result(p.text("JOIN")) for p in others] == [0] * 5, "the same client can't take several places")
    for p in others + [greedy]: p.text("LEAVE")
    time.sleep(0.3)

    # Many clients: some get in, others are refused
    crowd = [Peer(port) for _ in range(20)]
    results = [p.result(p.text("JOIN"), 1.0) for p in crowd]
    check(results.count(0) == 12 and results.count(1) == 8, f"at most 12 clients of one address ({results.count(0)})")
    if sys.platform == "linux":  # has more addresses for itself
        for i in range(2, 6): crowd += [Peer(port, f"127.0.0.{i}") for _ in range(8)]
        results = [p.result(p.text("JOIN"), 1.0) for p in crowd[20:]]
        check(results.count(0) == 20 and results.count(1) == 12, f"at most 32 clients ({results.count(0)} more)")
        # Who has only joined has to go after some seconds, but not the others
        for p in crowd[:12]: p.text("PING")
        time.sleep(5.5)
        late = [Peer(port, "127.0.0.9") for _ in range(8)]
        check([p.result(p.text("JOIN")) for p in late] == [0] * 8, "there is room again after some seconds")
        check(all(p.result(p.text("PING")) == 0 for p in crowd[:3]), "active clients stay")
        crowd += late
    for p in crowd: p.text("LEAVE")

    # The answer to somebody who looks for servers is short, and doesn't stop the server
    peer.send(TEXT, text("ULTIMATESTUNTS 0.7.4"), 0)
    start = time.time()
    answer = peer.receive(lambda m: m[0] == TEXT)
    check(answer is not None and len(answer) < 70, "answers to a search")
    check(peer.result(peer.text("JOIN")) == 0 and time.time() - start < 2.0, "goes on immediately")
    peer.text("LEAVE")
    # One who joins and is never ready must not stop the race: see race()


def race(server, port):
    Peer(port).text("JOIN")  # never says anything again
    folder = configuration("client")
    client = subprocess.Popen([client_program, f"--conf={folder}/test.conf", str(port), "8"],
                              stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    time.sleep(1.0)
    server.stdin.write(b"start\n")
    server.stdin.flush()
    try: output = client.communicate(timeout=170)[1].decode("utf-8", "replace")
    except subprocess.TimeoutExpired:
        client.kill()
        output = "RESULT: takes too long"
    result = [line for line in output.splitlines() if line.startswith("RESULT")]
    print("    ", *result)
    check(client.returncode == 0, "a race on a track that only the server has")


main()
