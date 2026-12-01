#!/bin/sh
# Writes testdata/golden/config530.txt and tests/unit/gen/config_dump.inc from the Java client
# (run tools/java-oracle/build.sh first; testdata/cache530 must hold a 530 cache).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) conv() { cygpath -w "$1"; } ;;
  *) conv() { echo "$1"; } ;;
esac
mkdir -p testdata/golden tests/unit/gen
java -cp "$(conv "$ROOT/build-oracle/classes")" tools/java-oracle/ConfigOracle.java \
    "$(conv "$ROOT/testdata/cache530")" "$(conv "$ROOT/testdata/golden/config530.txt")" tests/unit/gen/config_dump.inc
wc -l testdata/golden/config530.txt
