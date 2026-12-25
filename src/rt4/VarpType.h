#ifndef RT4_VARPTYPE_H
#define RT4_VARPTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;

class VarpType : public jvm::JObject {
public:
    int clientCode = 0;

    VarpType();
    virtual ~VarpType();

    void decode(Ref<Buffer> buffer);
    void decode(Ref<Buffer> buffer, int opcode);
};

} // namespace rt4

#endif
