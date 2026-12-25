#include "rt4/TextureOpSprite.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/SpriteLoader.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpSprite::TextureOpSprite() : TextureOp(0, false) {
}

TextureOpSprite::~TextureOpSprite() {
}

bool TextureOpSprite::loadSprite() {
    if (pixels != nullptr) {
        return true;
    } else if (spriteId < 0) {
        return false;
    } else {
        Ref<SoftwareSprite> sprite = Texture::spriteGroupId < 0 ? SpriteLoader::loadSoftwareSpriteAutoDetect(Texture::spritesArchive, spriteId) : SpriteLoader::loadSoftwareSprite(spriteId, Texture::spritesArchive, Texture::spriteGroupId);
        sprite->trim();
        height = sprite->height;
        width = sprite->width;
        pixels = sprite->pixels;
        return true;
    }
}

int TextureOpSprite::getRequiredSpriteId() {
    return spriteId;
}

JArray<JArray<int>> TextureOpSprite::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid && loadSprite()) {
        JArray<int> redChannel = output[0];
        JArray<int> greenChannel = output[1];
        JArray<int> blueChannel = output[2];
        int srcRowOffset = (height == Texture::height ? row : jvm::idiv(height * row, Texture::height)) * width;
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

void TextureOpSprite::decode(int opcode, Ref<Buffer> buffer) {
    if (opcode == 0) {
        spriteId = buffer->g2();
    }
}

void TextureOpSprite::clearImageCache() {
    TextureOp::clearImageCache();
    pixels = nullptr;
}

} // namespace rt4
