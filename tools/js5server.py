"""A local JS5 (update server) for testing the client without the live servers.

    python tools/js5server.py <cache dir> [--port 43594] [--port 43595] [--wl-port 43600]

Serves the groups of a revision 530 disk cache (main_file_cache.dat2 / .idx*) over the JS5
protocol that rt4.Js5NetQueue speaks:
  handshake  client: [15][int revision]          server: [0] (or [6] when the revision differs)
  request    client: [op][archive][short group]  op 0 = prefetch, 1 = urgent,
                                                 2/3 = logged in/out, 4 = xor key, 7 = drop
  response   [archive][short group][compression | 0x80 if prefetch][int length][rest of container]
             with a 0xFF byte before every 512-byte block after the first.
(255, 255) is the master index: per archive the CRC-32 and version of its index container.

It also answers the world list request (WorldList.fetch) on --wl-port with a single world, id 1 on
127.0.0.1. Point the client at it with a config.json next to the executable:
  {"ip_management": "127.0.0.1", "server_port": 43593, "world": 1, "wl_port": 43600}
(the client connects to server_port + world, and alternates with port 43595 on errors).
"""
import bz2
import gzip
import os
import socket
import struct
import sys
import threading
import zlib

REVISION = 530


class Cache:
    def __init__(self, path):
        self.dat = open(os.path.join(path, "main_file_cache.dat2"), "rb")
        self.idx = {}
        for name in os.listdir(path):
            if name.startswith("main_file_cache.idx"):
                self.idx[int(name[len("main_file_cache.idx"):])] = open(os.path.join(path, name), "rb")
        self.lock = threading.Lock()
        self.archives = max(a for a in self.idx if a != 255) + 1

    def read(self, archive, group):
        """The stored container (with any version trailer), or None."""
        f = self.idx.get(archive)
        if f is None:
            return None
        with self.lock:
            f.seek(group * 6)
            e = f.read(6)
            if len(e) < 6:
                return None
            size = (e[0] << 16) | (e[1] << 8) | e[2]
            sector = (e[3] << 16) | (e[4] << 8) | e[5]
            if size <= 0 or sector <= 0:
                return None
            out = bytearray()
            part = 0
            big = group > 0xFFFF
            while len(out) < size:
                self.dat.seek(sector * 520)
                hdr = self.dat.read(10 if big else 8)
                if big:  # [int group][short part][3-byte next sector][archive]
                    g, p = struct.unpack(">IH", hdr[0:6])
                    nxt = (hdr[6] << 16) | (hdr[7] << 8) | hdr[8]
                    a = hdr[9]
                else:    # [short group][short part][3-byte next sector][archive]
                    g, p = struct.unpack(">HH", hdr[0:4])
                    nxt = (hdr[4] << 16) | (hdr[5] << 8) | hdr[6]
                    a = hdr[7]
                if g != group or p != part or a != archive:
                    return None
                chunk = min(size - len(out), 510 if big else 512)
                out += self.dat.read(chunk)
                sector = nxt
                part += 1
            return bytes(out)


def container_length(c):
    """Length of a container without its version trailer."""
    compression = c[0]
    length = struct.unpack(">I", c[1:5])[0]
    return 5 + length + (4 if compression != 0 else 0)


def decompress(c):
    compression = c[0]
    length = struct.unpack(">I", c[1:5])[0]
    if compression == 0:
        return c[5:5 + length]
    data = c[9:9 + length]
    if compression == 1:
        return bz2.decompress(b"BZh1" + data)
    return gzip.decompress(data)


def index_version(c):
    d = decompress(c)
    protocol = d[0]
    return struct.unpack(">i", d[1:5])[0] if protocol >= 6 else 0


def build_master(cache):
    out = bytearray()
    for a in range(cache.archives):
        c = cache.read(255, a)
        if c is None:
            out += struct.pack(">ii", 0, 0)
            continue
        c = c[:container_length(c)]
        out += struct.pack(">Ii", zlib.crc32(c) & 0xFFFFFFFF, index_version(c))
    return bytes([0]) + struct.pack(">I", len(out)) + bytes(out)


