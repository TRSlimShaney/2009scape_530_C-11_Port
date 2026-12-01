#!/bin/sh
# Downloads JavaParser into tools/java2cpp/lib and checks its pinned SHA-256.
set -e
V=3.28.2
SHA256=b5499a3b1c40b16c0671fabe478c9aafeab38160c6fde74a6c13f42d86716ecd
DIR="$(cd "$(dirname "$0")" && pwd)/lib"
JAR="$DIR/javaparser-core-$V.jar"
mkdir -p "$DIR"
[ -f "$JAR" ] || curl -sSfL -o "$JAR" "https://repo1.maven.org/maven2/com/github/javaparser/javaparser-core/$V/javaparser-core-$V.jar"
echo "$SHA256  $JAR" | sha256sum -c -
