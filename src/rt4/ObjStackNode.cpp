#include "rt4/ObjStackNode.h"

#include "rt4/ObjStack.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

ObjStackNode::ObjStackNode(Ref<ObjStack> objStack) {
    value = objStack;
}

ObjStackNode::~ObjStackNode() {
}

} // namespace rt4
