#!/bin/sh
# Writes testdata/golden/assets530.txt and tests/unit/gen/asset_dump*.inc from the Java client
# (run tools/java-oracle/build.sh first; testdata/cache530 must hold a 530 cache).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) SEP=';'; conv() { cygpath -w "$1"; } ;;
  *) SEP=':'; conv() { echo "$1"; } ;;
esac
CP="$(conv "$ROOT/build-oracle/classes")"
# the texture provider reads GlRenderer.enabled, which links JOGL classes
for f in java_src/rt4-client-master/lib/jogl-all.jar java_src/rt4-client-master/lib/gluegen-rt.jar; do CP="$CP$SEP$(conv "$ROOT/$f")"; done
mkdir -p testdata/golden tests/unit/gen
java -Xss16m -cp "$CP" tools/java-oracle/AssetOracle.java \
    "$(conv "$ROOT/testdata/cache530")" "$(conv "$ROOT/testdata/golden/assets530.txt")" tests/unit/gen 2>&1 | grep -v '^Warning! fileondisk' || true
wc -l testdata/golden/assets530.txt
