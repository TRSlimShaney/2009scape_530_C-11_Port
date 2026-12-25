#include "graphics/ops/TextureOpEmboss.h"

#include <cmath>

#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpEmboss::TextureOpEmboss() : TextureOp(1, true) {
}

JArray<int> TextureOpEmboss::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        JArray<int> prevRow = getChildMonochromeOutput(0, (row - 1) & Texture::heightMask);
        JArray<int> currRow = getChildMonochromeOutput(0, row);
        JArray<int> nextRow = getChildMonochromeOutput(0, Texture::heightMask & (row + 1));
        for (int i = 0; i < Texture::width; i++) {
            int dy = (nextRow[i] - prevRow[i]) * bumpStrength;
            int dx = bumpStrength * (currRow[Texture::widthMask & (i + 1)] - currRow[(i - 1) & Texture::widthMask]);
            int dxNorm = dx >> 12;
            int dyNorm = dy >> 12;
            int dxSq = (dxNorm * dxNorm) >> 12;
            int dySq = (dyNorm * dyNorm) >> 12;
            int magnitude = jvm::d2i((std::sqrt((double)((float)(dySq + dxSq + 4096) / 4096.0f)) * 4096.0));
            int lighting = magnitude == 0 ? 0 : jvm::idiv(16777216, magnitude);
            output[i] = 4096 - lighting;
        }
    }
    return output;
}

void TextureOpEmboss::decode(int opcode, Ref<Buffer> buffer) {
    if (opcode == 0) {
        bumpStrength = buffer->g2();
    }
}

} // namespace rt4
