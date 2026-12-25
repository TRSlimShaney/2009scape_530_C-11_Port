#ifndef RT4_ANIMFRAME_H
#define RT4_ANIMFRAME_H

#include "jvm/jvm.h"

namespace rt4 {

class AnimBase;

class AnimFrame : public jvm::JObject {
public:
    static JArray<int16_t> tempIndices;
    static JArray<int16_t> tempX;
    static JArray<int16_t> tempY;
    static JArray<int16_t> tempZ;
    static JArray<int8_t> tempFlags;
    static JArray<int16_t> tempPrevOriginIndices;
    Ref<AnimBase> base;
    int length = -1;
    bool transformsAlpha = false;
    bool transformsColor = false;
    JArray<int16_t> indices;
    JArray<int16_t> x;
    JArray<int16_t> y;
    JArray<int16_t> z;
    JArray<int16_t> prevOriginIndices;
    JArray<int8_t> flags;

    AnimFrame(JArray<int8_t> bytes, Ref<AnimBase> base);
    virtual ~AnimFrame();

    static void clinit();
};

} // namespace rt4

#endif
