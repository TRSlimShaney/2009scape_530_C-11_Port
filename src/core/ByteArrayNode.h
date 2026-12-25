#ifndef RT4_BYTEARRAYNODE_H
#define RT4_BYTEARRAYNODE_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class ByteArrayNode : public Node {
public:
    JArray<int8_t> value;

    explicit ByteArrayNode(JArray<int8_t> value);
};

} // namespace rt4

#endif
