#!/usr/bin/env python3
"""Starts the real client against a file server on this computer and checks that it reaches the login
screen: the start-up code (client, GameShell, SignLink, the audio threads) that no other test runs.

  python tools/smoke.py <build folder> [--seconds N] [--keep <folder>]

Opens the game's window for a moment. Works on a copy of testdata/cache530 in a temporary folder and
on ports of its own, so it touches no other cache or server.
"""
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


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('build')
    ap.add_argument('--seconds', type=int, default=14)
    ap.add_argument('--keep', help='leave the pictures and output here')
    a = ap.parse_args()
    exe = os.path.abspath(os.path.join(a.build, 'rt4' + ('.exe' if os.name == 'nt' else '')))
    folder = tempfile.mkdtemp(prefix='rt4-smoke-')
    server = subprocess.Popen([sys.executable, os.path.join(ROOT, 'tools', 'js5server.py'), os.path.join(ROOT, 'testdata', 'cache530'),
                               '--port', '45594', '--port', '45595', '--wl-port', '45600'], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    ok = True
    try:
        home = os.path.join(folder, 'home')
        shutil.copytree(os.path.join(ROOT, 'testdata', 'cache530'), os.path.join(home, 'cache', 'runescape'))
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
        bad = [l for l in text.splitlines() if 'xception' in l or 'checked heap' in l or 'crash' in l]
        ok = code == 0 and seen > 200 and not bad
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
