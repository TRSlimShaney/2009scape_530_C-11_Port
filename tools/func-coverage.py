#!/usr/bin/env python3
"""Merge function-coverage files into a ran/total count per class.

Build with -DRT4_FUNC_COVERAGE=ON (src/jvm/FuncCoverage.cpp), then:
  1. RT4_FUNC_COVERAGE=<all.txt> SDL_VIDEODRIVER=none build-cov/rt4    (lists every rt4:: function
     in the client; it exits at once without a video driver)
  2. RT4_FUNC_COVERAGE=<suite.txt> ctest                                (in build-cov)
  3. python tools/func-coverage.py <all.txt> <suite.txt> [--update PORTING_STATUS.md] [--missing Class]

Functions are counted by name (overloads count once); the class is the name after "rt4::".
Totals come from every file's "all" lines, runs from every file's "hit" lines. --update writes
"N/M fn" into the empty Tested cells of PORTING_STATUS.md for classes with at least one function
run (cells that already hold a note are left alone). --missing lists the functions of a class
that no test ran.
"""
import collections
import sys


def cls(name):
    parts = name.split('::')
    return parts[1] if len(parts) > 2 else None


def main():
    args = sys.argv[1:]
    update = missing = None
    if '--update' in args:
        i = args.index('--update')
        update = args[i + 1]
        del args[i:i + 2]
    if '--missing' in args:
        i = args.index('--missing')
        missing = args[i + 1]
        del args[i:i + 2]
    if not args:
        sys.exit(__doc__)
    hit, all_ = set(), set()
    for path in args:
        with open(path, encoding='utf-8', errors='replace') as f:
            for line in f:
                kind, _, name = line.rstrip('\n').partition(' ')
                (hit if kind == 'hit' else all_).add(name)
    all_ |= hit
    total, ran = collections.Counter(), collections.Counter()
    for n in all_:
        c = cls(n)
        if c:
            total[c] += 1
            if n in hit:
                ran[c] += 1
    if missing:
        for n in sorted(all_ - hit):
            if cls(n) == missing:
                print(n)
        return
    if update:
        with open(update, encoding='utf-8', newline='') as f:
            lines = f.read().split('\n')
        changed = 0
        for i, line in enumerate(lines):
            cells = line.split('|')
            if len(cells) < 8 or not line.startswith('| '):
                continue
            c = cells[1].strip()
            if c in total and ran[c] and not cells[5].strip():
                cells[5] = ' %d/%d fn ' % (ran[c], total[c])
                lines[i] = '|'.join(cells)
                changed += 1
        with open(update, 'w', encoding='utf-8', newline='') as f:
            f.write('\n'.join(lines))
        print('updated %d rows' % changed)
        return
    for c in sorted(total, key=lambda c: (ran[c] / total[c], c)):
        print('%-32s %4d/%-4d %3d%%' % (c, ran[c], total[c], 100 * ran[c] // total[c]))
    print('all: %d/%d functions in %d classes' % (sum(ran.values()), sum(total.values()), len(total)))


if __name__ == '__main__':
    main()
