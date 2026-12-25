#ifndef RT4_PROJANIMNODE_H
#define RT4_PROJANIMNODE_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class ProjAnim;

class ProjAnimNode : public SecondaryNode {
public:
    jvm::Ref<ProjAnim> value;

    explicit ProjAnimNode(jvm::Ref<ProjAnim> value);
    virtual ~ProjAnimNode();

};

} // namespace rt4

#endif
