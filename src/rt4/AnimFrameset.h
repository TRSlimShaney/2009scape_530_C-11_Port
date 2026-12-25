#ifndef RT4_ANIMFRAMESET_H
#define RT4_ANIMFRAMESET_H

#include "jvm/jvm.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class AnimFrame;
class Js5;

class AnimFrameset : public SecondaryNode {
public:
    jvm::JArray<jvm::Ref<AnimFrame> > frames;

    AnimFrameset(jvm::Ref<Js5> animsArchive, jvm::Ref<Js5> basesArchive, int id, bool unused);
    virtual ~AnimFrameset();

    static jvm::Ref<AnimFrameset> create(jvm::Ref<Js5> animsArchive, jvm::Ref<Js5> basesArchive, int id);
    bool isAlphaTransformed(int frame);
    bool isColorTransformed(int frame);
};

} // namespace rt4

#endif
