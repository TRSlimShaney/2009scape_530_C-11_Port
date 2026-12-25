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

TextureOpBoxBlur::TextureOpBoxBlur() : TextureOp(1, false) {
}

TextureOpBoxBlur::~TextureOpBoxBlur() {
}

jvm::JArray<int> TextureOpBoxBlur::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int kernelH = radiusY + radiusY + 1;
        int invKernelH = jvm::idiv(65536, kernelH);
        int kernelW = radiusX + radiusX + 1;
        int invKernelW = jvm::idiv(65536, kernelW);
        jvm::JArray<jvm::JArray<int> > blurredRows = jvm::JArray<jvm::JArray<int> >(kernelH);
        int y = 0;
        for (y = row - radiusY; y <= row + radiusY; y++) {
            jvm::JArray<int> srcRow = getChildMonochromeOutput(0, y & Texture::heightMask);
            jvm::JArray<int> destRow = jvm::JArray<int>(Texture::width);
            int acc = 0;
            int x = 0;
            for (x = -radiusX; x <= radiusX; x++) {
                acc += srcRow[x & Texture::widthMask];
            }
            x = 0;
            while (Texture::width > x) {
                destRow[x] = (invKernelW * acc) >> 16;
                acc -= srcRow[Texture::widthMask & (x - radiusX)];
                x++;
                acc += srcRow[Texture::widthMask & (radiusX + x)];
            }
            blurredRows[radiusY + y - row] = destRow;
        }
        for (y = 0; y < Texture::width; y++) {
            int sum = 0;
            for (int j = 0; j < kernelH; j++) {
                sum += blurredRows[j][y];
            }
            output[y] = (invKernelH * sum) >> 16;
        }
    }
    return output;
}

jvm::JArray<jvm::JArray<int> > TextureOpBoxBlur::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        int kernelW = radiusX + radiusX + 1;
        int invKernelW = jvm::idiv(65536, kernelW);
        int kernelH = radiusY + radiusY + 1;
        int invKernelH = jvm::idiv(65536, kernelH);
        jvm::JArray<jvm::JArray<jvm::JArray<int> > > blurredRows = jvm::JArray<jvm::JArray<jvm::JArray<int> > >(kernelH);
        int accR = 0;
        int accG = 0;
        int accB = 0;
        for (int y = row - radiusY; y <= radiusY + row; y++) {
            jvm::JArray<jvm::JArray<int> > srcRow = getChildColorOutput(Texture::heightMask & y, 0);
            accR = 0;
            accG = 0;
            jvm::JArray<jvm::JArray<int> > destRow = jvm::newArray2D<int>(3, Texture::width);
            accB = 0;
            jvm::JArray<int> srcR = srcRow[0];
            jvm::JArray<int> srcG = srcRow[1];
            jvm::JArray<int> srcB = srcRow[2];
            for (int k = -radiusX; k <= radiusX; k++) {
                int idx = k & Texture::widthMask;
                accG += srcG[idx];
                accR += srcR[idx];
                accB += srcB[idx];
            }
            jvm::JArray<int> rowB = destRow[2];
            jvm::JArray<int> rowR = destRow[0];
            jvm::JArray<int> rowG = destRow[1];
            int x = 0;
            while (Texture::width > x) {
                rowR[x] = (accR * invKernelW) >> 16;
                rowG[x] = (accG * invKernelW) >> 16;
                rowB[x] = (invKernelW * accB) >> 16;
                int trailIdx = Texture::widthMask & (x - radiusX);
                accB -= srcB[trailIdx];
                x++;
                accR -= srcR[trailIdx];
                accG -= srcG[trailIdx];
                int leadIdx = (radiusX + x) & Texture::widthMask;
                accB += srcB[leadIdx];
                accG += srcG[leadIdx];
                accR += srcR[leadIdx];
            }
            blurredRows[radiusY + y - row] = destRow;
        }
        jvm::JArray<int> outR = output[0];
        jvm::JArray<int> outG = output[1];
        jvm::JArray<int> outB = output[2];
        for (accR = 0; accR < Texture::width; accR++) {
            accB = 0;
            accG = 0;
            int sumB = 0;
            for (int j = 0; j < kernelH; j++) {
                jvm::JArray<jvm::JArray<int> > blurRow = blurredRows[j];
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

void TextureOpBoxBlur::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        radiusX = buf->g1();
    } else if (opcode == 1) {
        radiusY = buf->g1();
    } else if (opcode == 2) {
        monochrome = buf->g1() == 1;
    }
}

} // namespace rt4
