#ifndef RT4_REFERENCENODE_H
#define RT4_REFERENCENODE_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class ReferenceNode : public SecondaryNode {  // Java abstract class
public:
    ReferenceNode();
    virtual ~ReferenceNode();

    virtual Ref<jvm::JObject> get() = 0;
    virtual bool isSoft() = 0;
};

} // namespace rt4

#endif
