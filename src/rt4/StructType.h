#ifndef RT4_STRUCTTYPE_H
#define RT4_STRUCTTYPE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class Buffer;
class HashTable;
class JagString;

class StructType : public SecondaryNode {
public:
    jvm::Ref<HashTable> params;

    StructType();
    virtual ~StructType();

    int getParam(int paramId, int defaultValue);
    void decode(jvm::Ref<Buffer> buf, int opcode);
    jvm::Ref<JagString> getParam(jvm::Ref<JagString> defaultValue, int paramId);
    void decode(jvm::Ref<Buffer> buf);
};

} // namespace rt4

#endif
