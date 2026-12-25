#ifndef RT4_LONGNODE_H
#define RT4_LONGNODE_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class LongNode : public Node {
public:
    int64_t value{};

    explicit LongNode(int64_t value);
};

} // namespace rt4

#endif
