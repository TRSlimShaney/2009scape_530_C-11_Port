#include "rt4/SpotAnimNode.h"

#include "rt4/SecondaryNode.h"
#include "rt4/SpotAnim.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

SpotAnimNode::SpotAnimNode(Ref<SpotAnim> spotAnim) {
    this->spotAnim = spotAnim;
}

SpotAnimNode::~SpotAnimNode() {
}

} // namespace rt4
