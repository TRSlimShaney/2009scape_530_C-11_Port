// rt4/HardReferenceNode.java -> C++11. Hand-ported.
#ifndef RT4_HARDREFERENCENODE_H
#define RT4_HARDREFERENCENODE_H

#include "jvm/jvm.h"
#include "rt4/ReferenceNode.h"

namespace rt4 {

// client!he
class HardReferenceNode : public ReferenceNode {  // Java class
public:
    jvm::Ref<jvm::JObject> referent;  // client!he.X Ljava/lang/Object;

    explicit HardReferenceNode(jvm::Ref<jvm::JObject> referent);  // client!he.<init> (Ljava/lang/Object;)V
    virtual ~HardReferenceNode();

    virtual jvm::Ref<jvm::JObject> get() override;  // client!he.a (Z)Ljava/lang/Object;
    virtual jboolean isSoft() override;  // client!he.e (I)Z
};

} // namespace rt4

#endif