def response(archive, group, container, prefetch):
    body = container[:container_length(container)]
    head = bytes([archive]) + struct.pack(">H", group) + bytes([body[0] | (0x80 if prefetch else 0)]) + body[1:5]
    rest = body[5:]
    out = bytearray(head)
    block = len(head)
    for b in rest:
        if block == 512:
            out.append(0xFF)
            block = 1
        out.append(b)
        block += 1
    return bytes(out)


def recv_exact(conn, n):
    buf = b""
    while len(buf) < n:
        part = conn.recv(n - len(buf))
        if not part:
            raise EOFError()
        buf += part
    return buf


def serve(conn, addr, cache, master):
    key = 0
    try:
        op = recv_exact(conn, 1)[0]
        if op != 15:
            return
        rev = struct.unpack(">i", recv_exact(conn, 4))[0]
        if rev != REVISION:
            conn.sendall(bytes([6]))
            return
        conn.sendall(bytes([0]))
        print("js5: %s connected" % (addr,), flush=True)
        while True:
            req = recv_exact(conn, 4)
            op, archive, group = req[0], req[1], struct.unpack(">H", req[2:4])[0]
            if op in (0, 1):
                if archive == 255 and group == 255:
                    c = master
                else:
                    c = cache.read(archive, group)
                if c is None:
                    print("js5: missing %d/%d" % (archive, group), flush=True)
                    continue
                data = response(archive, group, c, op == 0)
                if key:
                    data = bytes(b ^ key for b in data)
                conn.sendall(data)
            elif op == 4:
                key = archive
            elif op == 7:
                return
    except (EOFError, ConnectionError, OSError):
        pass
    finally:
        conn.close()
        print("js5: %s closed" % (addr,), flush=True)


def smart(v):
    return struct.pack(">B", v) if v < 128 else struct.pack(">H", v + 0x8000)


def jstr2(s):
    return b"\0" + s.encode("latin-1") + b"\0"


def world_list():
    """WorldList.decode: version 1, one country, one world (id 1 on 127.0.0.1), then player counts."""
    body = bytes([1, 1])                          # version, hasWorlds
    body += smart(1) + smart(0) + jstr2("Local")  # countries: count, flag, name
    body += smart(1) + smart(1) + smart(1)        # minId, maxId, size
    body += smart(0) + bytes([0]) + struct.pack(">i", 0) + jstr2("") + jstr2("127.0.0.1")
    body += struct.pack(">i", 1)                  # checksum
    body += smart(0) + struct.pack(">H", 0)       # players: index 0, 0 players
    return struct.pack(">H", len(body)) + body


def serve_world_list(conn, addr):
    """WorldList.fetch: client sends [255][int checksum]; reply [0][short length][world list]."""
    try:
        req = recv_exact(conn, 5)
        if req[0] != 255:
            return
        conn.sendall(bytes([0]) + world_list())
        print("wl: sent world list to %s" % (addr,), flush=True)
    except (EOFError, ConnectionError, OSError):
        pass
    finally:
        conn.close()


def main():
    args = sys.argv[1:]
    if not args:
        sys.exit(__doc__)
    cache = Cache(args[0])
    ports = [int(args[i + 1]) for i in range(len(args)) if args[i] == "--port"] or [43594, 43595]
    wl_ports = [int(args[i + 1]) for i in range(len(args)) if args[i] == "--wl-port"] or [43600]
    master = build_master(cache)
    print("js5: %d archives; serving %s on 127.0.0.1:%s; world list on %s" % (cache.archives, args[0], ports, wl_ports), flush=True)

    def listen(p):
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        s.bind(("127.0.0.1", p))
        s.listen(8)
        return s

    def accept_loop(s, handler, extra):
        while True:
            conn, addr = s.accept()
            threading.Thread(target=handler, args=(conn, addr) + extra, daemon=True).start()

    for p in wl_ports:
        threading.Thread(target=accept_loop, args=(listen(p), serve_world_list, ()), daemon=True).start()
    servers = [listen(p) for p in ports]
    for s in servers[1:]:
        threading.Thread(target=accept_loop, args=(s, serve, (cache, master)), daemon=True).start()
    accept_loop(servers[0], serve, (cache, master))


if __name__ == "__main__":
    main()
