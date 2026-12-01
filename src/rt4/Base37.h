// rt4/Base37.java -> C++11. Hand-ported.
#ifndef RT4_BASE37_H
#define RT4_BASE37_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class Base37 : public jvm::JObject {  // Java class
public:
    static jvm::JArray<jbyte> DECODE_CHARS;  // client!ch.v [B

    Base37();
    virtual ~Base37();

    static jvm::Ref<JagString> decode37(jlong value);  // client!ge.a (IJ)Lclient!na;

    static void clinit();
};

} // namespace rt4

#endif
