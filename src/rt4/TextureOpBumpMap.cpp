#include "rt4/TextureOpBumpMap.h"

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

TextureOpBumpMap::TextureOpBumpMap() : TextureOp(1, true) {
    lightDirection = jvm::JArray<int>(3);
}

TextureOpBumpMap::~TextureOpBumpMap() {
}

void TextureOpBumpMap::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        bumpStrength = buf->g2();
    } else if (opcode == 1) {
        lightAzimuth = buf->g2();
    } else if (opcode == 2) {
        lightElevation = buf->g2();
    }
}

void TextureOpBumpMap::postDecode() {
    computeDirectionVector();
}

jvm::JArray<int> TextureOpBumpMap::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int bumpScale = (Texture::widthScale * bumpStrength) >> 12;
        jvm::JArray<int> prevRow = getChildMonochromeOutput(0, Texture::heightMask & (row - 1));
        jvm::JArray<int> curRow = getChildMonochromeOutput(0, row);
        jvm::JArray<int> nextRow = getChildMonochromeOutput(0, (row + 1) & Texture::heightMask);
        for (int i = 0; i < Texture::width; i++) {
            int dx = ((curRow[Texture::widthMask & (i - 1)] - curRow[(i + 1) & Texture::widthMask]) * bumpScale) >> 12;
            int dy = (bumpScale * (nextRow[i] - prevRow[i])) >> 12;
            int absDx = dx >> 4;
            if (absDx < 0) {
                absDx = -absDx;
            }
            if (absDx > 255) {
                absDx = 255;
            }
            int absDy = dy >> 4;
            if (absDy < 0) {
                absDy = -absDy;
            }
            if (absDy > 255) {
                absDy = 255;
            }
            int normalZ = MonochromeImageCache::normalBrightnessLookup[((absDy * (absDy + 1)) >> 1) + absDx] & 0xFF;
            int normalY = (dy * normalZ) >> 8;
            int normalX = (normalZ * dx) >> 8;
            int dotY = (normalY * lightDirection[1]) >> 12;
            int dotX = (lightDirection[0] * normalX) >> 12;
            int scaledZ = (normalZ * 4096) >> 8;
            int dotZ = (scaledZ * lightDirection[2]) >> 12;
            output[i] = dotZ + dotY + dotX;
        }
    }
    return output;
}

void TextureOpBumpMap::computeDirectionVector() {
    double cosElev = std::cos((double)((float)lightElevation / 4096.0f));
    lightDirection[0] = jvm::d2i((cosElev * 4096.0 * std::sin((double)((float)lightAzimuth / 4096.0f))));
    lightDirection[1] = jvm::d2i((std::cos((double)((float)lightAzimuth / 4096.0f)) * cosElev * 4096.0));
    lightDirection[2] = jvm::d2i((std::sin((double)((float)lightElevation / 4096.0f)) * 4096.0));
    int zSq = (lightDirection[2] * lightDirection[2]) >> 12;
    int ySq = (lightDirection[1] * lightDirection[1]) >> 12;
    int xSq = (lightDirection[0] * lightDirection[0]) >> 12;
    int magnitude = jvm::d2i((std::sqrt((double)((xSq + ySq + zSq) >> 12)) * 4096.0));
    if (magnitude != 0) {
        lightDirection[2] = jvm::idiv((lightDirection[2] << 12), magnitude);
        lightDirection[0] = jvm::idiv((lightDirection[0] << 12), magnitude);
        lightDirection[1] = jvm::idiv((lightDirection[1] << 12), magnitude);
    }
}

} // namespace rt4
