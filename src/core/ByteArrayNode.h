#ifndef RT4_BYTEARRAYNODE_H
#define RT4_BYTEARRAYNODE_H

#include <cstdint>

#include "core/Array.h"
#include "core/SecondaryNode.h"

namespace rt4 {

// Bytes, for a list or a table.
class ByteArrayNode : public SecondaryNode {
public:
    explicit ByteArrayNode(const Array<int8_t>& value) : value(value) {}

    const Array<int8_t> value;
};

} // namespace rt4

#endif
