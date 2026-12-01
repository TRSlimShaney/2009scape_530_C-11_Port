// rt4/TextureOpBoxBlur.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpBoxBlur.h"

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

// ---- TextureOpBoxBlur ------------------------------------------------------

// client!nm.<init> ()V
TextureOpBoxBlur::TextureOpBoxBlur() : TextureOp(1, false) {
}

TextureOpBoxBlur::~TextureOpBoxBlur() {
}

// client!nm.a (IB)[I
jvm::JArray<jint> TextureOpBoxBlur::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint kernelH = this->radiusY + this->radiusY + 1;
        jint invKernelH = jvm::idiv(65536, kernelH);
        jint kernelW = this->radiusX + this->radiusX + 1;
        jint invKernelW = jvm::idiv(65536, kernelW);
        jvm::JArray<jvm::JArray<jint> > blurredRows = jvm::JArray<jvm::JArray<jint> >(kernelH);
        jint y = 0;
        for (y = row - this->radiusY; y <= row + this->radiusY; y++) {
            jvm::JArray<jint> srcRow = this->getChildMonochromeOutput(0, y & Texture::heightMask);
            jvm::JArray<jint> destRow = jvm::JArray<jint>(Texture::width);
            jint acc = 0;
            jint x = 0;
            for (x = -this->radiusX; x <= this->radiusX; x++) {
                acc += srcRow[x & Texture::widthMask];
            }
            x = 0;
            while (Texture::width > x) {
                destRow[x] = (invKernelW * acc) >> 16;
                acc -= srcRow[Texture::widthMask & (x - this->radiusX)];
                x++;
                acc += srcRow[Texture::widthMask & (this->radiusX + x)];
            }
            blurredRows[this->radiusY + y - row] = destRow;
        }
        for (y = 0; y < Texture::width; y++) {
            jint sum = 0;
            for (jint j = 0; j < kernelH; j++) {
                sum += blurredRows[j][y];
            }
            output[y] = (invKernelH * sum) >> 16;
        }
    }
    return output;
}

// client!nm.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpBoxBlur::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jint kernelW = this->radiusX + this->radiusX + 1;
        jint invKernelW = jvm::idiv(65536, kernelW);
        jint kernelH = this->radiusY + this->radiusY + 1;
        jint invKernelH = jvm::idiv(65536, kernelH);
        jvm::JArray<jvm::JArray<jvm::JArray<jint> > > blurredRows = jvm::JArray<jvm::JArray<jvm::JArray<jint> > >(kernelH);
        jint accR = 0;
        jint accG = 0;
        jint accB = 0;
        for (jint y = row - this->radiusY; y <= this->radiusY + row; y++) {
            jvm::JArray<jvm::JArray<jint> > srcRow = this->getChildColorOutput(Texture::heightMask & y, 0);
            accR = 0;
            accG = 0;
            jvm::JArray<jvm::JArray<jint> > destRow = jvm::newArray2D<jint>(3, Texture::width);
            accB = 0;
            jvm::JArray<jint> srcR = srcRow[0];
            jvm::JArray<jint> srcG = srcRow[1];
            jvm::JArray<jint> srcB = srcRow[2];
            for (jint k = -this->radiusX; k <= this->radiusX; k++) {
                jint idx = k & Texture::widthMask;
                accG += srcG[idx];
                accR += srcR[idx];
                accB += srcB[idx];
            }
            jvm::JArray<jint> rowB = destRow[2];
            jvm::JArray<jint> rowR = destRow[0];
            jvm::JArray<jint> rowG = destRow[1];
            jint x = 0;
            while (Texture::width > x) {
                rowR[x] = (accR * invKernelW) >> 16;
                rowG[x] = (accG * invKernelW) >> 16;
                rowB[x] = (invKernelW * accB) >> 16;
                jint trailIdx = Texture::widthMask & (x - this->radiusX);
                accB -= srcB[trailIdx];
                x++;
                accR -= srcR[trailIdx];
                accG -= srcG[trailIdx];
                jint leadIdx = (this->radiusX + x) & Texture::widthMask;
                accB += srcB[leadIdx];
                accG += srcG[leadIdx];
                accR += srcR[leadIdx];
            }
            blurredRows[this->radiusY + y - row] = destRow;
        }
        jvm::JArray<jint> outR = output[0];
        jvm::JArray<jint> outG = output[1];
        jvm::JArray<jint> outB = output[2];
        for (accR = 0; accR < Texture::width; accR++) {
            accB = 0;
            accG = 0;
            jint sumB = 0;
            for (jint j = 0; j < kernelH; j++) {
                jvm::JArray<jvm::JArray<jint> > blurRow = blurredRows[j];
                sumB += blurRow[2][accR];
                accB += blurRow[1][accR];
                accG += blurRow[0][accR];
            }
            outR[accR] = (invKernelH * accG) >> 16;
            outG[accR] = (invKernelH * accB) >> 16;
            outB[accR] = (sumB * invKernelH) >> 16;
        }
    }
    return output;
}

// client!nm.a (ILclient!wa;Z)V
void TextureOpBoxBlur::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->radiusX = buf->g1();
    } else if (opcode == 1) {
        this->radiusY = buf->g1();
    } else if (opcode == 2) {
        this->monochrome = buf->g1() == 1;
    }
}


} // namespace rt4
