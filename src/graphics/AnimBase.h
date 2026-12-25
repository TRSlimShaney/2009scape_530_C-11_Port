#ifndef RT4_ANIMBASE_H
#define RT4_ANIMBASE_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class AnimBase : public Node {
public:
    int id{};
    int transforms{};
    Array<Array<int>> bones;
    Array<int> types;
    Array<bool> shadow;
    Array<int> parts;

    AnimBase(int id, Array<int8_t> bytes);
};

} // namespace rt4

#endif
