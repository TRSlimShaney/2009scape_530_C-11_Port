#include "rt4/TextureOpTexture.h"

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/TextureProvider.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpTexture::TextureOpTexture() : TextureOp(0, false) {
}

TextureOpTexture::~TextureOpTexture() {
}

jvm::JArray<jvm::JArray<int> > TextureOpTexture::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid && loadTexture()) {
        int srcRowOffset = (height == Texture::height ? row : jvm::idiv(height * row, Texture::height)) * width;
        jvm::JArray<int> redChannel = output[0];
        jvm::JArray<int> greenChannel = output[1];
        jvm::JArray<int> blueChannel = output[2];
        int i = 0;
        int pixel = 0;
        if (Texture::width == width) {
            for (i = 0; i < Texture::width; i++) {
                pixel = pixels[srcRowOffset++];
                blueChannel[i] = (pixel & 0xFF) << 4;
                greenChannel[i] = (pixel >> 4) & 0xFF0;
                redChannel[i] = (pixel >> 12) & 0xFF0;
            }
        } else {
            for (i = 0; i < Texture::width; i++) {
                pixel = jvm::idiv(width * i, Texture::width);
                int color = pixels[srcRowOffset + pixel];
                blueChannel[i] = (color & 0xFF) << 4;
                greenChannel[i] = (color >> 4) & 0xFF0;
                redChannel[i] = (color >> 12) & 0xFF0;
            }
        }
    }
    return output;
}

bool TextureOpTexture::loadTexture() {
    if (pixels != nullptr) {
        return true;
    } else if (textureId < 0) {
        return false;
    } else {
        int prevWidth = Texture::width;
        int prevHeight = Texture::height;
        int size = Texture::provider->isLowDetail(textureId) ? 64 : 128;
        pixels = Texture::provider->getPixels(textureId);
        height = size;
        width = size;
        Texture::setSize(prevHeight, prevWidth);
        return pixels != nullptr;
    }
}

void TextureOpTexture::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        textureId = buffer->g2();
    }
}

void TextureOpTexture::clearImageCache() {
    TextureOp::clearImageCache();
    pixels = nullptr;
}

int TextureOpTexture::getRequiredTextureId() {
    return textureId;
}

} // namespace rt4
