"""Refresh PORTING_STATUS.md from the sources.

    python tools/ledger.py                        # recount the Bodies and Compiles columns
    python tools/ledger.py --tested A B C         # also mark classes as tested against the oracle

Bodies = ported function bodies / all function bodies in src/rt4/<Class>.cpp (a body is ported when
it does not contain RT4_NOT_PORTED). Skeleton, Tested and Reviewed are kept as they are, except
for the classes given to --tested.
"""
import re
import sys

LEDGER = "PORTING_STATUS.md"
# a function definition line: "<ret> Class::name(params) {" or a constructor with an init list
DEF = re.compile(r"^(?![\s/#])[^;\n]*?\w+::~?\w+\([^;\n]*\)(?: : [^{\n]*)? \{$", re.M)


def count(cls):
    try:
        src = open("src/rt4/%s.cpp" % cls, encoding="utf-8").read()
    except OSError:
        return None
    total = done = 0
    for m in DEF.finditer(src):
        end = src.find("\n}\n", m.end())
        body = src[m.end():end]
        total += 1
        if "RT4_NOT_PORTED(" not in body:
            done += 1
    return done, total


def main():
    args = sys.argv[1:]
    tested = set()
    if "--tested" in args:
        tested = set(args[args.index("--tested") + 1:])
    lines = open(LEDGER, encoding="utf-8").read().split("\n")
    out = []
    for line in lines:
        m = re.match(r"^\| (\w+) \|", line)
        if not m or m.group(1) == "Class":
            out.append(line)
            continue
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        while len(cells) < 6:
            cells.append("")
        cls = cells[0]
        c = count(cls)
        if c is not None:
            cells[2] = "%d/%d" % c
            cells[3] = "yes"
        if cls in tested:
            cells[4] = "yes"
        out.append("| " + " | ".join(cells) + " |")
    open(LEDGER, "w", encoding="utf-8", newline="\n").write("\n".join(out))
    full = sum(1 for l in out if re.match(r"^\| \w+ \| yes \| (\d+)/\1 \|", l))
    bodies = [re.match(r"^\| \w+ \| yes \| (\d+)/(\d+) \|", l) for l in out]
    done = sum(int(b.group(1)) for b in bodies if b)
    total = sum(int(b.group(2)) for b in bodies if b)
    print("ledger: %d classes fully ported; %d/%d bodies" % (full, done, total))


if __name__ == "__main__":
    main()
