#ifndef RT4_STRINGNODE_H
#define RT4_STRINGNODE_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class JagString;

class StringNode : public Node {
public:
    Ref<JagString> value;

    StringNode();
    explicit StringNode(Ref<JagString> value);
    virtual ~StringNode();

};

} // namespace rt4

#endif
