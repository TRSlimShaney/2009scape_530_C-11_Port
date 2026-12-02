"""Replace generated stub bodies in a src/rt4/*.cpp file with hand-ported ones.

    python tools/port.py src/rt4/Node.cpp bodies.txt [--allow-stubs]
    python tools/port.py bodies.txt [--allow-stubs]     (sections start with `FILE <path>`)

bodies.txt holds blocks introduced by a line `@@ <Class::method(params)>`, written exactly as the
definition line in the .cpp (without the return type and the trailing ` {`). Everything up to the
next `@@` line is the new body, indented as it should appear. A block may instead start with
`@@ init <Class::Class(params)>` to set a constructor's mem-initializer list: its single line is
the text after the colon.

The tool marks the file as hand-ported (first line) and fails if a signature is not found.
Unless --allow-stubs is given it also fails if any RT4_NOT_PORTED is left in the file.
"""
import re
import sys


def parse_blocks(text):
    blocks = []
    cur = None
    for line in text.split("\n"):
        if line.startswith("@@ "):
            cur = [line[3:].strip(), []]
            blocks.append(cur)
        elif cur is not None:
            cur[1].append(line)
    out = []
    for key, lines in blocks:
        while lines and not lines[-1].strip():
            lines.pop()
        out.append((key, "\n".join(lines)))
    return out


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    allow_stubs = "--allow-stubs" in sys.argv
    if len(args) == 1:
        # one file with sections introduced by `FILE <path>`
        text = open(args[0], encoding="utf-8").read()
        parts = re.split(r"^FILE (.+)$", text, flags=re.M)
        for i in range(1, len(parts), 2):
            port_file(parts[i].strip(), parts[i + 1], allow_stubs)
    else:
        port_file(args[0], open(args[1], encoding="utf-8").read(), allow_stubs)


def port_file(cpp_path, bodies_text, allow_stubs):
    src = open(cpp_path, encoding="utf-8").read()
    bodies = parse_blocks(bodies_text)

    for key, body in bodies:
        if key.startswith("init "):
            sig = key[5:]
            pat = re.compile(r"^(" + re.escape(sig) + r")(?: : [^\n{]*)? \{$", re.M)
            m = pat.search(src)
            if not m:
                sys.exit("port.py: constructor not found: " + sig)
            src = src[:m.start()] + m.group(1) + " : " + body.strip() + " {" + src[m.end():]
            continue
        # definition line: "<ret> <sig> {" or "<sig> {" (constructors), possibly with an init list
        pat = re.compile(r"^((?:[^\n]* )?" + re.escape(key) + r"(?: : [^\n{]*)?) \{\n", re.M)
        m = pat.search(src)
        if not m:
            sys.exit("port.py: definition not found: " + key)
        end = src.find("\n}\n", m.end() - 1)
        if end < 0:
            sys.exit("port.py: no closing brace for " + key)
        new_body = body + "\n" if body.strip() else ""
        src = src[:m.end()] + new_body + src[end + 1:]

    lines = src.split("\n", 1)
    lines[0] = re.sub(r"(Generated|Translated) by tools/java2cpp;.*$", "Hand-ported.", lines[0])
    # the header must stop being regenerated too, or it could drift from the hand-ported source
    h_path = cpp_path[:-4] + ".h"
    try:
        h = open(h_path, encoding="utf-8").read()
        first, _, rest = h.partition("\n")
        first2 = re.sub(r"(Generated|Translated) by tools/java2cpp;.*$", "Hand-ported.", first)
        if first2 != first:
            open(h_path, "w", encoding="utf-8", newline="\n").write(first2 + "\n" + rest)
    except OSError:
        pass
    src = "\n".join(lines)
    open(cpp_path, "w", encoding="utf-8", newline="\n").write(src)

    left = [l for l in src.split("\n") if "RT4_NOT_PORTED(" in l]
    if left and not allow_stubs:
        sys.exit("port.py: stubs left in %s:\n  %s" % (cpp_path, "\n  ".join(x.strip() for x in left)))
    print("port.py: %s: %d bodies, %d stubs left" % (cpp_path, len(bodies), len(left)))


if __name__ == "__main__":
    main()
