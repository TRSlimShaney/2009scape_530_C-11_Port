#include "graphics/ops/TextureOpFlip.h"

#include "core/ArrayUtils.h"
#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpFlip::TextureOpFlip() : TextureOp(1, false) {
}

void TextureOpFlip::decode(int opcode, Ref<Buffer> buf) {
    if (opcode == 0) {
        flipHorizontal = buf->g1() == 1;
    } else if (opcode == 1) {
        flipVertical = buf->g1() == 1;
    } else if (opcode == 2) {
        monochrome = buf->g1() == 1;
    }
}

JArray<JArray<int>> TextureOpFlip::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        JArray<JArray<int>> srcColor = getChildColorOutput(flipVertical ? Texture::heightMask - row : row, 0);
        JArray<int> srcR = srcColor[0];
        JArray<int> srcB = srcColor[2];
        JArray<int> srcG = srcColor[1];
        JArray<int> destG = output[1];
        JArray<int> destB = output[2];
        JArray<int> destR = output[0];
        int col = 0;
        if (flipHorizontal) {
            for (col = 0; col < Texture::width; col++) {
                destR[col] = srcR[Texture::widthMask - col];
                destG[col] = srcG[Texture::widthMask - col];
                destB[col] = srcB[Texture::widthMask - col];
            }
        } else {
            for (col = 0; col < Texture::width; col++) {
                destR[col] = srcR[col];
                destG[col] = srcG[col];
                destB[col] = srcB[col];
            }
        }
    }
    return output;
}

JArray<int> TextureOpFlip::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        JArray<int> srcRow = getChildMonochromeOutput(0, flipVertical ? Texture::heightMask - row : row);
        if (flipHorizontal) {
            for (int col = 0; col < Texture::width; col++) {
                output[col] = srcRow[Texture::widthMask - col];
            }
        } else {
            ArrayUtils::copy(srcRow, 0, output, 0, Texture::width);
        }
    }
    return output;
}

} // namespace rt4
