#ifndef RT4_ANIMFRAME_H
#define RT4_ANIMFRAME_H

#include "jvm/jvm.h"

namespace rt4 {

class AnimBase;

class AnimFrame : public Object {
public:
    static Array<int16_t> tempIndices;
    static Array<int16_t> tempX;
    static Array<int16_t> tempY;
    static Array<int16_t> tempZ;
    static Array<int8_t> tempFlags;
    static Array<int16_t> tempPrevOriginIndices;
    Ref<AnimBase> base;
    int length = -1;
    bool transformsAlpha = false;
    bool transformsColor = false;
    Array<int16_t> indices;
    Array<int16_t> x;
    Array<int16_t> y;
    Array<int16_t> z;
    Array<int16_t> prevOriginIndices;
    Array<int8_t> flags;

    AnimFrame(Array<int8_t> bytes, Ref<AnimBase> base);
    virtual ~AnimFrame();
};

} // namespace rt4

#endif
