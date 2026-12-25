#ifndef RT4_SOFTREFERENCENODE_H
#define RT4_SOFTREFERENCENODE_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/ReferenceNode.h"

namespace rt4 {

class SoftReferenceNode : public ReferenceNode {
public:
    jvm::Ref<jvm::JObject> reference;  // held strongly: the LRU caps bound memory (PORTING_PLAN 4.3)

    explicit SoftReferenceNode(jvm::Ref<jvm::JObject> referent);
    virtual ~SoftReferenceNode();

    virtual jvm::Ref<jvm::JObject> get() override;
    virtual bool isSoft() override;
};

} // namespace rt4

#endif
