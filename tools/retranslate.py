"""Fill the stubs left in hand-ported files with what java2cpp can translate now.

    python tools/retranslate.py Class [Class ...]     # or --all for every hand-ported class

Runs tools/java2cpp into a temporary tree (translating everything) and, for each function of
src/rt4/<Class>.cpp whose body is still RT4_NOT_PORTED, copies the freshly translated body when
the translator managed it. Hand-written bodies are never touched. Includes the new bodies need are
added to the file's include list. The always-generated files (src/rt4/gen, the java2cpp report and
renames.tsv) are replaced with the fresh ones.
"""
import os
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DEF = re.compile(r"^(?![\s/#])([^;\n]*?\b(\w+)::(~?\w+)\([^;\n]*\))(?: : [^{\n]*)? \{$", re.M)


def functions(src):
    """[(signature line, body start, body end)] for every function definition."""
    out = []
    for m in DEF.finditer(src):
        end = src.find("\n}\n", m.end())
        out.append((m.group(0), m.end() + 1, end + 1))
    return out


def main():
    args = sys.argv[1:]
    if not args:
        sys.exit(__doc__)
    tmp = tempfile.mkdtemp(prefix="rt4-retranslate-")
    try:
        jar = os.path.join(ROOT, "tools", "java2cpp", "lib", "javaparser-core-3.28.2.jar")
        cmd = ["java", "-Djava2cpp.reportDir=" + os.path.join(tmp, "report"),
               "-Djava2cpp.ledger=" + os.path.join(tmp, "ledger.md"),
               "-cp", jar, os.path.join("tools", "java2cpp", "Java2Cpp.java"),
               os.path.join("java_src", "rt4-client-master", "client", "src", "main", "java", "rt4"),
               os.path.join("java_src", "rt4-client-master", "signlink", "src", "main", "java", "rt4"),
               tmp, "--force", "--translate-all"]
        subprocess.run(cmd, cwd=ROOT, check=True, stdout=subprocess.DEVNULL)
        # java2cpp always rewrites these; they follow the API table and provided.txt
        for rel in (os.path.join("rt4", "gen", "JavaExternals.h"), os.path.join("rt4", "gen", "StaticInit.cpp")):
            shutil.copyfile(os.path.join(tmp, rel), os.path.join(ROOT, "src", rel))
        for name in ("report.md", "renames.tsv"):
            src = os.path.join(tmp, "report", name)
            if os.path.exists(src):
                shutil.copyfile(src, os.path.join(ROOT, "tools", "java2cpp", name))
        classes = args
        if args == ["--all"]:
            classes = [f[:-4] for f in os.listdir(os.path.join(ROOT, "src", "rt4")) if f.endswith(".cpp")]
        total = 0
        for cls in classes:
            real_path = os.path.join(ROOT, "src", "rt4", cls + ".cpp")
            gen_path = os.path.join(tmp, "rt4", cls + ".cpp")
            if not os.path.exists(real_path) or not os.path.exists(gen_path):
                continue
            real = open(real_path, encoding="utf-8").read()
            if "Hand-ported" not in real.split("\n", 1)[0]:
                continue
            gen = open(gen_path, encoding="utf-8").read()
            gen_bodies = {sig: gen[b:e] for sig, b, e in functions(gen)}
            n = 0
            for sig, b, e in reversed(functions(real)):
                if "RT4_NOT_PORTED(" not in real[b:e]:
                    continue
                g = gen_bodies.get(sig)
                if g is None or "RT4_NOT_PORTED(" in g:
                    continue
                real = real[:b] + g + real[e:]
                n += 1
            if n:
                # includes the translated bodies may need
                have = set(re.findall(r'^#include "([^"]+)"', real, re.M))
                need = [i for i in re.findall(r'^#include "([^"]+)"', gen, re.M) if i not in have]
                sys_have = set(re.findall(r'^#include <([^>]+)>', real, re.M))
                sys_need = [i for i in re.findall(r'^#include <([^>]+)>', gen, re.M) if i not in sys_have]
                if need or sys_need:
                    first = real.index("#include")
                    eol = real.index("\n", first) + 1
                    add = "".join('#include <%s>\n' % i for i in sys_need) + "".join('#include "%s"\n' % i for i in need)
                    real = real[:eol] + add + real[eol:]
                open(real_path, "w", encoding="utf-8", newline="\n").write(real)
                print("retranslate: %s: %d bodies" % (cls, n))
                total += n
        print("retranslate: %d bodies filled" % total)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    main()
