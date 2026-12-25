#include "rt4/TextureOpTiledSprite.h"

#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOpSprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpTiledSprite::TextureOpTiledSprite() {
}

TextureOpTiledSprite::~TextureOpTiledSprite() {
}

JArray<JArray<int>> TextureOpTiledSprite::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid && loadSprite()) {
        JArray<int> redChannel = output[0];
        int srcRowOffset = jvm::irem(row, height) * height;
        JArray<int> greenChannel = output[1];
        JArray<int> blueChannel = output[2];
        for (int i = 0; i < Texture::width; i++) {
            int pixel = pixels[srcRowOffset + jvm::irem(i, width)];
            blueChannel[i] = (pixel & 0xFF) << 4;
            greenChannel[i] = (pixel >> 4) & 0xFF0;
            redChannel[i] = (pixel >> 12) & 0xFF0;
        }
    }
    return output;
}

} // namespace rt4
