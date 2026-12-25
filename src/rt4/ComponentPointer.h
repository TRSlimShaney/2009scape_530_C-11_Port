#ifndef RT4_COMPONENTPOINTER_H
#define RT4_COMPONENTPOINTER_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class ComponentPointer : public Node {
public:
    int interfaceId{};
    int type{};

    ComponentPointer();
    virtual ~ComponentPointer();

};

} // namespace rt4

#endif
