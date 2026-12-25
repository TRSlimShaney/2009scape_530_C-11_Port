#ifndef RT4_ANIMFRAME_H
#define RT4_ANIMFRAME_H

#include "jvm/jvm.h"

namespace rt4 {

class AnimBase;

class AnimFrame : public jvm::JObject {
public:
    static jvm::JArray<int16_t> tempIndices;
    static jvm::JArray<int16_t> tempX;
    static jvm::JArray<int16_t> tempY;
    static jvm::JArray<int16_t> tempZ;
    static jvm::JArray<int8_t> tempFlags;
    static jvm::JArray<int16_t> tempPrevOriginIndices;
    jvm::Ref<AnimBase> base;
    int length = -1;
    bool transformsAlpha = false;
    bool transformsColor = false;
    jvm::JArray<int16_t> indices;
    jvm::JArray<int16_t> x;
    jvm::JArray<int16_t> y;
    jvm::JArray<int16_t> z;
    jvm::JArray<int16_t> prevOriginIndices;
    jvm::JArray<int8_t> flags;

    AnimFrame(jvm::JArray<int8_t> bytes, jvm::Ref<AnimBase> base);
    virtual ~AnimFrame();

    static void clinit();
};

} // namespace rt4

#endif
