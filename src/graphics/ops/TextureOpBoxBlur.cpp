#include "graphics/ops/TextureOpBoxBlur.h"

#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpBoxBlur::TextureOpBoxBlur() : TextureOp(1, false) {
}

Array<int> TextureOpBoxBlur::getMonochromeOutput(int row) {
    Array<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int kernelH = radiusY + radiusY + 1;
        int invKernelH = divide(65536, kernelH);
        int kernelW = radiusX + radiusX + 1;
        int invKernelW = divide(65536, kernelW);
        Array<Array<int>> blurredRows = Array<Array<int>>(kernelH);
        int y = 0;
        for (y = row - radiusY; y <= row + radiusY; y++) {
            Array<int> srcRow = getChildMonochromeOutput(0, y & Texture::heightMask);
            Array<int> destRow = Array<int>(Texture::width);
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

Array<Array<int>> TextureOpBoxBlur::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        int kernelW = radiusX + radiusX + 1;
        int invKernelW = divide(65536, kernelW);
        int kernelH = radiusY + radiusY + 1;
        int invKernelH = divide(65536, kernelH);
        Array<Array<Array<int>>> blurredRows = Array<Array<Array<int>>>(kernelH);
        int accR = 0;
        int accG = 0;
        int accB = 0;
        for (int y = row - radiusY; y <= radiusY + row; y++) {
            Array<Array<int>> srcRow = getChildColorOutput(Texture::heightMask & y, 0);
            accR = 0;
            accG = 0;
            Array<Array<int>> destRow = newArray2D<int>(3, Texture::width);
            accB = 0;
            Array<int> srcR = srcRow[0];
            Array<int> srcG = srcRow[1];
            Array<int> srcB = srcRow[2];
            for (int k = -radiusX; k <= radiusX; k++) {
                int idx = k & Texture::widthMask;
                accG += srcG[idx];
                accR += srcR[idx];
                accB += srcB[idx];
            }
            Array<int> rowB = destRow[2];
            Array<int> rowR = destRow[0];
            Array<int> rowG = destRow[1];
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
        Array<int> outR = output[0];
        Array<int> outG = output[1];
        Array<int> outB = output[2];
        for (accR = 0; accR < Texture::width; accR++) {
            accB = 0;
            accG = 0;
            int sumB = 0;
            for (int j = 0; j < kernelH; j++) {
                Array<Array<int>> blurRow = blurredRows[j];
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

void TextureOpBoxBlur::decode(int opcode, Ref<Buffer> buf) {
    if (opcode == 0) {
        radiusX = buf->g1();
    } else if (opcode == 1) {
        radiusY = buf->g1();
    } else if (opcode == 2) {
        monochrome = buf->g1() == 1;
    }
}

} // namespace rt4
