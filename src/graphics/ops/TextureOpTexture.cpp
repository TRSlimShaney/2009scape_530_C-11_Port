#include "graphics/ops/TextureOpTexture.h"

#include "core/Buffer.h"
#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "graphics/TextureProvider.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpTexture::TextureOpTexture() : TextureOp(0, false) {
}

Array<Array<int>> TextureOpTexture::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid && loadTexture()) {
        int srcRowOffset = (height == Texture::height ? row : divide(height * row, Texture::height)) * width;
        Array<int> redChannel = output[0];
        Array<int> greenChannel = output[1];
        Array<int> blueChannel = output[2];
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
                pixel = divide(width * i, Texture::width);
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

void TextureOpTexture::decode(int opcode, Ref<Buffer> buffer) {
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
