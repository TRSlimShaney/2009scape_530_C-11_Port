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

JArray<int> SpriteLoader::innerWidths;
JArray<int> SpriteLoader::yOffsets;
JArray<int> SpriteLoader::innerHeights;
JArray<JArray<int8_t>> SpriteLoader::pixels;
JArray<int> SpriteLoader::xOffsets;
JArray<int> SpriteLoader::palette;
int SpriteLoader::frames;
JArray<JArray<int8_t>> SpriteLoader::alpha;
JArray<bool> SpriteLoader::hasAlpha;
int SpriteLoader::width;
int SpriteLoader::height;

SpriteLoader::SpriteLoader() {
}

SpriteLoader::~SpriteLoader() {
}

JArray<Ref<SoftwareIndexedSprite>> SpriteLoader::loadSoftwareIndexedSprites(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSoftwareIndexedSprites() : JArray<Ref<SoftwareIndexedSprite>>();
}

bool SpriteLoader::decode(Ref<Js5> js5, int archive, int fileId) {
    JArray<int8_t> data = js5->fetchFile(fileId, archive);
    if (data == nullptr) {
        return false;
    } else {
        SpriteLoader::decode(data);
        return true;
    }
}

JArray<Ref<SoftwareIndexedSprite>> SpriteLoader::createSoftwareIndexedSprites() {
    JArray<Ref<SoftwareIndexedSprite>> sprites = JArray<Ref<SoftwareIndexedSprite>>(frames);
    for (int i = 0; i < frames; i++) {
        sprites[i] = jnew<SoftwareIndexedSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], pixels[i], palette);
    }
    clear();
    return sprites;
}

void SpriteLoader::decode(JArray<int8_t> data) {
    Ref<Buffer> buffer = jnew<Buffer>(data);
    buffer->offset = data.length() - 2;
    frames = buffer->g2();
    innerHeights = JArray<int>(frames);
    innerWidths = JArray<int>(frames);
    xOffsets = JArray<int>(frames);
    hasAlpha = JArray<bool>(frames);
    alpha = JArray<JArray<int8_t>>(frames);
    yOffsets = JArray<int>(frames);
    pixels = JArray<JArray<int8_t>>(frames);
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
    palette = JArray<int>(paletteSize);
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
        JArray<int8_t> framePixels = JArray<int8_t>(pixelCount);
        bool frameHasAlpha = false;
        pixels[i] = framePixels;
        JArray<int8_t> frameAlpha = JArray<int8_t>(pixelCount);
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

JArray<Ref<Sprite>> SpriteLoader::loadAlphaSprites(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createAlphaSprites() : JArray<Ref<Sprite>>();
}

JArray<Ref<SoftwareSprite>> SpriteLoader::loadSoftwareSprites(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSoftwareSprites() : JArray<Ref<SoftwareSprite>>();
}

Ref<SoftwareSprite> SpriteLoader::loadSoftwareSprite(int archive, Ref<Js5> js5, int fileId) {
    return SpriteLoader::decode(js5, archive, fileId) ? createSingleSoftwareSprite() : Ref<SoftwareSprite>();
}

JArray<Ref<IndexedSprite>> SpriteLoader::loadIndexedSprites(Ref<Js5> js5, int fileId) {
    return SpriteLoader::decode(js5, 0, fileId) ? createIndexedSprites() : JArray<Ref<IndexedSprite>>();
}

JArray<Ref<Sprite>> SpriteLoader::loadOpaqueSprites(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createOpaqueSprites() : JArray<Ref<Sprite>>();
}

Ref<Sprite> SpriteLoader::loadSprites(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? createSingleSprite() : Ref<Sprite>();
}

JArray<Ref<Sprite>> SpriteLoader::createAlphaSprites() {
    JArray<Ref<Sprite>> sprites = JArray<Ref<Sprite>>(frames);
    for (int i = 0; i < frames; i++) {
        JArray<int8_t> framePixels = pixels[i];
        int pixelCount = innerHeights[i] * innerWidths[i];
        if (hasAlpha[i]) {
            JArray<int> rgbaPixels = JArray<int>(pixelCount);
            JArray<int8_t> frameAlpha = alpha[i];
            for (int j = 0; j < pixelCount; j++) {
                rgbaPixels[j] = palette[framePixels[j] & 0xFF] | ((frameAlpha[j] & 0xFF) << 24);
            }
            if (GlRenderer::enabled) {
                sprites[i] = jnew<GlAlphaSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbaPixels);
            } else {
                sprites[i] = jnew<SoftwareAlphaSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbaPixels);
            }
        } else {
            JArray<int> rgbPixels = JArray<int>(pixelCount);
            for (int j = 0; j < pixelCount; j++) {
                rgbPixels[j] = palette[framePixels[j] & 0xFF];
            }
            if (GlRenderer::enabled) {
                sprites[i] = jnew<GlSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
            } else {
                sprites[i] = jnew<SoftwareSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
            }
        }
    }
    clear();
    return sprites;
}

