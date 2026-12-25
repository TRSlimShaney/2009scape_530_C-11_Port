#ifndef RT4_REFERENCENODEFACTORY_H
#define RT4_REFERENCENODEFACTORY_H

#include "jvm/jvm.h"

namespace rt4 {

class ReferenceNode;

class ReferenceNodeFactory : public jvm::JObject {  // Java abstract class
public:
    static Ref<ReferenceNodeFactory> SOFT_REFERENCE_NODE_FACTORY;

    ReferenceNodeFactory();
    virtual ~ReferenceNodeFactory();

    static Ref<ReferenceNodeFactory> createSoftReferenceNodeFactory();
    virtual Ref<ReferenceNode> create(Ref<ReferenceNode> node) = 0;

    static void clinit();
};

} // namespace rt4

#endif
