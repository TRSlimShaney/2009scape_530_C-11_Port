#ifndef RT4_SOFTREFERENCENODEFACTORY_H
#define RT4_SOFTREFERENCENODEFACTORY_H

#include "jvm/jvm.h"
#include "core/ReferenceNodeFactory.h"

namespace rt4 {

class ReferenceNode;

class SoftReferenceNodeFactory : public ReferenceNodeFactory {
public:
    virtual Ref<ReferenceNode> create(Ref<ReferenceNode> node) override;
};

} // namespace rt4

#endif
