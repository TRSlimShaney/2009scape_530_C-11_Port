#ifndef RT4_BYTEARRAYNODE_H
#define RT4_BYTEARRAYNODE_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class ByteArrayNode : public Node {
public:
    jvm::JArray<int8_t> value;

    explicit ByteArrayNode(jvm::JArray<int8_t> value);
    virtual ~ByteArrayNode();

};

} // namespace rt4

#endif
