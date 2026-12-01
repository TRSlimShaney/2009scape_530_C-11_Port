// rt4/SpriteLoader.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- SpriteLoader ----------------------------------------------------------

jvm::JArray<jint> SpriteLoader::innerWidths;
jvm::JArray<jint> SpriteLoader::yOffsets;
jvm::JArray<jint> SpriteLoader::innerHeights;
jvm::JArray<jvm::JArray<jbyte> > SpriteLoader::pixels;
jvm::JArray<jint> SpriteLoader::xOffsets;
jvm::JArray<jint> SpriteLoader::palette;
jint SpriteLoader::frames;
jvm::JArray<jvm::JArray<jbyte> > SpriteLoader::alpha;
jvm::JArray<jboolean> SpriteLoader::hasAlpha;
jint SpriteLoader::width;
jint SpriteLoader::height;

SpriteLoader::SpriteLoader() {
}

SpriteLoader::~SpriteLoader() {
}

// client!cg.a (ZILclient!ve;I)[Lclient!ek;
jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > SpriteLoader::loadSoftwareIndexedSprites(jint fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? SpriteLoader::createSoftwareIndexedSprites() : jvm::JArray<jvm::Ref<SoftwareIndexedSprite> >();
}

// client!ta.a (Lclient!ve;III)Z
jboolean SpriteLoader::decode(jvm::Ref<Js5> js5, jint archive, jint fileId) {
    jvm::JArray<jbyte> data = js5->fetchFile(fileId, archive);
    if (data == nullptr) {
        return false;
    } else {
        SpriteLoader::decode(data);
        return true;
    }
}

// client!jg.a (I)[Lclient!ek;
jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > SpriteLoader::createSoftwareIndexedSprites() {
    jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > sprites = jvm::JArray<jvm::Ref<SoftwareIndexedSprite> >(SpriteLoader::frames);
    for (jint i = 0; i < SpriteLoader::frames; i++) {
        sprites[i] = jvm::jnew<SoftwareIndexedSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[i], SpriteLoader::yOffsets[i], SpriteLoader::innerWidths[i], SpriteLoader::innerHeights[i], SpriteLoader::pixels[i], SpriteLoader::palette);
    }
    SpriteLoader::clear();
    return sprites;
}

