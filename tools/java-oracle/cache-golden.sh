#!/bin/sh
# Writes testdata/golden/cache530.txt from the Java client (run tools/java-oracle/build.sh first).
# testdata/ is git-ignored: put a copy of a 530 cache in testdata/cache530.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) conv() { cygpath -w "$1"; } ;;
  *) conv() { echo "$1"; } ;;
esac
mkdir -p testdata/golden
java -cp "$(conv "$ROOT/build-oracle/classes")" tools/java-oracle/CacheOracle.java \
    "$(conv "$ROOT/testdata/cache530")" "$(conv "$ROOT/testdata/golden/cache530.txt")" >/dev/null 2>&1
wc -l testdata/golden/cache530.txt
