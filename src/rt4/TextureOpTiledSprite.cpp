#include "rt4/TextureOpTiledSprite.h"

#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOpSprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpTiledSprite::TextureOpTiledSprite() {
}

TextureOpTiledSprite::~TextureOpTiledSprite() {
}

jvm::JArray<jvm::JArray<int> > TextureOpTiledSprite::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid && loadSprite()) {
        jvm::JArray<int> redChannel = output[0];
        int srcRowOffset = jvm::irem(row, height) * height;
        jvm::JArray<int> greenChannel = output[1];
        jvm::JArray<int> blueChannel = output[2];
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
