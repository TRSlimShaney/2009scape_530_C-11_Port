// rt4/TextureOpMandelbrot.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpMandelbrot.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpMandelbrot ---------------------------------------------------

// client!gm.<init> ()V
TextureOpMandelbrot::TextureOpMandelbrot() : TextureOp(0, true) {
}

TextureOpMandelbrot::~TextureOpMandelbrot() {
}

// client!gm.a (ILclient!wa;Z)V
void TextureOpMandelbrot::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->zoom = buffer->g2();
    } else if (opcode == 1) {
        this->maxIterations = buffer->g2();
    } else if (opcode == 2) {
        this->offsetX = buffer->g2();
    } else if (opcode == 3) {
        this->offsetY = buffer->g2();
    }
}

// client!gm.a (IB)[I
jvm::JArray<jint> TextureOpMandelbrot::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        for (jint i = 0; i < Texture::width; i++) {
            jint cy = this->offsetY + jvm::idiv((Texture::heightFractions[row] << 12), this->zoom);
            jint cx = this->offsetX + jvm::idiv((Texture::widthFractions[i] << 12), this->zoom);
            jint zx = cx;
            jint zy = cy;
            jint iteration = 0;
            jint zxSq = (cx * cx) >> 12;
            jint zySq = (cy * cy) >> 12;
            while (zxSq + zySq < 16384 && this->maxIterations > iteration) {
                zy = ((zx * zy) >> 12) * 2 + cy;
                iteration++;
                zx = zxSq + cx - zySq;
                zySq = (zy * zy) >> 12;
                zxSq = (zx * zx) >> 12;
            }
            output[i] = iteration >= this->maxIterations - 1 ? 0 : jvm::idiv((iteration << 12), this->maxIterations);
        }
    }
    return output;
}


} // namespace rt4
