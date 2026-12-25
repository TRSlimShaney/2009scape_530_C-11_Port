#ifndef RT4_BASE37_H
#define RT4_BASE37_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class Base37 : public jvm::JObject {
public:
    static jvm::JArray<int8_t> DECODE_CHARS;

    Base37();
    virtual ~Base37();

    static jvm::Ref<JagString> decode37(int64_t value);

    static void clinit();
};

} // namespace rt4

#endif
