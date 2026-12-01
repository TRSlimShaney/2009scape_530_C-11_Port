// rt4/SoftReferenceNodeFactory.java -> C++11. Hand-ported.
#ifndef RT4_SOFTREFERENCENODEFACTORY_H
#define RT4_SOFTREFERENCENODEFACTORY_H

#include "jvm/jvm.h"
#include "rt4/ReferenceNodeFactory.h"

namespace rt4 {

class ReferenceNode;

// client!db
class SoftReferenceNodeFactory : public ReferenceNodeFactory {  // Java class
public:
    SoftReferenceNodeFactory();
    virtual ~SoftReferenceNodeFactory();

    virtual jvm::Ref<ReferenceNode> create(jvm::Ref<ReferenceNode> node) override;  // client!db.a (Lclient!gf;I)Lclient!gf;
};

} // namespace rt4

#endif
