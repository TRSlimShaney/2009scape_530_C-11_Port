// rt4/AnimFrame.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/AnimFrame.h"

#include "rt4/AnimBase.h"
#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- AnimFrame -------------------------------------------------------------

jvm::JArray<jshort> AnimFrame::tempIndices;
jvm::JArray<jshort> AnimFrame::tempX;
jvm::JArray<jshort> AnimFrame::tempY;
jvm::JArray<jshort> AnimFrame::tempZ;
jvm::JArray<jbyte> AnimFrame::tempFlags;
jvm::JArray<jshort> AnimFrame::tempPrevOriginIndices;

// client!ne.<init> ([BLclient!jm;)V
AnimFrame::AnimFrame(jvm::JArray<jbyte> bytes, jvm::Ref<AnimBase> base) {
    this->base = base;
    jvm::Ref<Buffer> headerBuffer = jvm::jnew<Buffer>(bytes);
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(bytes);
    headerBuffer->offset = 2;
    jint headerLen = headerBuffer->g1();
    jint len = 0;
    jint prevOriginIndex = -1;
    jint prevUsedOriginIndex = -1;
    buffer->offset = headerBuffer->offset + headerLen;
    jint i = 0;
    for (i = 0; i < headerLen; i++) {
        jint type = this->base->types[i];
        if (type == 0) {
            prevOriginIndex = i;
        }
        jint attributes = headerBuffer->g1();
        if (attributes > 0) {
            if (type == 0) {
                prevUsedOriginIndex = i;
            }
            AnimFrame::tempIndices[len] = (jshort)i;
            jshort defaultValue = (jshort)0;
            if (type == 3) {
                defaultValue = (jshort)128;
            }
            if ((attributes & 0x1) == 0) {
                AnimFrame::tempX[len] = defaultValue;
            } else {
                AnimFrame::tempX[len] = (jshort)buffer->gsmart();
            }
            if ((attributes & 0x2) == 0) {
                AnimFrame::tempY[len] = defaultValue;
            } else {
                AnimFrame::tempY[len] = (jshort)buffer->gsmart();
            }
            if ((attributes & 0x4) == 0) {
                AnimFrame::tempZ[len] = defaultValue;
            } else {
                AnimFrame::tempZ[len] = (jshort)buffer->gsmart();
            }
            AnimFrame::tempFlags[len] = (jbyte)((jvm::iushr(attributes, 3)) & 0x3);
            if (type == 2) {
                AnimFrame::tempX[len] = (jshort)(((AnimFrame::tempX[len] & 0xFF) << 3) + ((AnimFrame::tempX[len] >> 8) & 0x7));
                AnimFrame::tempY[len] = (jshort)(((AnimFrame::tempY[len] & 0xFF) << 3) + ((AnimFrame::tempY[len] >> 8) & 0x7));
                AnimFrame::tempZ[len] = (jshort)(((AnimFrame::tempZ[len] & 0xFF) << 3) + ((AnimFrame::tempZ[len] >> 8) & 0x7));
            }
            AnimFrame::tempPrevOriginIndices[len] = (jshort)-1;
            if ((type == 1) || (type == 2) || (type == 3)) {
                if (prevOriginIndex > prevUsedOriginIndex) {
                    AnimFrame::tempPrevOriginIndices[len] = (jshort)prevOriginIndex;
                    prevUsedOriginIndex = prevOriginIndex;
                }
            } else if (type == 5) {
                this->transformsAlpha = true;
            } else if (type == 7) {
                this->transformsColor = true;
            }
            len++;
        }
    }
    if (buffer->offset != bytes.length()) {
        throw jvm::RuntimeException();
    }
    this->length = len;
    this->indices = jvm::JArray<jshort>(len);
    this->x = jvm::JArray<jshort>(len);
    this->y = jvm::JArray<jshort>(len);
    this->z = jvm::JArray<jshort>(len);
    this->prevOriginIndices = jvm::JArray<jshort>(len);
    this->flags = jvm::JArray<jbyte>(len);
    for (i = 0; i < len; i++) {
        this->indices[i] = AnimFrame::tempIndices[i];
        this->x[i] = AnimFrame::tempX[i];
        this->y[i] = AnimFrame::tempY[i];
        this->z[i] = AnimFrame::tempZ[i];
        this->prevOriginIndices[i] = AnimFrame::tempPrevOriginIndices[i];
        this->flags[i] = AnimFrame::tempFlags[i];
    }
}

AnimFrame::~AnimFrame() {
}

// static initializers, in Java's textual order
void AnimFrame::clinit() {
    tempIndices = jvm::JArray<jshort>(500);
    tempX = jvm::JArray<jshort>(500);
    tempY = jvm::JArray<jshort>(500);
    tempZ = jvm::JArray<jshort>(500);
    tempFlags = jvm::JArray<jbyte>(500);
    tempPrevOriginIndices = jvm::JArray<jshort>(500);
}


} // namespace rt4
