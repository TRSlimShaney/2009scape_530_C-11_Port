#!/bin/sh
# Compiles the Java client into build-oracle/classes so oracle programs can call the real classes.
# signlink is compiled first and on its own, as the Gradle build does (its `Component` is AWT's).
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
J=java_src/rt4-client-master
OUT=build-oracle/classes
mkdir -p "$OUT"
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) SEP=';'; conv() { cygpath -w "$1"; } ;;
  *) SEP=':'; conv() { echo "$1"; } ;;
esac
CP=""
for f in "$J"/lib/*.jar; do CP="$CP$(conv "$ROOT/$f")$SEP"; done
O="$(conv "$ROOT/$OUT")"
find "$J/signlink/src" "$J/deob-annotations/src" -name '*.java' > build-oracle/signlink-sources.txt
javac -nowarn -encoding UTF-8 -d "$O" -cp "$CP" @build-oracle/signlink-sources.txt
{ find "$J/client/src/main/java" -name '*.java'; echo tools/java-oracle/shim/plugin/api/RoofVisibilityHandler.java; } > build-oracle/client-sources.txt
javac -nowarn -encoding UTF-8 -d "$O" -cp "$CP$O" @build-oracle/client-sources.txt 2>&1 | grep -v '^Note:' || true
test -f "$OUT/rt4/client.class"
echo "oracle classes: $OUT"
