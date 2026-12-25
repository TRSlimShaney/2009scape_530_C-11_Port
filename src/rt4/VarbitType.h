#ifndef RT4_VARBITTYPE_H
#define RT4_VARBITTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class VarbitType : public jvm::JObject {
public:
    int startBit{};
    int endBit{};
    int baseVar{};

    VarbitType();
    virtual ~VarbitType();

    void decode(jvm::Ref<Buffer> buffer);
    void decode(jvm::Ref<Buffer> buffer, int opcode);
};

} // namespace rt4

#endif
