#include "world/ObjStackNode.h"

#include "core/SecondaryNode.h"
#include "world/ObjStack.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjStackNode::ObjStackNode(Ref<ObjStack> objStack) {
    value = objStack;
}

ObjStackNode::~ObjStackNode() = default;

} // namespace rt4
