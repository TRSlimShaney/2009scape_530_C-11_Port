#include "rt4/SpotAnimNode.h"

#include "rt4/SecondaryNode.h"
#include "rt4/SpotAnim.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SpotAnimNode::SpotAnimNode(jvm::Ref<SpotAnim> spotAnim) {
    this->spotAnim = spotAnim;
}

SpotAnimNode::~SpotAnimNode() {
}

} // namespace rt4