// client!gk.a ([BI)V
void SpriteLoader::decode(jvm::JArray<jbyte> data) {
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(data);
    buffer->offset = data.length() - 2;
    SpriteLoader::frames = buffer->g2();
    SpriteLoader::innerHeights = jvm::JArray<jint>(SpriteLoader::frames);
    SpriteLoader::innerWidths = jvm::JArray<jint>(SpriteLoader::frames);
    SpriteLoader::xOffsets = jvm::JArray<jint>(SpriteLoader::frames);
    SpriteLoader::hasAlpha = jvm::JArray<jboolean>(SpriteLoader::frames);
    SpriteLoader::alpha = jvm::JArray<jvm::JArray<jbyte> >(SpriteLoader::frames);
    SpriteLoader::yOffsets = jvm::JArray<jint>(SpriteLoader::frames);
    SpriteLoader::pixels = jvm::JArray<jvm::JArray<jbyte> >(SpriteLoader::frames);
    buffer->offset = data.length() - SpriteLoader::frames * 8 - 7;
    SpriteLoader::width = buffer->g2();
    SpriteLoader::height = buffer->g2();
    jint paletteSize = (buffer->g1() & 0xFF) + 1;
    jint i = 0;
    for (i = 0; i < SpriteLoader::frames; i++) {
        SpriteLoader::xOffsets[i] = buffer->g2();
    }
    for (i = 0; i < SpriteLoader::frames; i++) {
        SpriteLoader::yOffsets[i] = buffer->g2();
    }
    for (i = 0; i < SpriteLoader::frames; i++) {
        SpriteLoader::innerWidths[i] = buffer->g2();
    }
    for (i = 0; i < SpriteLoader::frames; i++) {
        SpriteLoader::innerHeights[i] = buffer->g2();
    }
    buffer->offset = data.length() + 3 - SpriteLoader::frames * 8 - paletteSize * 3 - 7;
    SpriteLoader::palette = jvm::JArray<jint>(paletteSize);
    for (i = 1; i < paletteSize; i++) {
        SpriteLoader::palette[i] = buffer->g3();
        if (SpriteLoader::palette[i] == 0) {
            SpriteLoader::palette[i] = 1;
        }
    }
    buffer->offset = 0;
    for (i = 0; i < SpriteLoader::frames; i++) {
        jint innerWidth = SpriteLoader::innerWidths[i];
        jint innerHeight = SpriteLoader::innerHeights[i];
        jint pixelCount = innerWidth * innerHeight;
        jvm::JArray<jbyte> framePixels = jvm::JArray<jbyte>(pixelCount);
        jboolean frameHasAlpha = false;
        SpriteLoader::pixels[i] = framePixels;
        jvm::JArray<jbyte> frameAlpha = jvm::JArray<jbyte>(pixelCount);
        SpriteLoader::alpha[i] = frameAlpha;
        jint flags = buffer->g1();
        jint j = 0;
        if ((flags & 0x1) == 0) {
            for (j = 0; j < pixelCount; j++) {
                framePixels[j] = buffer->g1b();
            }
            if ((flags & 0x2) != 0) {
                for (j = 0; j < pixelCount; j++) {
                    jbyte a = frameAlpha[j] = buffer->g1b();
                    frameHasAlpha |= a != -1;
                }
            }
        } else {
            j = 0;
            while (true) {
                jint k = 0;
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
                            jbyte a = frameAlpha[innerWidth * k + j] = buffer->g1b();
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
        SpriteLoader::hasAlpha[i] = frameHasAlpha;
    }
}

// client!g.a (B)V
void SpriteLoader::clear() {
    SpriteLoader::innerWidths = nullptr;
    SpriteLoader::yOffsets = nullptr;
    SpriteLoader::innerHeights = nullptr;
    SpriteLoader::pixels = nullptr;
    SpriteLoader::xOffsets = nullptr;
    SpriteLoader::palette = nullptr;
}

// client!ra.a (IBILclient!ve;)[Lclient!qf;
jvm::JArray<jvm::Ref<Sprite> > SpriteLoader::loadAlphaSprites(jint fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? SpriteLoader::createAlphaSprites() : jvm::JArray<jvm::Ref<Sprite> >();
}

// client!vj.a (IIILclient!ve;)[Lclient!mm;
jvm::JArray<jvm::Ref<SoftwareSprite> > SpriteLoader::loadSoftwareSprites(jint fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? SpriteLoader::createSoftwareSprites() : jvm::JArray<jvm::Ref<SoftwareSprite> >();
}

// client!gd.a (ILclient!ve;II)Lclient!mm;
jvm::Ref<SoftwareSprite> SpriteLoader::loadSoftwareSprite(jint archive, jvm::Ref<Js5> js5, jint fileId) {
    return SpriteLoader::decode(js5, archive, fileId) ? SpriteLoader::createSingleSoftwareSprite() : jvm::Ref<SoftwareSprite>();
}

// client!lg.a (Lclient!ve;BII)[Lclient!ok;
jvm::JArray<jvm::Ref<IndexedSprite> > SpriteLoader::loadIndexedSprites(jvm::Ref<Js5> js5, jint fileId) {
    return SpriteLoader::decode(js5, 0, fileId) ? SpriteLoader::createIndexedSprites() : jvm::JArray<jvm::Ref<IndexedSprite> >();
}

// client!kd.a (IIILclient!ve;)[Lclient!qf;
jvm::JArray<jvm::Ref<Sprite> > SpriteLoader::loadOpaqueSprites(jint fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? SpriteLoader::createOpaqueSprites() : jvm::JArray<jvm::Ref<Sprite> >();
}

// client!lk.a (IIBLclient!ve;)Lclient!qf;
jvm::Ref<Sprite> SpriteLoader::loadSprites(jint fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? SpriteLoader::createSingleSprite() : jvm::Ref<Sprite>();
}

// client!re.b (I)[Lclient!qf;
jvm::JArray<jvm::Ref<Sprite> > SpriteLoader::createAlphaSprites() {
    jvm::JArray<jvm::Ref<Sprite> > sprites = jvm::JArray<jvm::Ref<Sprite> >(SpriteLoader::frames);
    for (jint i = 0; i < SpriteLoader::frames; i++) {
        jvm::JArray<jbyte> framePixels = SpriteLoader::pixels[i];
        jint pixelCount = SpriteLoader::innerHeights[i] * SpriteLoader::innerWidths[i];
        if (SpriteLoader::hasAlpha[i]) {
            jvm::JArray<jint> rgbaPixels = jvm::JArray<jint>(pixelCount);
            jvm::JArray<jbyte> frameAlpha = SpriteLoader::alpha[i];
            for (jint j = 0; j < pixelCount; j++) {
                rgbaPixels[j] = SpriteLoader::palette[framePixels[j] & 0xFF] | ((frameAlpha[j] & 0xFF) << 24);
            }
            if (GlRenderer::enabled) {
                sprites[i] = jvm::jnew<GlAlphaSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[i], SpriteLoader::yOffsets[i], SpriteLoader::innerWidths[i], SpriteLoader::innerHeights[i], rgbaPixels);
            } else {
                sprites[i] = jvm::jnew<SoftwareAlphaSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[i], SpriteLoader::yOffsets[i], SpriteLoader::innerWidths[i], SpriteLoader::innerHeights[i], rgbaPixels);
            }
        } else {
            jvm::JArray<jint> rgbPixels = jvm::JArray<jint>(pixelCount);
            for (jint j = 0; j < pixelCount; j++) {
                rgbPixels[j] = SpriteLoader::palette[framePixels[j] & 0xFF];
            }
            if (GlRenderer::enabled) {
                sprites[i] = jvm::jnew<GlSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[i], SpriteLoader::yOffsets[i], SpriteLoader::innerWidths[i], SpriteLoader::innerHeights[i], rgbPixels);
            } else {
                sprites[i] = jvm::jnew<SoftwareSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[i], SpriteLoader::yOffsets[i], SpriteLoader::innerWidths[i], SpriteLoader::innerHeights[i], rgbPixels);
            }
        }
    }
    SpriteLoader::clear();
    return sprites;
}

