#!/bin/sh
# Writes testdata/golden/interfaces530.txt (SD) and interfaces530-hd.txt (HD: valid only for this machine's GL
# driver) from the Java client (run tools/java-oracle/build.sh first; testdata/cache530 must hold a
# 530 cache). With an argument, also writes each view as a PPM there.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) SEP=';'; conv() { cygpath -w "$1"; } ;;
  *) SEP=':'; conv() { echo "$1"; } ;;
esac
CP="$(conv "$ROOT/build-oracle/classes")"
for f in java_src/rt4-client-master/lib/jogl-all.jar java_src/rt4-client-master/lib/gluegen-rt.jar; do CP="$CP$SEP$(conv "$ROOT/$f")"; done
mkdir -p testdata/golden
IMG=""
if [ -n "$1" ]; then mkdir -p "$1"; IMG="$(conv "$1")"; fi
for mode in sd hd; do
  OUT=interfaces530.txt; FLAG=""
  if [ "$mode" = hd ]; then OUT=interfaces530-hd.txt; FLAG=--hd; fi
  java -Xss16m --add-opens java.base/java.lang=ALL-UNNAMED -cp "$CP" tools/java-oracle/InterfaceOracle.java \
      "$(conv "$ROOT/testdata/cache530")" "$(conv "$ROOT/testdata/golden/$OUT")" $FLAG $IMG 2>&1 | grep -v '^Warning! fileondisk' || true
  cat "testdata/golden/$OUT"
done
