#include "world/SpotAnimNode.h"

#include "core/SecondaryNode.h"
#include "world/SpotAnim.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

SpotAnimNode::SpotAnimNode(Ref<SpotAnim> spotAnim) {
    this->spotAnim = spotAnim;
}

SpotAnimNode::~SpotAnimNode() = default;

} // namespace rt4
