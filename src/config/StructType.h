#ifndef RT4_STRUCTTYPE_H
#define RT4_STRUCTTYPE_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class Node;
class Buffer;
template <typename T> class HashTable;

class StructType : public SecondaryNode {
public:
    Ref<HashTable<Node>> params;

    StructType();
    virtual ~StructType();

    int getParam(int paramId, int defaultValue);
    void decode(Ref<Buffer> buf, int opcode);
    Text getParam(Text defaultValue, int paramId);
    void decode(Ref<Buffer> buf);
};

} // namespace rt4

#endif
