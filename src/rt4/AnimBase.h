#ifndef RT4_ANIMBASE_H
#define RT4_ANIMBASE_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class AnimBase : public Node {
public:
    int id{};
    int transforms{};
    jvm::JArray<jvm::JArray<int> > bones;
    jvm::JArray<int> types;
    jvm::JArray<bool> shadow;
    jvm::JArray<int> parts;

    AnimBase(int id, jvm::JArray<int8_t> bytes);
    virtual ~AnimBase();

};

} // namespace rt4

#endif
