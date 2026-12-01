// rt4/ReferenceNodeFactory.java -> C++11. Hand-ported.
#ifndef RT4_REFERENCENODEFACTORY_H
#define RT4_REFERENCENODEFACTORY_H

#include "jvm/jvm.h"

namespace rt4 {

class ReferenceNode;

// client!q
class ReferenceNodeFactory : public jvm::JObject {  // Java abstract class
public:
    static jvm::Ref<ReferenceNodeFactory> SOFT_REFERENCE_NODE_FACTORY;  // client!uh.ab Lclient!q;

    ReferenceNodeFactory();
    virtual ~ReferenceNodeFactory();

    static jvm::Ref<ReferenceNodeFactory> createSoftReferenceNodeFactory();  // client!dh.b (I)Lclient!q;
    virtual jvm::Ref<ReferenceNode> create(jvm::Ref<ReferenceNode> node) = 0;  // client!q.a (Lclient!gf;I)Lclient!gf;

    static void clinit();
};

} // namespace rt4

#endif
