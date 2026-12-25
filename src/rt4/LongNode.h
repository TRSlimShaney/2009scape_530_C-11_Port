#ifndef RT4_LONGNODE_H
#define RT4_LONGNODE_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class LongNode : public Node {
public:
    int64_t value{};

    explicit LongNode(int64_t value);
    virtual ~LongNode();

};

} // namespace rt4

#endif