JArray<Ref<SoftwareSprite>> SpriteLoader::createSoftwareSprites() {
    JArray<Ref<SoftwareSprite>> sprites = JArray<Ref<SoftwareSprite>>(frames);
    for (int i = 0; i < frames; i++) {
        int pixelCount = innerHeights[i] * innerWidths[i];
        JArray<int8_t> framePixels = pixels[i];
        JArray<int> rgbPixels = JArray<int>(pixelCount);
        for (int j = 0; j < pixelCount; j++) {
            rgbPixels[j] = palette[framePixels[j] & 0xFF];
        }
        sprites[i] = jnew<SoftwareSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
    }
    clear();
    return sprites;
}

Ref<SoftwareSprite> SpriteLoader::createSingleSoftwareSprite() {
    int pixelCount = innerWidths[0] * innerHeights[0];
    JArray<int8_t> framePixels = pixels[0];
    JArray<int> rgbPixels = JArray<int>(pixelCount);
    for (int i = 0; i < pixelCount; i++) {
        rgbPixels[i] = palette[framePixels[i] & 0xFF];
    }
    Ref<SoftwareSprite> sprite = jnew<SoftwareSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], rgbPixels);
    clear();
    return sprite;
}

JArray<Ref<IndexedSprite>> SpriteLoader::createIndexedSprites() {
    JArray<Ref<IndexedSprite>> sprites = JArray<Ref<IndexedSprite>>(frames);
    for (int i = 0; i < frames; i++) {
        if (GlRenderer::enabled) {
            sprites[i] = jnew<GlIndexedSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], pixels[i], palette);
        } else {
            sprites[i] = jnew<SoftwareIndexedSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], pixels[i], palette);
        }
    }
    clear();
    return sprites;
}

JArray<Ref<Sprite>> SpriteLoader::createOpaqueSprites() {
    JArray<Ref<Sprite>> sprites = JArray<Ref<Sprite>>(frames);
    for (int i = 0; i < frames; i++) {
        int pixelCount = innerWidths[i] * innerHeights[i];
        JArray<int8_t> framePixels = pixels[i];
        JArray<int> rgbPixels = JArray<int>(pixelCount);
        for (int j = 0; j < pixelCount; j++) {
            rgbPixels[j] = palette[framePixels[j] & 0xFF];
        }
        if (GlRenderer::enabled) {
            sprites[i] = jnew<GlSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
        } else {
            sprites[i] = jnew<SoftwareSprite>(width, height, xOffsets[i], yOffsets[i], innerWidths[i], innerHeights[i], rgbPixels);
        }
    }
    clear();
    return sprites;
}

Ref<Sprite> SpriteLoader::createSingleSprite() {
    JArray<int8_t> framePixels = pixels[0];
    int pixelCount = innerWidths[0] * innerHeights[0];
    JArray<int> rgbPixels = JArray<int>(pixelCount);
    for (int i = 0; i < pixelCount; i++) {
        rgbPixels[i] = palette[framePixels[i] & 0xFF];
    }
    Ref<Sprite> sprite;
    if (GlRenderer::enabled) {
        sprite = jnew<GlSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], rgbPixels);
    } else {
        sprite = jnew<SoftwareSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], rgbPixels);
    }
    clear();
    return sprite;
}

bool SpriteLoader::decode(Ref<Js5> js5, int fileId) {
    JArray<int8_t> data = js5->fetchFile(fileId);
    if (data == nullptr) {
        return false;
    } else {
        SpriteLoader::decode(data);
        return true;
    }
}

JArray<Ref<SoftwareIndexedSprite>> SpriteLoader::loadSoftwareIndexedSpritesAutoDetect(int fileId, Ref<Js5> js5) {
    return SpriteLoader::decode(js5, fileId) ? createSoftwareIndexedSprites() : JArray<Ref<SoftwareIndexedSprite>>();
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
        sprite = jnew<GlIndexedSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], pixels[0], palette);
    } else {
        sprite = jnew<SoftwareIndexedSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], pixels[0], palette);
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
    Ref<SoftwareIndexedSprite> sprite = jnew<SoftwareIndexedSprite>(width, height, xOffsets[0], yOffsets[0], innerWidths[0], innerHeights[0], pixels[0], palette);
    clear();
    return sprite;
}

} // namespace rt4
