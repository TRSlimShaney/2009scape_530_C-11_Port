#!/bin/sh
# Writes testdata/golden/sound530.txt from the Java client (run tools/java-oracle/build.sh first;
# testdata/cache530 must hold a 530 cache).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) conv() { cygpath -w "$1"; } ;;
  *) conv() { echo "$1"; } ;;
esac
mkdir -p testdata/golden
java -cp "$(conv "$ROOT/build-oracle/classes")" tools/java-oracle/SoundOracle.java \
    "$(conv "$ROOT/testdata/cache530")" "$(conv "$ROOT/testdata/golden/sound530.txt")" 2>&1 | grep -v '^Warning! fileondisk' || true
wc -l testdata/golden/sound530.txt