// client!bd.a (Z)[Lclient!mm;
jvm::JArray<jvm::Ref<SoftwareSprite> > SpriteLoader::createSoftwareSprites() {
    jvm::JArray<jvm::Ref<SoftwareSprite> > sprites = jvm::JArray<jvm::Ref<SoftwareSprite> >(SpriteLoader::frames);
    for (jint i = 0; i < SpriteLoader::frames; i++) {
        jint pixelCount = SpriteLoader::innerHeights[i] * SpriteLoader::innerWidths[i];
        jvm::JArray<jbyte> framePixels = SpriteLoader::pixels[i];
        jvm::JArray<jint> rgbPixels = jvm::JArray<jint>(pixelCount);
        for (jint j = 0; j < pixelCount; j++) {
            rgbPixels[j] = SpriteLoader::palette[framePixels[j] & 0xFF];
        }
        sprites[i] = jvm::jnew<SoftwareSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[i], SpriteLoader::yOffsets[i], SpriteLoader::innerWidths[i], SpriteLoader::innerHeights[i], rgbPixels);
    }
    SpriteLoader::clear();
    return sprites;
}

// client!pl.a (I)Lclient!mm;
jvm::Ref<SoftwareSprite> SpriteLoader::createSingleSoftwareSprite() {
    jint pixelCount = SpriteLoader::innerWidths[0] * SpriteLoader::innerHeights[0];
    jvm::JArray<jbyte> framePixels = SpriteLoader::pixels[0];
    jvm::JArray<jint> rgbPixels = jvm::JArray<jint>(pixelCount);
    for (jint i = 0; i < pixelCount; i++) {
        rgbPixels[i] = SpriteLoader::palette[framePixels[i] & 0xFF];
    }
    jvm::Ref<SoftwareSprite> sprite = jvm::jnew<SoftwareSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[0], SpriteLoader::yOffsets[0], SpriteLoader::innerWidths[0], SpriteLoader::innerHeights[0], rgbPixels);
    SpriteLoader::clear();
    return sprite;
}

