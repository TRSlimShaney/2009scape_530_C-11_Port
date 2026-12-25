#ifndef RT4_INVTYPE_H
#define RT4_INVTYPE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class Buffer;

class InvType : public SecondaryNode {
public:
    int size = 0;

    InvType();
    virtual ~InvType();

    void decode(jvm::Ref<Buffer> buffer);
    void decode(jvm::Ref<Buffer> buffer, int opcode);
};

} // namespace rt4

#endif
