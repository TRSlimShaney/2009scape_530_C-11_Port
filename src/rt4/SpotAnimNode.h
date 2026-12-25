#ifndef RT4_SPOTANIMNODE_H
#define RT4_SPOTANIMNODE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class SpotAnim;

class SpotAnimNode : public SecondaryNode {
public:
    jvm::Ref<SpotAnim> spotAnim;

    explicit SpotAnimNode(jvm::Ref<SpotAnim> spotAnim);
    virtual ~SpotAnimNode();

};

} // namespace rt4

#endif
