#include "world/ProjAnimNode.h"

#include "core/SecondaryNode.h"
#include "world/ProjAnim.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ProjAnimNode::ProjAnimNode(Ref<ProjAnim> value) {
    this->value = value;
}

ProjAnimNode::~ProjAnimNode() = default;

} // namespace rt4
