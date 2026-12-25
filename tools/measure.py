#!/usr/bin/env python3
"""Times a build's heavier tests and their peak memory, to compare before and after a change.

  python tools/measure.py <build folder> [--save <file.json>] [--against <file.json>] [--runs N]

Each test runs N times (default 2), one at a time, and the fastest run counts. Leave the computer
alone meanwhile. The tests need the local files in testdata (see README.md).
"""
import argparse
import ctypes
import json
import os
import subprocess
import time

CACHE = 'testdata/cache530'
TESTS = [
    ('config', 'test_config', 'config530.txt', []),
    ('scene sd', 'test_scene', 'scene530.txt', []),
    ('scene hd', 'test_scene', 'scene530-hd.txt', ['--hd']),
    ('game hd', 'test_scene', 'game530-hd.txt', ['--hd', '--game']),
    ('interfaces sd', 'test_interfaces', 'interfaces530.txt', []),
]


def peak_memory(process):
    """The most memory the finished process used, in MB (0 where Windows can't be asked)."""
    if os.name != 'nt':
        return 0

    class Counters(ctypes.Structure):
        _fields_ = [('cb', ctypes.c_uint32), ('faults', ctypes.c_uint32)] + [
            (n, ctypes.c_size_t) for n in ('peak', 'working', 'a', 'b', 'c', 'd', 'pagefile', 'peakPagefile')]

    c = Counters()
    c.cb = ctypes.sizeof(c)
    f = ctypes.windll.psapi.GetProcessMemoryInfo
    f.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint32]
    f(int(process._handle), ctypes.byref(c), c.cb)
    return c.peak / 1048576


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('build')
    ap.add_argument('--save')
    ap.add_argument('--against')
    ap.add_argument('--runs', type=int, default=2)
    a = ap.parse_args()
    before = json.load(open(a.against)) if a.against else {}
    out = {}
    for name, exe, golden, flags in TESTS:
        path = os.path.abspath(os.path.join(a.build, exe + ('.exe' if os.name == 'nt' else '')))
        best = memory = None
        for _ in range(a.runs):
            start = time.perf_counter()
            p = subprocess.Popen([path, CACHE, 'testdata/golden/' + golden] + flags,
                                 stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
            code = p.wait()
            took = time.perf_counter() - start
            if code:
                raise SystemExit('%s failed (exit code %d)' % (name, code))
            if best is None or took < best:
                best, memory = took, peak_memory(p)
        out[name] = {'seconds': round(best, 2), 'mb': round(memory)}
        line = '%-14s %7.2f s %6.0f MB' % (name, best, memory)
        if name in before:
            b = before[name]
            line += '   was %7.2f s %6.0f MB  (%+.0f%% time, %+.0f%% memory)' % (
                b['seconds'], b['mb'], (best / b['seconds'] - 1) * 100, (memory / max(b['mb'], 1) - 1) * 100)
        print(line, flush=True)
    if a.save:
        with open(a.save, 'w', newline='\n') as f:
            json.dump(out, f, indent=1)


if __name__ == '__main__':
    main()
