#include "graphics/SpriteLoader.h"

#include "cache/Js5.h"
#include "core/Buffer.h"
#include "graphics/GlAlphaSprite.h"
#include "graphics/GlIndexedSprite.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareAlphaSprite.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprite.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Array<int> SpriteLoader::innerWidths;
Array<int> SpriteLoader::yOffsets;
Array<int> SpriteLoader::innerHeights;
Array<Array<int8_t>> SpriteLoader::pixels;
Array<int> SpriteLoader::xOffsets;
Array<int> SpriteLoader::palette;
int SpriteLoader::frames;
Array<Array<int8_t>> SpriteLoader::alpha;
Array<bool> SpriteLoader::hasAlpha;
int SpriteLoader::width;
int SpriteLoader::height;

Array<Ref<SoftwareIndexedSprite>> SpriteLoader::loadSoftwareIndexedSprites(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSoftwareIndexedSprites() : Array<Ref<SoftwareIndexedSprite>>();
}

bool SpriteLoader::decode(Ref<Js5> js5, int archive, int fileId) {
    Array<int8_t> data = js5->fetchFile(fileId, archive);
    if (data == nullptr) {
        return false;
    } else {
        SpriteLoader::decode(data);
        return true;
    }
}

Array<Ref<SoftwareIndexedSprite>> SpriteLoader::createSoftwareIndexedSprites() {
    Array<Ref<SoftwareIndexedSprite>> sprites = Array<Ref<SoftwareIndexedSprite>>(frames);
    for (int i = 0; i < frames; i++) {
        sprites[i] = makeRef<SoftwareIndexedSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], pixels[i], palette);
    }
    clear();
    return sprites;
}

void SpriteLoader::decode(Array<int8_t> data) {
    Ref<Buffer> buffer = makeRef<Buffer>(data);
    buffer->offset = data.length() - 2;
    frames = buffer->g2();
    innerHeights = Array<int>(frames);
    innerWidths = Array<int>(frames);
    xOffsets = Array<int>(frames);
    hasAlpha = Array<bool>(frames);
    alpha = Array<Array<int8_t>>(frames);
    yOffsets = Array<int>(frames);
    pixels = Array<Array<int8_t>>(frames);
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
    palette = Array<int>(paletteSize);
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
        Array<int8_t> framePixels = Array<int8_t>(pixelCount);
        bool frameHasAlpha = false;
        pixels[i] = framePixels;
        Array<int8_t> frameAlpha = Array<int8_t>(pixelCount);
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

Array<Ref<Sprite>> SpriteLoader::loadAlphaSprites(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createAlphaSprites() : Array<Ref<Sprite>>();
}

Array<Ref<SoftwareSprite>> SpriteLoader::loadSoftwareSprites(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSoftwareSprites() : Array<Ref<SoftwareSprite>>();
}

Ref<SoftwareSprite> SpriteLoader::loadSoftwareSprite(int archive, Ref<Js5> js5, int fileId) {
    return SpriteLoader::decode(js5, archive, fileId) ? createSingleSoftwareSprite() : Ref<SoftwareSprite>();
}

Array<Ref<IndexedSprite>> SpriteLoader::loadIndexedSprites(Ref<Js5> js5, int fileId) {
    return SpriteLoader::decode(js5, 0, fileId) ? createIndexedSprites() : Array<Ref<IndexedSprite>>();
}

Array<Ref<Sprite>> SpriteLoader::loadOpaqueSprites(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createOpaqueSprites() : Array<Ref<Sprite>>();
}

Ref<Sprite> SpriteLoader::loadSprites(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSingleSprite() : Ref<Sprite>();
}

Array<Ref<Sprite>> SpriteLoader::createAlphaSprites() {
    Array<Ref<Sprite>> sprites = Array<Ref<Sprite>>(frames);
    for (int i = 0; i < frames; i++) {
        Array<int8_t> framePixels = pixels[i];
        int pixelCount = innerHeights[i] * innerWidths[i];
        if (hasAlpha[i]) {
            Array<int> rgbaPixels = Array<int>(pixelCount);
            Array<int8_t> frameAlpha = alpha[i];
            for (int j = 0; j < pixelCount; j++) {
                rgbaPixels[j] = palette[framePixels[j] & 0xFF] | ((frameAlpha[j] & 0xFF) << 24);
            }
            if (GlRenderer::enabled) {
                sprites[i] = makeRef<GlAlphaSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbaPixels);
            } else {
                sprites[i] = makeRef<SoftwareAlphaSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbaPixels);
            }
        } else {
            Array<int> rgbPixels = Array<int>(pixelCount);
            for (int j = 0; j < pixelCount; j++) {
                rgbPixels[j] = palette[framePixels[j] & 0xFF];
            }
            if (GlRenderer::enabled) {
                sprites[i] = makeRef<GlSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
            } else {
                sprites[i] = makeRef<SoftwareSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
            }
        }
    }
    clear();
    return sprites;
}

