#include "rt4/TextureOpNormalMap.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpNormalMap::TextureOpNormalMap() : TextureOp(1, false) {
}

TextureOpNormalMap::~TextureOpNormalMap() {
}

void TextureOpNormalMap::decode(int opcode, Ref<Buffer> buf) {
    if (opcode == 0) {
        strength = buf->g2();
    } else if (opcode == 1) {
        biased = buf->g1() == 1;
    }
}

JArray<JArray<int>> TextureOpNormalMap::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        JArray<int> prevRow = getChildMonochromeOutput(0, Texture::heightMask & (row - 1));
        JArray<int> curRow = getChildMonochromeOutput(0, row);
        JArray<int> nextRow = getChildMonochromeOutput(0, (row + 1) & Texture::heightMask);
        JArray<int> destR = output[0];
        JArray<int> destG = output[1];
        JArray<int> destB = output[2];
        for (int col = 0; col < Texture::width; col++) {
            int dy = strength * (nextRow[col] - prevRow[col]);
            int dx = strength * (curRow[(col + 1) & Texture::widthMask] - curRow[Texture::widthMask & (col - 1)]);
            int dyNorm = dy >> 12;
            int dxNorm = dx >> 12;
            int dySq = (dyNorm * dyNorm) >> 12;
            int dxSq = (dxNorm * dxNorm) >> 12;
            int length = jvm::d2i((std::sqrt((double)((float)(dxSq + dySq + 4096) / 4096.0f)) * 4096.0));
            int normalX = 0;
            int normalY = 0;
            int normalZ = 0;
            if (length == 0) {
                normalZ = 0;
                normalX = 0;
                normalY = 0;
            } else {
                normalZ = jvm::idiv(16777216, length);
                normalY = jvm::idiv(dy, length);
                normalX = jvm::idiv(dx, length);
            }
            if (biased) {
                normalY = (normalY >> 1) + 2048;
                normalZ = (normalZ >> 1) + 2048;
                normalX = (normalX >> 1) + 2048;
            }
            destR[col] = normalX;
            destG[col] = normalY;
            destB[col] = normalZ;
        }
    }
    return output;
}

} // namespace rt4
