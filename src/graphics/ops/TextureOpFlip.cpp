#include "graphics/ops/TextureOpFlip.h"

#include "core/Arrays.h"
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

Array<Array<int>> TextureOpFlip::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        Array<Array<int>> srcColor = getChildColorOutput(flipVertical ? Texture::heightMask - row : row, 0);
        Array<int> srcR = srcColor[0];
        Array<int> srcB = srcColor[2];
        Array<int> srcG = srcColor[1];
        Array<int> destG = output[1];
        Array<int> destB = output[2];
        Array<int> destR = output[0];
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

Array<int> TextureOpFlip::getMonochromeOutput(int row) {
    Array<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        Array<int> srcRow = getChildMonochromeOutput(0, flipVertical ? Texture::heightMask - row : row);
        if (flipHorizontal) {
            for (int col = 0; col < Texture::width; col++) {
                output[col] = srcRow[Texture::widthMask - col];
            }
        } else {
            copyElements(srcRow, 0, output, 0, Texture::width);
        }
    }
    return output;
}

} // namespace rt4
