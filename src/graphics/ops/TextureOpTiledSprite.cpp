#include "graphics/ops/TextureOpTiledSprite.h"

#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOpSprite.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Array<Array<int>> TextureOpTiledSprite::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid && loadSprite()) {
        Array<int> redChannel = output[0];
        int srcRowOffset = modulo(row, height) * height;
        Array<int> greenChannel = output[1];
        Array<int> blueChannel = output[2];
        for (int i = 0; i < Texture::width; i++) {
            int pixel = pixels[srcRowOffset + modulo(i, width)];
            blueChannel[i] = (pixel & 0xFF) << 4;
            greenChannel[i] = (pixel >> 4) & 0xFF0;
            redChannel[i] = (pixel >> 12) & 0xFF0;
        }
    }
    return output;
}

} // namespace rt4
