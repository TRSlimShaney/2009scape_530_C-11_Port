#!/bin/sh
# Writes testdata/golden/mapfont.txt, the world map's fonts, from the Java client (run
# tools/java-oracle/build.sh first). Valid only for this machine's fonts and JDK.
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
java -cp "$CP" tools/java-oracle/FontOracle.java "$(conv "$ROOT/testdata/golden/mapfont.txt")"
grep '^font' testdata/golden/mapfont.txt
