#ifndef RT4_SOFTREFERENCENODEFACTORY_H
#define RT4_SOFTREFERENCENODEFACTORY_H

#include "jvm/jvm.h"
#include "rt4/ReferenceNodeFactory.h"

namespace rt4 {

class ReferenceNode;

class SoftReferenceNodeFactory : public ReferenceNodeFactory {
public:
    SoftReferenceNodeFactory();
    virtual ~SoftReferenceNodeFactory();

    virtual jvm::Ref<ReferenceNode> create(jvm::Ref<ReferenceNode> node) override;
};

} // namespace rt4

#endif
