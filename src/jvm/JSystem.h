// java.lang.System clocks and exit.
#ifndef RT4_JVM_JSYSTEM_H
#define RT4_JVM_JSYSTEM_H

#include <cstdlib>
#include "jtypes.h"

namespace jvm {

jlong currentTimeMillis();  // wall clock, ms since the Unix epoch
jlong nanoTime();           // monotonic, arbitrary origin

// System.exit(status). Java runs shutdown hooks; the client registers none.
inline void systemExit(jint status) { std::exit(status); }

} // namespace jvm

#endif
