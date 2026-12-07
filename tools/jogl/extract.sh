#!/bin/sh
# Rebuilds tools/jogl/gl2-methods.txt and gl2-constants.txt from the Java client (run
# tools/java-oracle/build.sh first), then runs gen_jogl.py.
#   gl2-methods.txt:   every com.jogamp.opengl.GL2 method the client's bytecode calls, as name:descriptor
#   gl2-constants.txt: every GL2.GL_* / GL2GL3.GL_* constant its source names, with JOGL's value
# Needs javap (a JDK); set JAVAP if it is not on PATH.
set -e
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
cd "$ROOT"
JAVAP="${JAVAP:-javap}"
SRC=java_src/rt4-client-master/client/src/main/java/rt4
LIB=java_src/rt4-client-master/lib
case "$(uname -s)" in
  MINGW*|MSYS*|CYGWIN*) SEP=';' ;;
  *) SEP=':' ;;
esac
(cd build-oracle/classes && "$JAVAP" -c -p rt4/*.class) \
  | grep -oE "InterfaceMethod com/jogamp/opengl/GL2\.[A-Za-z0-9_]+:\([^ ]*" \
  | sed 's|^InterfaceMethod com/jogamp/opengl/GL2\.||' | sort -u > tools/jogl/gl2-methods.txt
grep -ohE "\b(GL2GL3|GL2)\.GL_[A-Z0-9_]+" "$SRC"/*.java | sort -u > build-oracle/gl-consts.txt
java -cp "$LIB/jogl-all.jar$SEP$LIB/gluegen-rt.jar" tools/jogl/GlConsts.java build-oracle/gl-consts.txt \
  | awk '{print $1, $2, $4}' > tools/jogl/gl2-constants.txt
python tools/jogl/gen_jogl.py
