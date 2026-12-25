#include "rt4/SpriteLoader.h"

#include "rt4/Buffer.h"
#include "rt4/GlAlphaSprite.h"
#include "rt4/GlIndexedSprite.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlSprite.h"
#include "rt4/IndexedSprite.h"
#include "rt4/Js5.h"
#include "rt4/SoftwareAlphaSprite.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> SpriteLoader::innerWidths;
jvm::JArray<int> SpriteLoader::yOffsets;
jvm::JArray<int> SpriteLoader::innerHeights;
jvm::JArray<jvm::JArray<int8_t> > SpriteLoader::pixels;
jvm::JArray<int> SpriteLoader::xOffsets;
jvm::JArray<int> SpriteLoader::palette;
int SpriteLoader::frames;
jvm::JArray<jvm::JArray<int8_t> > SpriteLoader::alpha;
jvm::JArray<bool> SpriteLoader::hasAlpha;
int SpriteLoader::width;
int SpriteLoader::height;

SpriteLoader::SpriteLoader() {
}

SpriteLoader::~SpriteLoader() {
}

jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > SpriteLoader::loadSoftwareIndexedSprites(int fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSoftwareIndexedSprites() : jvm::JArray<jvm::Ref<SoftwareIndexedSprite> >();
}

bool SpriteLoader::decode(jvm::Ref<Js5> js5, int archive, int fileId) {
    jvm::JArray<int8_t> data = js5->fetchFile(fileId, archive);
    if (data == nullptr) {
        return false;
    } else {
        SpriteLoader::decode(data);
        return true;
    }
}

jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > SpriteLoader::createSoftwareIndexedSprites() {
    jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > sprites = jvm::JArray<jvm::Ref<SoftwareIndexedSprite> >(frames);
    for (int i = 0; i < frames; i++) {
        sprites[i] = jvm::jnew<SoftwareIndexedSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], pixels[i], palette);
    }
    clear();
    return sprites;
}

void SpriteLoader::decode(jvm::JArray<int8_t> data) {
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(data);
    buffer->offset = data.length() - 2;
    frames = buffer->g2();
    innerHeights = jvm::JArray<int>(frames);
    innerWidths = jvm::JArray<int>(frames);
    xOffsets = jvm::JArray<int>(frames);
    hasAlpha = jvm::JArray<bool>(frames);
    alpha = jvm::JArray<jvm::JArray<int8_t> >(frames);
    yOffsets = jvm::JArray<int>(frames);
    pixels = jvm::JArray<jvm::JArray<int8_t> >(frames);
    buffer->offset = data.length() - frames * 8 - 7;
    width = buffer->g2();
    height = buffer->g2();
    int paletteSize = (buffer->g1() & 0xFF) + 1;
    int i = 0;
    for (i = 0; i < frames; i++) {
        xOffsets[i] = buffer->g2();
    }
    for (i = 0; i < frames; i++) {
        yOffsets[i] = buffer->g2();
    }
    for (i = 0; i < frames; i++) {
        innerWidths[i] = buffer->g2();
    }
    for (i = 0; i < frames; i++) {
        innerHeights[i] = buffer->g2();
    }
    buffer->offset = data.length() + 3 - frames * 8 - paletteSize * 3 - 7;
    palette = jvm::JArray<int>(paletteSize);
    for (i = 1; i < paletteSize; i++) {
        palette[i] = buffer->g3();
        if (palette[i] == 0) {
            palette[i] = 1;
        }
    }
    buffer->offset = 0;
    for (i = 0; i < frames; i++) {
        int innerWidth = innerWidths[i];
        int innerHeight = innerHeights[i];
        int pixelCount = innerWidth * innerHeight;
        jvm::JArray<int8_t> framePixels = jvm::JArray<int8_t>(pixelCount);
        bool frameHasAlpha = false;
        pixels[i] = framePixels;
        jvm::JArray<int8_t> frameAlpha = jvm::JArray<int8_t>(pixelCount);
        alpha[i] = frameAlpha;
        int flags = buffer->g1();
        int j = 0;
        if ((flags & 0x1) == 0) {
            for (j = 0; j < pixelCount; j++) {
                framePixels[j] = buffer->g1b();
            }
            if ((flags & 0x2) != 0) {
                for (j = 0; j < pixelCount; j++) {
                    int8_t a = frameAlpha[j] = buffer->g1b();
                    frameHasAlpha |= a != -1;
                }
            }
        } else {
            j = 0;
            while (true) {
                int k = 0;
                if (j >= innerWidth) {
                    if ((flags & 0x2) == 0) {
                        break;
                    }
                    j = 0;
                    while (true) {
                        if (j >= innerWidth) {
                            goto readColumns_break1;
                        }
                        for (k = 0; k < innerHeight; k++) {
                            int8_t a = frameAlpha[innerWidth * k + j] = buffer->g1b();
                            frameHasAlpha |= a != -1;
                        }
                        j++;
                    }
                }
                for (k = 0; k < innerHeight; k++) {
                    framePixels[j + k * innerWidth] = buffer->g1b();
                }
                j++;
            }
            readColumns_break1:;
        }
        hasAlpha[i] = frameHasAlpha;
    }
}

