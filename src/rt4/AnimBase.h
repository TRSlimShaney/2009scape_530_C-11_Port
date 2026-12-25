#ifndef RT4_ANIMBASE_H
#define RT4_ANIMBASE_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class AnimBase : public Node {
public:
    int id{};
    int transforms{};
    JArray<JArray<int>> bones;
    JArray<int> types;
    JArray<bool> shadow;
    JArray<int> parts;

    AnimBase(int id, JArray<int8_t> bytes);
    virtual ~AnimBase();

};

} // namespace rt4

#endif
