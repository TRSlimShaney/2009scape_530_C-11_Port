#ifndef RT4_STRINGNODE_H
#define RT4_STRINGNODE_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class StringNode : public Node {
public:
    Text value;

    StringNode();
    explicit StringNode(Text value);
    virtual ~StringNode();
};

} // namespace rt4

#endif
