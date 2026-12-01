// rt4/TextureOpWaveInterference.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpWaveInterference.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpWaveInterference ---------------------------------------------

// client!mh.<init> ()V
TextureOpWaveInterference::TextureOpWaveInterference() : TextureOp(0, true) {
}

TextureOpWaveInterference::~TextureOpWaveInterference() {
}

// client!mh.a (ILclient!wa;Z)V
void TextureOpWaveInterference::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->offsetX1 = buf->g2();
    } else if (opcode == 1) {
        this->offsetY1 = buf->g2();
    } else if (opcode == 2) {
        this->offsetX2 = buf->g2();
    } else if (opcode == 3) {
        this->offsetY2 = buf->g2();
    } else if (opcode == 4) {
        this->waveFrequency = buf->g2();
    } else if (opcode == 5) {
        this->waveAmplitude = buf->g2();
    } else if (opcode == 6) {
        this->waveDivisor = buf->g2();
    }
}

// client!mh.a (IB)[I
jvm::JArray<jint> TextureOpWaveInterference::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint y = Texture::heightFractions[row] - 2048;
        for (jint col = 0; col < Texture::width; col++) {
            jint y1 = y + this->offsetY1;
            jint x = Texture::widthFractions[col] - 2048;
            jint x1 = this->offsetX1 + x;
            jint y1w = y1 < -2048 ? y1 + 4096 : y1;
            jint y1c = y1w > 2048 ? y1w - 4096 : y1w;
            jint x2 = x + this->offsetX2;
            jint x1w = x1 < -2048 ? x1 + 4096 : x1;
            jint x1c = x1w <= 2048 ? x1w : x1w - 4096;
            jint x2w = x2 >= -2048 ? x2 : x2 + 4096;
            jint x2c = x2w > 2048 ? x2w - 4096 : x2w;
            jint y2 = y + this->offsetY2;
            jint y2w = y2 < -2048 ? y2 + 4096 : y2;
            jint y2c = y2w > 2048 ? y2w - 4096 : y2w;
            output[col] = this->isInsidePrimaryWave(x1c, y1c) || this->isInsideSecondaryWave(x2c, y2c) ? 4096 : 0;
        }
    }
    return output;
}

// client!mh.a (BII)Z
jboolean TextureOpWaveInterference::isInsideSecondaryWave(jint x, jint y) {
    jint phase = (this->waveFrequency * (x + y)) >> 12;
    jint cosVal = TextureOp::COSINE[((phase * 255) >> 12) & 0xFF];
    jint scaled = jvm::idiv((cosVal << 12), this->waveFrequency);
    jint divided = jvm::idiv((scaled << 12), this->waveDivisor);
    jint bound = (divided * this->waveAmplitude) >> 12;
    return bound > y - x && -bound < y - x;
}

// client!mh.e (I)V
void TextureOpWaveInterference::postDecode() {
    TextureOp::createTrigonometryTables();
}

// client!mh.b (IIB)Z
jboolean TextureOpWaveInterference::isInsidePrimaryWave(jint x, jint y) {
    jint phase = ((y - x) * this->waveFrequency) >> 12;
    jint cosVal = TextureOp::COSINE[((phase * 255) >> 12) & 0xFF];
    jint scaled = jvm::idiv((cosVal << 12), this->waveFrequency);
    jint divided = jvm::idiv((scaled << 12), this->waveDivisor);
    jint bound = (divided * this->waveAmplitude) >> 12;
    return y + x < bound && -bound < y + x;
}


} // namespace rt4
