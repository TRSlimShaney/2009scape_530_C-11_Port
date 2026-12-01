// rt4/TextureOpSquareGrid.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpSquareGrid.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpSquareGrid ---------------------------------------------------

// client!f.<init> ()V
TextureOpSquareGrid::TextureOpSquareGrid() : TextureOp(0, true) {
}

TextureOpSquareGrid::~TextureOpSquareGrid() {
}

// client!f.a (ILclient!wa;Z)V
void TextureOpSquareGrid::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->repeatX = buffer->g1();
    } else if (opcode == 1) {
        this->repeatY = buffer->g1();
    } else if (opcode == 2) {
        this->borderSize = buffer->g2();
    }
}

// client!f.a (IB)[I
jvm::JArray<jint> TextureOpSquareGrid::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        for (jint i = 0; i < Texture::width; i++) {
            jint colFraction = Texture::widthFractions[i];
            jint rowFraction = Texture::heightFractions[row];
            jint cellX = (this->repeatX * colFraction) >> 12;
            jint cellY = (rowFraction * this->repeatY) >> 12;
            jint fracX = this->repeatX * (jvm::irem(colFraction, (jvm::idiv(4096, this->repeatX))));
            jint fracY = jvm::irem(rowFraction, (jvm::idiv(4096, this->repeatY))) * this->repeatY;
            if (this->borderSize > fracY) {
                for (cellX -= cellY; cellX < 0; cellX += 4) {
                }
                while (cellX > 3) {
                    cellX -= 4;
                }
                if (cellX != 1) {
                    output[i] = 0;
                    continue;
                }
                if (this->borderSize > fracX) {
                    output[i] = 0;
                    continue;
                }
            }
            if (fracX < this->borderSize) {
                for (cellX -= cellY; cellX < 0; cellX += 4) {
                }
                while (cellX > 3) {
                    cellX -= 4;
                }
                if (cellX > 0) {
                    output[i] = 0;
                    continue;
                }
            }
            output[i] = 4096;
        }
    }
    return output;
}


} // namespace rt4
