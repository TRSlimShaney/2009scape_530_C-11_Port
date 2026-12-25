#ifndef RT4_PROJANIMNODE_H
#define RT4_PROJANIMNODE_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class ProjAnim;

class ProjAnimNode : public SecondaryNode {
public:
    Ref<ProjAnim> value;

    explicit ProjAnimNode(Ref<ProjAnim> value);
    virtual ~ProjAnimNode();
};

} // namespace rt4

#endif