Array<Ref<SoftwareSprite>> SpriteLoader::createSoftwareSprites() {
    Array<Ref<SoftwareSprite>> sprites = Array<Ref<SoftwareSprite>>(frames);
    for (int i = 0; i < frames; i++) {
        int pixelCount = innerHeights[i] * innerWidths[i];
        Array<int8_t> framePixels = pixels[i];
        Array<int> rgbPixels = Array<int>(pixelCount);
        for (int j = 0; j < pixelCount; j++) {
            rgbPixels[j] = palette[framePixels[j] & 0xFF];
        }
        sprites[i] = makeRef<SoftwareSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
    }
    clear();
    return sprites;
}

Ref<SoftwareSprite> SpriteLoader::createSingleSoftwareSprite() {
    int pixelCount = innerWidths[0] * innerHeights[0];
    Array<int8_t> framePixels = pixels[0];
    Array<int> rgbPixels = Array<int>(pixelCount);
    for (int i = 0; i < pixelCount; i++) {
        rgbPixels[i] = palette[framePixels[i] & 0xFF];
    }
    Ref<SoftwareSprite> sprite = makeRef<SoftwareSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], rgbPixels);
    clear();
    return sprite;
}

Array<Ref<IndexedSprite>> SpriteLoader::createIndexedSprites() {
    Array<Ref<IndexedSprite>> sprites = Array<Ref<IndexedSprite>>(frames);
    for (int i = 0; i < frames; i++) {
        if (GlRenderer::enabled) {
            sprites[i] = makeRef<GlIndexedSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], pixels[i], palette);
        } else {
            sprites[i] = makeRef<SoftwareIndexedSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], pixels[i], palette);
        }
    }
    clear();
    return sprites;
}

Array<Ref<Sprite>> SpriteLoader::createOpaqueSprites() {
    Array<Ref<Sprite>> sprites = Array<Ref<Sprite>>(frames);
    for (int i = 0; i < frames; i++) {
        int pixelCount = innerWidths[i] * innerHeights[i];
        Array<int8_t> framePixels = pixels[i];
        Array<int> rgbPixels = Array<int>(pixelCount);
        for (int j = 0; j < pixelCount; j++) {
            rgbPixels[j] = palette[framePixels[j] & 0xFF];
        }
        if (GlRenderer::enabled) {
            sprites[i] = makeRef<GlSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
        } else {
            sprites[i] = makeRef<SoftwareSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
        }
    }
    clear();
    return sprites;
}

Ref<Sprite> SpriteLoader::createSingleSprite() {
    Array<int8_t> framePixels = pixels[0];
    int pixelCount = innerWidths[0] * innerHeights[0];
    Array<int> rgbPixels = Array<int>(pixelCount);
    for (int i = 0; i < pixelCount; i++) {
        rgbPixels[i] = palette[framePixels[i] & 0xFF];
    }
    Ref<Sprite> sprite;
    if (GlRenderer::enabled) {
        sprite = makeRef<GlSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], rgbPixels);
    } else {
        sprite = makeRef<SoftwareSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], rgbPixels);
    }
    clear();
    return sprite;
}

bool SpriteLoader::decode(Ref<Js5> js5, int fileId) {
    Array<int8_t> data = js5->fetchFile(fileId);
    if (data == nullptr) {
        return false;
    } else {
        SpriteLoader::decode(data);
        return true;
    }
}

Array<Ref<SoftwareIndexedSprite>> SpriteLoader::loadSoftwareIndexedSpritesAutoDetect(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, fileId) ? createSoftwareIndexedSprites() : Array<Ref<SoftwareIndexedSprite>>();
}

Ref<IndexedSprite> SpriteLoader::loadIndexedSpriteAutoDetect(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, fileId) ? createSingleIndexedSprite() : Ref<IndexedSprite>();
}

Ref<Sprite> SpriteLoader::loadSpriteAutoDetect(Ref<Js5> js5, int fileId) {
    return SpriteLoader::decode(js5, fileId) ? createSingleSprite() : Ref<Sprite>();
}

Ref<IndexedSprite> SpriteLoader::createSingleIndexedSprite() {
    Ref<IndexedSprite> sprite;
    if (GlRenderer::enabled) {
        sprite = makeRef<GlIndexedSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], pixels[0], palette);
    } else {
        sprite = makeRef<SoftwareIndexedSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], pixels[0], palette);
    }
    clear();
    return sprite;
}

Ref<SoftwareIndexedSprite> SpriteLoader::loadSoftwareIndexedSprite(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSingleSoftwareIndexedSprite() : Ref<SoftwareIndexedSprite>();
}

Ref<SoftwareSprite> SpriteLoader::loadSoftwareSpriteAutoDetect(Ref<Js5> js5, int fileId) {
    return SpriteLoader::decode(js5, fileId) ? createSingleSoftwareSprite() : Ref<SoftwareSprite>();
}

Ref<SoftwareIndexedSprite> SpriteLoader::createSingleSoftwareIndexedSprite() {
    Ref<SoftwareIndexedSprite> sprite = makeRef<SoftwareIndexedSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], pixels[0], palette);
    clear();
    return sprite;
}

} // namespace rt4
