// Stand-ins for the Java library types that the game still mentions but gets nothing from. They go as
// the code that mentions them is rewritten.
#ifndef RT4_GEN_JAVAEXTERNALS_H
#define RT4_GEN_JAVAEXTERNALS_H

#include "jvm/jvm.h"
#include "platform/jext.h"

namespace jext {

class java_awt_Image : public virtual rt4::Object {};

} // namespace jext

#endif
