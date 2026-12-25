#ifndef RT4_SPRITELOADER_H
#define RT4_SPRITELOADER_H

#include "jvm/jvm.h"

namespace rt4 {

class IndexedSprite;
class Js5;
class SoftwareIndexedSprite;
class SoftwareSprite;
class Sprite;

class SpriteLoader : public jvm::JObject {
public:
    static jvm::JArray<int> innerWidths;
    static jvm::JArray<int> yOffsets;
    static jvm::JArray<int> innerHeights;
    static jvm::JArray<jvm::JArray<int8_t> > pixels;
    static jvm::JArray<int> xOffsets;
    static jvm::JArray<int> palette;
    static int frames;
    static jvm::JArray<jvm::JArray<int8_t> > alpha;
    static jvm::JArray<bool> hasAlpha;
    static int width;
    static int height;

    SpriteLoader();
    virtual ~SpriteLoader();

    static jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > loadSoftwareIndexedSprites(int fileId, jvm::Ref<Js5> js5);
    static bool decode(jvm::Ref<Js5> js5, int archive, int fileId);
    static jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > createSoftwareIndexedSprites();
    static void decode(jvm::JArray<int8_t> data);
    static void clear();
    static jvm::JArray<jvm::Ref<Sprite> > loadAlphaSprites(int fileId, jvm::Ref<Js5> js5);
    static jvm::JArray<jvm::Ref<SoftwareSprite> > loadSoftwareSprites(int fileId, jvm::Ref<Js5> js5);
    static jvm::Ref<SoftwareSprite> loadSoftwareSprite(int archive, jvm::Ref<Js5> js5, int fileId);
    static jvm::JArray<jvm::Ref<IndexedSprite> > loadIndexedSprites(jvm::Ref<Js5> js5, int fileId);
    static jvm::JArray<jvm::Ref<Sprite> > loadOpaqueSprites(int fileId, jvm::Ref<Js5> js5);
    static jvm::Ref<Sprite> loadSprites(int fileId, jvm::Ref<Js5> js5);
    static jvm::JArray<jvm::Ref<Sprite> > createAlphaSprites();
    static jvm::JArray<jvm::Ref<SoftwareSprite> > createSoftwareSprites();
    static jvm::Ref<SoftwareSprite> createSingleSoftwareSprite();
    static jvm::JArray<jvm::Ref<IndexedSprite> > createIndexedSprites();
    static jvm::JArray<jvm::Ref<Sprite> > createOpaqueSprites();
    static jvm::Ref<Sprite> createSingleSprite();
    static bool decode(jvm::Ref<Js5> js5, int fileId);
    static jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > loadSoftwareIndexedSpritesAutoDetect(int fileId, jvm::Ref<Js5> js5);
    static jvm::Ref<IndexedSprite> loadIndexedSpriteAutoDetect(int fileId, jvm::Ref<Js5> js5);
    static jvm::Ref<Sprite> loadSpriteAutoDetect(jvm::Ref<Js5> js5, int fileId);
    static jvm::Ref<IndexedSprite> createSingleIndexedSprite();
    static jvm::Ref<SoftwareIndexedSprite> loadSoftwareIndexedSprite(int fileId, jvm::Ref<Js5> js5);
    static jvm::Ref<SoftwareSprite> loadSoftwareSpriteAutoDetect(jvm::Ref<Js5> js5, int fileId);
    static jvm::Ref<SoftwareIndexedSprite> createSingleSoftwareIndexedSprite();
};

} // namespace rt4

#endif
