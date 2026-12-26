#include "graphics/ops/PictureOps.h"

#include "cache/Js5.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/SpriteLoader.h"
#include "graphics/TextureProvider.h"

namespace rt4 {

void PictureOp::end() {
    TextureOp::end();
    picture = Picture();
}

int PictureOp::sourceX(int x) const { return x * picture.width / size().width; }
int PictureOp::sourceRow(int y) const { return y * picture.height / size().height * picture.width; }

void PictureOp::draw(int y, int* const out[3]) {
    if (picture.pixels == nullptr) picture = load();
    if (picture.pixels == nullptr) return;
    const int row = sourceRow(y);
    for (int i = 0; i < size().width; i++) {
        const int color = picture.pixels[row + sourceX(i)];
        out[0][i] = red4096(color);
        out[1][i] = green4096(color);
        out[2][i] = blue4096(color);
    }
}

void SpriteOp::decode(int parameter, Buffer& data) {
    if (parameter == 0) spriteId_ = data.g2();
}

PictureOp::Picture SpriteOp::load() {
    Picture loaded;
    if (spriteId_ < 0) return loaded;
    const Ref<SoftwareSprite> sprite = SpriteLoader::loadSoftwareSpriteAutoDetect(*sprites, spriteId_);
    sprite->trim();
    loaded.pixels = sprite->pixels;
    loaded.width = sprite->width;
    loaded.height = sprite->height;
    return loaded;
}

int TiledSpriteOp::sourceX(int x) const { return modulo(x, picture.width); }
int TiledSpriteOp::sourceRow(int y) const { return modulo(y, picture.height) * picture.height; }  // right for squares only, as in the original

void TexturePictureOp::decode(int parameter, Buffer& data) {
    if (parameter == 0) textureId_ = data.g2();
}

PictureOp::Picture TexturePictureOp::load() {
    Picture loaded;
    if (textureId_ < 0) return loaded;
    loaded.width = loaded.height = (*textures)->isLowDetail(textureId_) ? 64 : 128;
    loaded.pixels = (*textures)->getPixels(textureId_);
    return loaded;
}

TextureOp* createPictureOp(int type) {
    switch (type) {
        case 18: return new TiledSpriteOp();
        case 36: return new TexturePictureOp();
        case 39: return new SpriteOp();
        default: return nullptr;
    }
}

} // namespace rt4
