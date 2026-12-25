#include "graphics/AnimFrame.h"

#include "core/Buffer.h"
#include "graphics/AnimBase.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Array<int16_t> AnimFrame::tempIndices = Array<int16_t>(500);
Array<int16_t> AnimFrame::tempX = Array<int16_t>(500);
Array<int16_t> AnimFrame::tempY = Array<int16_t>(500);
Array<int16_t> AnimFrame::tempZ = Array<int16_t>(500);
Array<int8_t> AnimFrame::tempFlags = Array<int8_t>(500);
Array<int16_t> AnimFrame::tempPrevOriginIndices = Array<int16_t>(500);

AnimFrame::AnimFrame(Array<int8_t> bytes, Ref<AnimBase> base) {
    this->base = base;
    Ref<Buffer> headerBuffer = makeRef<Buffer>(bytes);
    Ref<Buffer> buffer = makeRef<Buffer>(bytes);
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
            tempFlags[len] = (int8_t)(ushr(attributes, 3) & 0x3);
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
    indices = Array<int16_t>(len);
    x = Array<int16_t>(len);
    y = Array<int16_t>(len);
    z = Array<int16_t>(len);
    prevOriginIndices = Array<int16_t>(len);
    flags = Array<int8_t>(len);
    for (i = 0; i < len; i++) {
        indices[i] = tempIndices[i];
        x[i] = tempX[i];
        y[i] = tempY[i];
        z[i] = tempZ[i];
        prevOriginIndices[i] = tempPrevOriginIndices[i];
        flags[i] = tempFlags[i];
    }
}

AnimFrame::~AnimFrame() = default;

} // namespace rt4