void SpriteLoader::clear() {
    innerWidths = nullptr;
    yOffsets = nullptr;
    innerHeights = nullptr;
    pixels = nullptr;
    xOffsets = nullptr;
    palette = nullptr;
}

jvm::JArray<jvm::Ref<Sprite> > SpriteLoader::loadAlphaSprites(int fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createAlphaSprites() : jvm::JArray<jvm::Ref<Sprite> >();
}

jvm::JArray<jvm::Ref<SoftwareSprite> > SpriteLoader::loadSoftwareSprites(int fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSoftwareSprites() : jvm::JArray<jvm::Ref<SoftwareSprite> >();
}

jvm::Ref<SoftwareSprite> SpriteLoader::loadSoftwareSprite(int archive, jvm::Ref<Js5> js5, int fileId) {
    return SpriteLoader::decode(js5, archive, fileId) ? createSingleSoftwareSprite() : jvm::Ref<SoftwareSprite>();
}

jvm::JArray<jvm::Ref<IndexedSprite> > SpriteLoader::loadIndexedSprites(jvm::Ref<Js5> js5, int fileId) {
    return SpriteLoader::decode(js5, 0, fileId) ? createIndexedSprites() : jvm::JArray<jvm::Ref<IndexedSprite> >();
}

jvm::JArray<jvm::Ref<Sprite> > SpriteLoader::loadOpaqueSprites(int fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createOpaqueSprites() : jvm::JArray<jvm::Ref<Sprite> >();
}

jvm::Ref<Sprite> SpriteLoader::loadSprites(int fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSingleSprite() : jvm::Ref<Sprite>();
}

jvm::JArray<jvm::Ref<Sprite> > SpriteLoader::createAlphaSprites() {
    jvm::JArray<jvm::Ref<Sprite> > sprites = jvm::JArray<jvm::Ref<Sprite> >(frames);
    for (int i = 0; i < frames; i++) {
        jvm::JArray<int8_t> framePixels = pixels[i];
        int pixelCount = innerHeights[i] * innerWidths[i];
        if (hasAlpha[i]) {
            jvm::JArray<int> rgbaPixels = jvm::JArray<int>(pixelCount);
            jvm::JArray<int8_t> frameAlpha = alpha[i];
            for (int j = 0; j < pixelCount; j++) {
                rgbaPixels[j] = palette[framePixels[j] & 0xFF] | ((frameAlpha[j] & 0xFF) << 24);
            }
            if (GlRenderer::enabled) {
                sprites[i] = jvm::jnew<GlAlphaSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbaPixels);
            } else {
                sprites[i] = jvm::jnew<SoftwareAlphaSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbaPixels);
            }
        } else {
            jvm::JArray<int> rgbPixels = jvm::JArray<int>(pixelCount);
            for (int j = 0; j < pixelCount; j++) {
                rgbPixels[j] = palette[framePixels[j] & 0xFF];
            }
            if (GlRenderer::enabled) {
                sprites[i] = jvm::jnew<GlSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
            } else {
                sprites[i] = jvm::jnew<SoftwareSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
            }
        }
    }
    clear();
    return sprites;
}

jvm::JArray<jvm::Ref<SoftwareSprite> > SpriteLoader::createSoftwareSprites() {
    jvm::JArray<jvm::Ref<SoftwareSprite> > sprites = jvm::JArray<jvm::Ref<SoftwareSprite> >(frames);
    for (int i = 0; i < frames; i++) {
        int pixelCount = innerHeights[i] * innerWidths[i];
        jvm::JArray<int8_t> framePixels = pixels[i];
        jvm::JArray<int> rgbPixels = jvm::JArray<int>(pixelCount);
        for (int j = 0; j < pixelCount; j++) {
            rgbPixels[j] = palette[framePixels[j] & 0xFF];
        }
        sprites[i] = jvm::jnew<SoftwareSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
    }
    clear();
    return sprites;
}

jvm::Ref<SoftwareSprite> SpriteLoader::createSingleSoftwareSprite() {
    int pixelCount = innerWidths[0] * innerHeights[0];
    jvm::JArray<int8_t> framePixels = pixels[0];
    jvm::JArray<int> rgbPixels = jvm::JArray<int>(pixelCount);
    for (int i = 0; i < pixelCount; i++) {
        rgbPixels[i] = palette[framePixels[i] & 0xFF];
    }
    jvm::Ref<SoftwareSprite> sprite = jvm::jnew<SoftwareSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], rgbPixels);
    clear();
    return sprite;
}