// client!ui.h (I)[Lclient!ok;
jvm::JArray<jvm::Ref<IndexedSprite> > SpriteLoader::createIndexedSprites() {
    jvm::JArray<jvm::Ref<IndexedSprite> > sprites = jvm::JArray<jvm::Ref<IndexedSprite> >(SpriteLoader::frames);
    for (jint i = 0; i < SpriteLoader::frames; i++) {
        if (GlRenderer::enabled) {
            sprites[i] = jvm::jnew<GlIndexedSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[i], SpriteLoader::yOffsets[i], SpriteLoader::innerWidths[i], SpriteLoader::innerHeights[i], SpriteLoader::pixels[i], SpriteLoader::palette);
        } else {
            sprites[i] = jvm::jnew<SoftwareIndexedSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[i], SpriteLoader::yOffsets[i], SpriteLoader::innerWidths[i], SpriteLoader::innerHeights[i], SpriteLoader::pixels[i], SpriteLoader::palette);
        }
    }
    SpriteLoader::clear();
    return sprites;
}

// client!cj.a (I)[Lclient!qf;
jvm::JArray<jvm::Ref<Sprite> > SpriteLoader::createOpaqueSprites() {
    jvm::JArray<jvm::Ref<Sprite> > sprites = jvm::JArray<jvm::Ref<Sprite> >(SpriteLoader::frames);
    for (jint i = 0; i < SpriteLoader::frames; i++) {
        jint pixelCount = SpriteLoader::innerWidths[i] * SpriteLoader::innerHeights[i];
        jvm::JArray<jbyte> framePixels = SpriteLoader::pixels[i];
        jvm::JArray<jint> rgbPixels = jvm::JArray<jint>(pixelCount);
        for (jint j = 0; j < pixelCount; j++) {
            rgbPixels[j] = SpriteLoader::palette[framePixels[j] & 0xFF];
        }
        if (GlRenderer::enabled) {
            sprites[i] = jvm::jnew<GlSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[i], SpriteLoader::yOffsets[i], SpriteLoader::innerWidths[i], SpriteLoader::innerHeights[i], rgbPixels);
        } else {
            sprites[i] = jvm::jnew<SoftwareSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[i], SpriteLoader::yOffsets[i], SpriteLoader::innerWidths[i], SpriteLoader::innerHeights[i], rgbPixels);
        }
    }
    SpriteLoader::clear();
    return sprites;
}

// client!gi.b (I)Lclient!qf;
jvm::Ref<Sprite> SpriteLoader::createSingleSprite() {
    jvm::JArray<jbyte> framePixels = SpriteLoader::pixels[0];
    jint pixelCount = SpriteLoader::innerWidths[0] * SpriteLoader::innerHeights[0];
    jvm::JArray<jint> rgbPixels = jvm::JArray<jint>(pixelCount);
    for (jint i = 0; i < pixelCount; i++) {
        rgbPixels[i] = SpriteLoader::palette[framePixels[i] & 0xFF];
    }
    jvm::Ref<Sprite> sprite;
    if (GlRenderer::enabled) {
        sprite = jvm::jnew<GlSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[0], SpriteLoader::yOffsets[0], SpriteLoader::innerWidths[0], SpriteLoader::innerHeights[0], rgbPixels);
    } else {
        sprite = jvm::jnew<SoftwareSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[0], SpriteLoader::yOffsets[0], SpriteLoader::innerWidths[0], SpriteLoader::innerHeights[0], rgbPixels);
    }
    SpriteLoader::clear();
    return sprite;
}

