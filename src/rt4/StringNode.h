// rt4/StringNode.java -> C++11. Hand-ported.
#ifndef RT4_STRINGNODE_H
#define RT4_STRINGNODE_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class JagString;

// client!sj
class StringNode : public Node {  // Java class
public:
    jvm::Ref<JagString> value;  // client!sj.A Lclient!na;

    StringNode();  // client!sj.<init> ()V
    explicit StringNode(jvm::Ref<JagString> value);  // client!sj.<init> (Lclient!na;)V
    virtual ~StringNode();

};

} // namespace rt4

#endif
