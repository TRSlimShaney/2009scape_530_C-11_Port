#include "rt4/ProjAnimNode.h"

#include "rt4/ProjAnim.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

ProjAnimNode::ProjAnimNode(Ref<ProjAnim> value) {
    this->value = value;
}

ProjAnimNode::~ProjAnimNode() {
}

} // namespace rt4