// client!uj.a (BLclient!ve;I)Z
jboolean SpriteLoader::decode(jvm::Ref<Js5> js5, jint fileId) {
    jvm::JArray<jbyte> data = js5->fetchFile(fileId);
    if (data == nullptr) {
        return false;
    } else {
        SpriteLoader::decode(data);
        return true;
    }
}

// client!ml.a (BILclient!ve;)[Lclient!ek;
jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > SpriteLoader::loadSoftwareIndexedSpritesAutoDetect(jint fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, fileId) ? SpriteLoader::createSoftwareIndexedSprites() : jvm::JArray<jvm::Ref<SoftwareIndexedSprite> >();
}

// client!da.a (ILclient!ve;Z)Lclient!ok;
jvm::Ref<IndexedSprite> SpriteLoader::loadIndexedSpriteAutoDetect(jint fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, fileId) ? SpriteLoader::createSingleIndexedSprite() : jvm::Ref<IndexedSprite>();
}

// client!kc.a (ILclient!ve;I)Lclient!qf;
jvm::Ref<Sprite> SpriteLoader::loadSpriteAutoDetect(jvm::Ref<Js5> js5, jint fileId) {
    return SpriteLoader::decode(js5, fileId) ? SpriteLoader::createSingleSprite() : jvm::Ref<Sprite>();
}

// client!wh.b (B)Lclient!ok;
jvm::Ref<IndexedSprite> SpriteLoader::createSingleIndexedSprite() {
    jvm::Ref<IndexedSprite> sprite;
    if (GlRenderer::enabled) {
        sprite = jvm::jnew<GlIndexedSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[0], SpriteLoader::yOffsets[0], SpriteLoader::innerWidths[0], SpriteLoader::innerHeights[0], SpriteLoader::pixels[0], SpriteLoader::palette);
    } else {
        sprite = jvm::jnew<SoftwareIndexedSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[0], SpriteLoader::yOffsets[0], SpriteLoader::innerWidths[0], SpriteLoader::innerHeights[0], SpriteLoader::pixels[0], SpriteLoader::palette);
    }
    SpriteLoader::clear();
    return sprite;
}

// client!na.a (IZILclient!ve;)Lclient!ek;
jvm::Ref<SoftwareIndexedSprite> SpriteLoader::loadSoftwareIndexedSprite(jint fileId, jvm::Ref<Js5> js5) {
    return SpriteLoader::decode(js5, 0, fileId) ? SpriteLoader::createSingleSoftwareIndexedSprite() : jvm::Ref<SoftwareIndexedSprite>();
}

// client!na.a (Lclient!ve;IZ)Lclient!mm;
jvm::Ref<SoftwareSprite> SpriteLoader::loadSoftwareSpriteAutoDetect(jvm::Ref<Js5> js5, jint fileId) {
    return SpriteLoader::decode(js5, fileId) ? SpriteLoader::createSingleSoftwareSprite() : jvm::Ref<SoftwareSprite>();
}

// client!kh.a (B)Lclient!ek;
jvm::Ref<SoftwareIndexedSprite> SpriteLoader::createSingleSoftwareIndexedSprite() {
    jvm::Ref<SoftwareIndexedSprite> sprite = jvm::jnew<SoftwareIndexedSprite>(SpriteLoader::width, SpriteLoader::height, SpriteLoader::xOffsets[0], SpriteLoader::yOffsets[0], SpriteLoader::innerWidths[0], SpriteLoader::innerHeights[0], SpriteLoader::pixels[0], SpriteLoader::palette);
    SpriteLoader::clear();
    return sprite;
}


} // namespace rt4
