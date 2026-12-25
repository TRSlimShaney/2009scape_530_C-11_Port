#ifndef RT4_HARDREFERENCENODE_H
#define RT4_HARDREFERENCENODE_H

#include "jvm/jvm.h"
#include "core/ReferenceNode.h"

namespace rt4 {

class HardReferenceNode : public ReferenceNode {
public:
    Ref<jvm::JObject> referent;

    explicit HardReferenceNode(Ref<jvm::JObject> referent);
    virtual ~HardReferenceNode();

    virtual Ref<jvm::JObject> get() override;
    virtual bool isSoft() override;
};

} // namespace rt4

#endif
