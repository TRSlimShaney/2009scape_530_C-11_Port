// rt4/TextureOpWaveform.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpWaveform.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpWaveform -----------------------------------------------------

// client!ag.<init> ()V
TextureOpWaveform::TextureOpWaveform() : TextureOp(0, true) {
}

TextureOpWaveform::~TextureOpWaveform() {
}

// client!ag.a (IB)[I
jvm::JArray<jint> TextureOpWaveform::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint rowFraction = Texture::heightFractions[row];
        jint halfRow = (rowFraction - 2048) >> 1;
        for (jint i = 0; i < Texture::width; i++) {
            jint colFraction = Texture::widthFractions[i];
            jint halfCol = (colFraction - 2048) >> 1;
            jint value = 0;
            if (this->shape == 0) {
                value = (colFraction - rowFraction) * this->frequency;
            } else {
                jint distSq = (halfCol * halfCol + halfRow * halfRow) >> 12;
                value = jvm::d2i((std::sqrt((jdouble)((jfloat)distSq / 4096.0f)) * 4096.0));
                value = jvm::d2i(((jdouble)(value * this->frequency) * 3.141592653589793));
            }
            value -= value & -4096;
            if (this->waveform == 0) {
                value = (TextureOp::SINE[(value >> 4) & 0xFF] + 4096) >> 1;
            } else if (this->waveform == 2) {
                value -= 2048;
                if (value < 0) {
                    value = -value;
                }
                value = (2048 - value) << 1;
            }
            output[i] = value;
        }
    }
    return output;
}

// client!ag.e (I)V
void TextureOpWaveform::postDecode() {
    TextureOp::createTrigonometryTables();
}

// client!ag.a (ILclient!wa;Z)V
void TextureOpWaveform::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->shape = buffer->g1();
    } else if (opcode == 1) {
        this->waveform = buffer->g1();
    } else if (opcode == 3) {
        this->frequency = buffer->g1();
    }
}


} // namespace rt4