jvm::JArray<jvm::Ref<IndexedSprite> > SpriteLoader::createIndexedSprites() {
    jvm::JArray<jvm::Ref<IndexedSprite> > sprites = jvm::JArray<jvm::Ref<IndexedSprite> >(frames);
    for (int i = 0; i < frames; i++) {
        if (GlRenderer::enabled) {
            sprites[i] = jvm::jnew<GlIndexedSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], pixels[i], palette);
        } else {
            sprites[i] = jvm::jnew<SoftwareIndexedSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], pixels[i], palette);
        }
    }
    clear();
    return sprites;
}

jvm::JArray<jvm::Ref<Sprite> > SpriteLoader::createOpaqueSprites() {
    jvm::JArray<jvm::Ref<Sprite> > sprites = jvm::JArray<jvm::Ref<Sprite> >(frames);
    for (int i = 0; i < frames; i++) {
        int pixelCount = innerWidths[i] * innerHeights[i];
        jvm::JArray<int8_t> framePixels = pixels[i];
        jvm::JArray<int> rgbPixels = jvm::JArray<int>(pixelCount);
        for (int j = 0; j < pixelCount; j++) {
            rgbPixels[j] = palette[framePixels[j] & 0xFF];
        }
        if (GlRenderer::enabled) {
            sprites[i] = jvm::jnew<GlSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
        } else {
            sprites[i] = jvm::jnew<SoftwareSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
        }
    }
    clear();
    return sprites;
}

jvm::Ref<Sprite> SpriteLoader::createSingleSprite() {
    jvm::JArray<int8_t> framePixels = pixels[0];
    int pixelCount = innerWidths[0] * innerHeights[0];
    jvm::JArray<int> rgbPixels = jvm::JArray<int>(pixelCount);
    for (int i = 0; i < pixelCount; i++) {
        rgbPixels[i] = palette[framePixels[i] & 0xFF];
    }
    jvm::Ref<Sprite> sprite;
    if (GlRenderer::enabled) {
        sprite = jvm::jnew<GlSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], rgbPixels);
    } else {
        sprite = jvm::jnew<SoftwareSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], rgbPixels);
    }
    clear();
    return sprite;
}

bool SpriteLoader::decode(jvm::Ref<Js5> js5, int fileId) {
    jvm::JArray<int8_t> data = js5->fetchFile(fileId);
    if (data == nullptr) {
        return false;
    } else {
        SpriteLoader::decode(data);
        return true;
    }
}

jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > SpriteLoader::loadSoftwareIndexedSpritesAutoDetect(int fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, fileId) ? createSoftwareIndexedSprites() : jvm::JArray<jvm::Ref<SoftwareIndexedSprite> >();
}

jvm::Ref<IndexedSprite> SpriteLoader::loadIndexedSpriteAutoDetect(int fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, fileId) ? createSingleIndexedSprite() : jvm::Ref<IndexedSprite>();
}

jvm::Ref<Sprite> SpriteLoader::loadSpriteAutoDetect(jvm::Ref<Js5> js5, int fileId) {
    return SpriteLoader::decode(js5, fileId) ? createSingleSprite() : jvm::Ref<Sprite>();
}

jvm::Ref<IndexedSprite> SpriteLoader::createSingleIndexedSprite() {
    jvm::Ref<IndexedSprite> sprite;
    if (GlRenderer::enabled) {
        sprite = jvm::jnew<GlIndexedSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], pixels[0], palette);
    } else {
        sprite = jvm::jnew<SoftwareIndexedSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], pixels[0], palette);
    }
    clear();
    return sprite;
}

jvm::Ref<SoftwareIndexedSprite> SpriteLoader::loadSoftwareIndexedSprite(int fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSingleSoftwareIndexedSprite() : jvm::Ref<SoftwareIndexedSprite>();
}

jvm::Ref<SoftwareSprite> SpriteLoader::loadSoftwareSpriteAutoDetect(jvm::Ref<Js5> js5, int fileId) {
    return SpriteLoader::decode(js5, fileId) ? createSingleSoftwareSprite() : jvm::Ref<SoftwareSprite>();
}

jvm::Ref<SoftwareIndexedSprite> SpriteLoader::createSingleSoftwareIndexedSprite() {
    jvm::Ref<SoftwareIndexedSprite> sprite = jvm::jnew<SoftwareIndexedSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], pixels[0], palette);
    clear();
    return sprite;
}

} // namespace rt4
