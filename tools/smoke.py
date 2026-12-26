#!/usr/bin/env python3
"""Starts the real client against a file server on this computer and checks that it reaches the login
screen: the start-up code (client, GameShell, SignLink, the audio threads) that no other test runs.

  python tools/smoke.py <build folder> [--seconds N] [--keep <folder>] [--empty]

Opens the game's window for a moment. Works on a copy of testdata/cache530 in a temporary folder and
on ports of its own, so it touches no other cache or server.

With --empty the client starts without a cache and has to download what it needs; then every group it
has written must be the same as in testdata/cache530.
"""
import re
import argparse
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import time
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CONFIG = '{"ip_management": "127.0.0.1", "ip_address": "127.0.0.1", "server_port": 45593, "world": 1, "wl_port": 45600, "js5_port": 45600}\n'


def colours(png):
    """The number of different colours in a picture, on every 16th pixel (8-bit RGB or RGBA)."""
    data = open(png, 'rb').read()
    at, packed = 8, b''
    while at < len(data):
        n, kind = struct.unpack('>I4s', data[at:at + 8])
        body = data[at + 8:at + 8 + n]
        if kind == b'IHDR':
            width, height, _, colour = struct.unpack('>IIBB', body[:10])
        elif kind == b'IDAT':
            packed += body
        at += 12 + n
    raw = zlib.decompress(packed)
    size = 4 if colour == 6 else 3
    # each row's filter leaves equal pixels equal often enough to tell a picture from a blank one
    row = width * size + 1
    return len({raw[y * row + 1 + x * size:y * row + 1 + x * size + 3] for y in range(0, height, 16) for x in range(0, width, 16)})


def groups(folder, archive, only=None):
    """The groups of an archive on disk, as {number: bytes}."""
    index = open(os.path.join(folder, 'main_file_cache.idx%d' % archive), 'rb').read()
    found = {}
    with open(os.path.join(folder, 'main_file_cache.dat2'), 'rb') as data:
        for group in range(len(index) // 6):
            length = int.from_bytes(index[group * 6:group * 6 + 3], 'big')
            sector = int.from_bytes(index[group * 6 + 3:group * 6 + 6], 'big')
            if sector == 0 or (only is not None and group not in only):
                continue
            body, part = b'', 0
            while len(body) < length:
                data.seek(sector * 520)
                block = data.read(520)
                if struct.unpack('>HH', block[:4]) != (group & 0xFFFF, part) or block[7] != archive:
                    raise ValueError('archive %d group %d: part %d is not where it should be' % (archive, group, part))
                body += block[8:8 + min(512, length - len(body))]
                sector, part = int.from_bytes(block[4:7], 'big'), part + 1
            found[group] = body
    return found


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('build')
    ap.add_argument('--seconds', type=int, default=14)
    ap.add_argument('--keep', help='leave the pictures and output here')
    ap.add_argument('--empty', action='store_true', help='start without a cache')
    a = ap.parse_args()
    exe = os.path.abspath(os.path.join(a.build, 'rt4' + ('.exe' if os.name == 'nt' else '')))
    folder = tempfile.mkdtemp(prefix='rt4-smoke-')
    server = subprocess.Popen([sys.executable, os.path.join(ROOT, 'tools', 'js5server.py'), os.path.join(ROOT, 'testdata', 'cache530'),
                               '--port', '45594', '--port', '45595', '--wl-port', '45600'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ok = True
    try:
        home = os.path.join(folder, 'home')
        original = os.path.join(ROOT, 'testdata', 'cache530')
        cache = os.path.join(home, 'cache', 'runescape')
        if a.empty:
            # empty files, so that the client doesn't look for a cache anywhere else
            os.makedirs(cache)
            for n in ['dat2', 'idx255'] + ['idx%d' % i for i in range(28)]:
                open(os.path.join(cache, 'main_file_cache.' + n), 'w').close()
        else:
            shutil.copytree(original, cache)
        with open(os.path.join(folder, 'config.json'), 'w') as f:
            f.write(CONFIG)
        with open(os.path.join(folder, 'control.txt'), 'w') as f:
            f.write('wait %d\nshot login.png\nwait 500\nquit\n' % (a.seconds * 1000))
        start = time.time()
        with open(os.path.join(folder, 'out.txt'), 'w') as out:
            code = subprocess.call([exe, '-DclientHomeOverride=' + home.replace('\\', '/') + '/', '-Drt4.control=control.txt'],
                                   cwd=folder, stdout=out, stderr=subprocess.STDOUT, timeout=a.seconds + 60)
        text = open(os.path.join(folder, 'out.txt'), errors='replace').read()
        picture = os.path.join(folder, 'login.png')
        seen = colours(picture) if os.path.exists(picture) else 0
        written, wrong = 0, []
        if a.empty:
            for archive in list(range(28)) + [255]:
                mine = groups(cache, archive)
                theirs = groups(original, archive, mine)
                written += len(mine)
                wrong += ['archive %d group %d differs' % (archive, g) for g in mine if mine[g] != theirs.get(g)]
            print('%d groups downloaded, %d of them wrong' % (written, len(wrong)))
        bad = wrong + [l for l in text.splitlines() if re.search(r'Error|EndOfFile|xception|error_game', l) or 'checked heap' in l or 'crash' in l]
        ok = code == 0 and seen > 200 and not bad and (written > 0 or not a.empty)
        print('%s: exit code %d after %.0f s, %d colours on the login screen' % ('PASS' if ok else 'FAILED', code, time.time() - start, seen))
        for l in bad[:20]:
            print('  ' + l)
        if a.keep:
            os.makedirs(a.keep, exist_ok=True)
            for n in ('out.txt', 'login.png'):
                if os.path.exists(os.path.join(folder, n)):
                    shutil.copy(os.path.join(folder, n), a.keep)
    finally:
        server.kill()
        server.wait()
        shutil.rmtree(folder, ignore_errors=True)
    sys.exit(0 if ok else 1)


if __name__ == '__main__':
    main()
