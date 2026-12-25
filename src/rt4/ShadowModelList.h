#ifndef RT4_SHADOWMODELLIST_H
#define RT4_SHADOWMODELLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Model;
class SeqType;
class SoftLruHashTable;

class ShadowModelList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> SHADOWS;

    ShadowModelList();
    virtual ~ShadowModelList();

    static void clean();
    static void removeSoft();
    static jvm::Ref<Model> getOrCreateShadow(int innerAlpha, bool adjustForAngle, jvm::Ref<SeqType> seq, int fineX, int innerColor, int fineZ, int outerColor, int radius, jvm::Ref<Model> model, int angle, int frame, int centerHeight, int outerAlpha);
    static void clear();

    static void clinit();
};

} // namespace rt4

#endif
