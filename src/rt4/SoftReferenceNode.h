// rt4/SoftReferenceNode.java -> C++11. Hand-ported.
#ifndef RT4_SOFTREFERENCENODE_H
#define RT4_SOFTREFERENCENODE_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/ReferenceNode.h"

namespace rt4 {

// client!qd
class SoftReferenceNode : public ReferenceNode {  // Java class
public:
    jvm::Ref<jvm::JObject> reference;  // client!qd.U Ljava/lang/ref/SoftReference; held strongly: the LRU caps bound memory (PORTING_PLAN 4.3)

    explicit SoftReferenceNode(jvm::Ref<jvm::JObject> referent);  // client!qd.<init> (Ljava/lang/Object;)V
    virtual ~SoftReferenceNode();

    virtual jvm::Ref<jvm::JObject> get() override;  // client!qd.a (Z)Ljava/lang/Object;
    virtual jboolean isSoft() override;  // client!qd.e (I)Z
};

} // namespace rt4

#endif
