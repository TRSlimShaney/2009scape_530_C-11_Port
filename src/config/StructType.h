#ifndef RT4_STRUCTTYPE_H
#define RT4_STRUCTTYPE_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class Buffer;
class HashTable;
class JagString;

class StructType : public SecondaryNode {
public:
    Ref<HashTable> params;

    StructType();
    virtual ~StructType();

    int getParam(int paramId, int defaultValue);
    void decode(Ref<Buffer> buf, int opcode);
    Ref<JagString> getParam(Ref<JagString> defaultValue, int paramId);
    void decode(Ref<Buffer> buf);
};

} // namespace rt4

#endif
