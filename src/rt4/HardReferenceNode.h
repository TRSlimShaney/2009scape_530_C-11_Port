#ifndef RT4_HARDREFERENCENODE_H
#define RT4_HARDREFERENCENODE_H

#include "jvm/jvm.h"
#include "rt4/ReferenceNode.h"

namespace rt4 {

class HardReferenceNode : public ReferenceNode {
public:
    jvm::Ref<jvm::JObject> referent;

    explicit HardReferenceNode(jvm::Ref<jvm::JObject> referent);
    virtual ~HardReferenceNode();

    virtual jvm::Ref<jvm::JObject> get() override;
    virtual bool isSoft() override;
};

} // namespace rt4

#endif
