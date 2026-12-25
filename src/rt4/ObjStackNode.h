#ifndef RT4_OBJSTACKNODE_H
#define RT4_OBJSTACKNODE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class ObjStack;

class ObjStackNode : public SecondaryNode {
public:
    jvm::Ref<ObjStack> value;

    explicit ObjStackNode(jvm::Ref<ObjStack> objStack);
    virtual ~ObjStackNode();

};

} // namespace rt4

#endif
