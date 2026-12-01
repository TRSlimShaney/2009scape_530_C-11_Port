#!/bin/sh
# Regenerates the rt4 skeletons. Existing src/rt4 files are kept unless --force is passed.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
sh "$ROOT/tools/java2cpp/fetch-deps.sh" >/dev/null
cd "$ROOT"
exec java -cp tools/java2cpp/lib/javaparser-core-3.28.2.jar tools/java2cpp/Java2Cpp.java \
    java_src/rt4-client-master/client/src/main/java/rt4 \
    java_src/rt4-client-master/signlink/src/main/java/rt4 \
    src "$@"
