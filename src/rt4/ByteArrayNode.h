// rt4/ByteArrayNode.java -> C++11. Hand-ported.
#ifndef RT4_BYTEARRAYNODE_H
#define RT4_BYTEARRAYNODE_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

// client!ea
class ByteArrayNode : public Node {  // Java class
public:
    jvm::JArray<jbyte> value;  // client!ea.t [B

    explicit ByteArrayNode(jvm::JArray<jbyte> value);  // client!ea.<init> ([B)V
    virtual ~ByteArrayNode();

};

} // namespace rt4

#endif
