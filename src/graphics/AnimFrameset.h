#ifndef RT4_ANIMFRAMESET_H
#define RT4_ANIMFRAMESET_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class AnimFrame;
class Js5;

class AnimFrameset : public SecondaryNode {
public:
    JArray<Ref<AnimFrame>> frames;

    AnimFrameset(Ref<Js5> animsArchive, Ref<Js5> basesArchive, int id, bool unused);
    virtual ~AnimFrameset();

    static Ref<AnimFrameset> create(Ref<Js5> animsArchive, Ref<Js5> basesArchive, int id);
    bool isAlphaTransformed(int frame);
    bool isColorTransformed(int frame);
};

} // namespace rt4

#endif
