#ifndef RT4_COMPONENTPOINTER_H
#define RT4_COMPONENTPOINTER_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class ComponentPointer : public Node {
public:
    int interfaceId{};
    int type{};
};

} // namespace rt4

#endif
