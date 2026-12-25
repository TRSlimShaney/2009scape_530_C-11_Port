#ifndef RT4_BYTEARRAYNODESECONDARY_H
#define RT4_BYTEARRAYNODESECONDARY_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class ByteArrayNodeSecondary : public SecondaryNode {
public:
    JArray<int8_t> value;

    explicit ByteArrayNodeSecondary(JArray<int8_t> value);
    virtual ~ByteArrayNodeSecondary();

};

} // namespace rt4

#endif
