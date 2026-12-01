// rt4/TextureOpKaleidoscope.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpKaleidoscope.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpKaleidoscope -------------------------------------------------

jint TextureOpKaleidoscope::mappedY = 0;
jint TextureOpKaleidoscope::mappedX = 0;

// client!je.<init> ()V
TextureOpKaleidoscope::TextureOpKaleidoscope() : TextureOp(1, false) {
}

TextureOpKaleidoscope::~TextureOpKaleidoscope() {
}

// client!je.a (IBI)V
void TextureOpKaleidoscope::mapPolarSector(jint row, jint col) {
    jint x = Texture::widthFractions[col];
    jint y = Texture::heightFractions[row];
    jfloat angle = (jfloat)std::atan2((jdouble)(x - 2048), (jdouble)(y - 2048));
    if ((jdouble)angle >= -3.141592653589793 && -2.356194490192345 >= (jdouble)angle) {
        TextureOpKaleidoscope::mappedY = row;
        TextureOpKaleidoscope::mappedX = col;
    } else if ((jdouble)angle <= -1.5707963267948966 && -2.356194490192345 <= (jdouble)angle) {
        TextureOpKaleidoscope::mappedX = row;
        TextureOpKaleidoscope::mappedY = col;
    } else if ((jdouble)angle <= -0.7853981633974483 && (jdouble)angle >= -1.5707963267948966) {
        TextureOpKaleidoscope::mappedX = Texture::width - row;
        TextureOpKaleidoscope::mappedY = col;
    } else if (angle <= 0.0f && (jdouble)angle >= -0.7853981633974483) {
        TextureOpKaleidoscope::mappedX = col;
        TextureOpKaleidoscope::mappedY = Texture::height - row;
    } else if (angle >= 0.0f && (jdouble)angle <= 0.7853981633974483) {
        TextureOpKaleidoscope::mappedX = Texture::width - col;
        TextureOpKaleidoscope::mappedY = Texture::height - row;
    } else if ((jdouble)angle >= 0.7853981633974483 && (jdouble)angle <= 1.5707963267948966) {
        TextureOpKaleidoscope::mappedX = Texture::width - row;
        TextureOpKaleidoscope::mappedY = Texture::height - col;
    } else if ((jdouble)angle >= 1.5707963267948966 && (jdouble)angle <= 2.356194490192345) {
        TextureOpKaleidoscope::mappedY = Texture::height - col;
        TextureOpKaleidoscope::mappedX = row;
    } else if ((jdouble)angle >= 2.356194490192345 && (jdouble)angle <= 3.141592653589793) {
        TextureOpKaleidoscope::mappedX = Texture::width - col;
        TextureOpKaleidoscope::mappedY = row;
    }
    TextureOpKaleidoscope::mappedX &= Texture::widthMask;
    TextureOpKaleidoscope::mappedY &= Texture::heightMask;
}

// client!je.a (ILclient!wa;Z)V
void TextureOpKaleidoscope::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->monochrome = buf->g1() == 1;
    }
}

// client!je.a (IB)[I
jvm::JArray<jint> TextureOpKaleidoscope::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        for (jint i = 0; i < Texture::width; i++) {
            this->mapPolarSector(row, i);
            jvm::JArray<jint> input = this->getChildMonochromeOutput(0, TextureOpKaleidoscope::mappedY);
            output[i] = input[TextureOpKaleidoscope::mappedX];
        }
    }
    return output;
}

// client!je.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpKaleidoscope::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jvm::JArray<jint> destR = output[0];
        jvm::JArray<jint> destB = output[2];
        jvm::JArray<jint> destG = output[1];
        for (jint i = 0; i < Texture::width; i++) {
            this->mapPolarSector(row, i);
            jvm::JArray<jvm::JArray<jint> > input = this->getChildColorOutput(TextureOpKaleidoscope::mappedY, 0);
            destR[i] = input[0][TextureOpKaleidoscope::mappedX];
            destG[i] = input[1][TextureOpKaleidoscope::mappedX];
            destB[i] = input[2][TextureOpKaleidoscope::mappedX];
        }
    }
    return output;
}


} // namespace rt4
