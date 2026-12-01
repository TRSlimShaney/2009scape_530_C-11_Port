// rt4/TextureOpLineScatter.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpLineScatter.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/RandomUtils.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpLineScatter --------------------------------------------------

// client!vc.<init> ()V
TextureOpLineScatter::TextureOpLineScatter() : TextureOp(0, true) {
}

TextureOpLineScatter::~TextureOpLineScatter() {
}

// client!vc.e (I)V
void TextureOpLineScatter::postDecode() {
    TextureOp::createTrigonometryTables();
}

// client!vc.a (ILclient!wa;Z)V
void TextureOpLineScatter::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->seed = buf->g1();
    } else if (opcode == 1) {
        this->lineCount = buf->g2();
    } else if (opcode == 2) {
        this->lineLength = buf->g1();
    } else if (opcode == 3) {
        this->baseAngle = buf->g2();
    } else if (opcode == 4) {
        this->angleSpread = buf->g2();
    }
}

// client!vc.a (IB)[I
jvm::JArray<jint> TextureOpLineScatter::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint halfSpread = this->angleSpread >> 1;
        jvm::JArray<jvm::JArray<jint> > allRows = this->monochromeImageCache->getAll();
        jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((jlong)this->seed);
        for (jint i = 0; i < this->lineCount; i++) {
            jint angle = this->angleSpread > 0 ? this->baseAngle + RandomUtils::nextInt(this->angleSpread, rng) - halfSpread : this->baseAngle;
            jint x0 = RandomUtils::nextInt(Texture::width, rng);
            jint trigIdx = (angle >> 4) & 0xFF;
            jint y0 = RandomUtils::nextInt(Texture::height, rng);
            jint x1 = x0 + ((this->lineLength * TextureOp::COSINE[trigIdx]) >> 12);
            jint y1 = y0 + ((TextureOp::SINE[trigIdx] * this->lineLength) >> 12);
            jint dx = x1 - x0;
            jint dy = y1 - y0;
            if ((dx != 0) || (dy != 0)) {
                if (dx < 0) {
                    dx = -dx;
                }
                if (dy < 0) {
                    dy = -dy;
                }
                jboolean steep = dy > dx;
                jint tmp = 0;
                jint tmp2 = 0;
                if (steep) {
                    tmp = x0;
                    tmp2 = x1;
                    x1 = y1;
                    y1 = tmp2;
                    x0 = y0;
                    y0 = tmp;
                }
                if (x0 > x1) {
                    tmp = x0;
                    tmp2 = y0;
                    x0 = x1;
                    y0 = y1;
                    y1 = tmp2;
                    x1 = tmp;
                }
                tmp2 = x1 - x0;
                jint deltaY = y1 - y0;
                tmp = y0;
                if (deltaY < 0) {
                    deltaY = -deltaY;
                }
                jint error = -tmp2 / 2;
                jint baseIntensity = 1024 - (RandomUtils::nextInt(4096, rng) >> 2);
                jint yStep = y1 <= y0 ? -1 : 1;
                jint intensityStep = jvm::idiv(2048, tmp2);
                for (jint x = x0; x < x1; x++) {
                    error += deltaY;
                    jint intensity = intensityStep * (x - x0) + baseIntensity + 1024;
                    jint maskedY = tmp & Texture::heightMask;
                    if (error > 0) {
                        error += -tmp2;
                        tmp += yStep;
                    }
                    jint maskedX = Texture::widthMask & x;
                    if (steep) {
                        allRows[maskedY][maskedX] = intensity;
                    } else {
                        allRows[maskedX][maskedY] = intensity;
                    }
                }
            }
        }
    }
    return output;
}


} // namespace rt4
