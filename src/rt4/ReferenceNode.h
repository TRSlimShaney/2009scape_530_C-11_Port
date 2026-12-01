// rt4/ReferenceNode.java -> C++11. Hand-ported.
#ifndef RT4_REFERENCENODE_H
#define RT4_REFERENCENODE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

// client!gf
class ReferenceNode : public SecondaryNode {  // Java abstract class
public:
    ReferenceNode();  // client!gf.<init> ()V
    virtual ~ReferenceNode();

    virtual jvm::Ref<jvm::JObject> get() = 0;  // client!gf.a (Z)Ljava/lang/Object;
    virtual jboolean isSoft() = 0;  // client!gf.e (I)Z
};

} // namespace rt4

#endif
