#include "core/LongNode.h"

#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

LongNode::LongNode(int64_t value) {
    this->value = value;
}

} // namespace rt4
