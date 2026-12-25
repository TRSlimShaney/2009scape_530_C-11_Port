#include "rt4/AnimFrame.h"

#include "rt4/AnimBase.h"
#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int16_t> AnimFrame::tempIndices;
jvm::JArray<int16_t> AnimFrame::tempX;
jvm::JArray<int16_t> AnimFrame::tempY;
jvm::JArray<int16_t> AnimFrame::tempZ;
jvm::JArray<int8_t> AnimFrame::tempFlags;
jvm::JArray<int16_t> AnimFrame::tempPrevOriginIndices;

AnimFrame::AnimFrame(jvm::JArray<int8_t> bytes, jvm::Ref<AnimBase> base) {
    this->base = base;
    jvm::Ref<Buffer> headerBuffer = jvm::jnew<Buffer>(bytes);
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(bytes);
    headerBuffer->offset = 2;
    int headerLen = headerBuffer->g1();
    int len = 0;
    int prevOriginIndex = -1;
    int prevUsedOriginIndex = -1;
    buffer->offset = headerBuffer->offset + headerLen;
    int i = 0;
    for (i = 0; i < headerLen; i++) {
        int type = this->base->types[i];
        if (type == 0) {
            prevOriginIndex = i;
        }
        int attributes = headerBuffer->g1();
        if (attributes > 0) {
            if (type == 0) {
                prevUsedOriginIndex = i;
            }
            tempIndices[len] = (int16_t)i;
            int16_t defaultValue = (int16_t)0;
            if (type == 3) {
                defaultValue = (int16_t)128;
            }
            if ((attributes & 0x1) == 0) {
                tempX[len] = defaultValue;
            } else {
                tempX[len] = (int16_t)buffer->gsmart();
            }
            if ((attributes & 0x2) == 0) {
                tempY[len] = defaultValue;
            } else {
                tempY[len] = (int16_t)buffer->gsmart();
            }
            if ((attributes & 0x4) == 0) {
                tempZ[len] = defaultValue;
            } else {
                tempZ[len] = (int16_t)buffer->gsmart();
            }
            tempFlags[len] = (int8_t)((jvm::iushr(attributes, 3)) & 0x3);
            if (type == 2) {
                tempX[len] = (int16_t)(((tempX[len] & 0xFF) << 3) + ((tempX[len] >> 8) & 0x7));
                tempY[len] = (int16_t)(((tempY[len] & 0xFF) << 3) + ((tempY[len] >> 8) & 0x7));
                tempZ[len] = (int16_t)(((tempZ[len] & 0xFF) << 3) + ((tempZ[len] >> 8) & 0x7));
            }
            tempPrevOriginIndices[len] = (int16_t)-1;
            if ((type == 1) || (type == 2) || (type == 3)) {
                if (prevOriginIndex > prevUsedOriginIndex) {
                    tempPrevOriginIndices[len] = (int16_t)prevOriginIndex;
                    prevUsedOriginIndex = prevOriginIndex;
                }
            } else if (type == 5) {
                transformsAlpha = true;
            } else if (type == 7) {
                transformsColor = true;
            }
            len++;
        }
    }
    if (buffer->offset != bytes.length()) {
        throw jvm::RuntimeException();
    }
    length = len;
    indices = jvm::JArray<int16_t>(len);
    x = jvm::JArray<int16_t>(len);
    y = jvm::JArray<int16_t>(len);
    z = jvm::JArray<int16_t>(len);
    prevOriginIndices = jvm::JArray<int16_t>(len);
    flags = jvm::JArray<int8_t>(len);
    for (i = 0; i < len; i++) {
        indices[i] = tempIndices[i];
        x[i] = tempX[i];
        y[i] = tempY[i];
        z[i] = tempZ[i];
        prevOriginIndices[i] = tempPrevOriginIndices[i];
        flags[i] = tempFlags[i];
    }
}

AnimFrame::~AnimFrame() {
}

// static initializers, in Java's textual order
void AnimFrame::clinit() {
    tempIndices = jvm::JArray<int16_t>(500);
    tempX = jvm::JArray<int16_t>(500);
    tempY = jvm::JArray<int16_t>(500);
    tempZ = jvm::JArray<int16_t>(500);
    tempFlags = jvm::JArray<int8_t>(500);
    tempPrevOriginIndices = jvm::JArray<int16_t>(500);
}

} // namespace rt4
