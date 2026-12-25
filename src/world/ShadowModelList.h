#ifndef RT4_SHADOWMODELLIST_H
#define RT4_SHADOWMODELLIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Model;
class SeqType;

class ShadowModelList {
public:
    static ObjectCache<Ref<Model>> SHADOWS;

    static void clean();
    static void removeOld();
    static Ref<Model> getOrCreateShadow(int innerAlpha, bool adjustForAngle, Ref<SeqType> seq, int fineX, int innerColor, int fineZ, int outerColor, int radius, Ref<Model> model, int angle, int frame, int centerHeight, int outerAlpha);
    static void clear();
};

} // namespace rt4

#endif
