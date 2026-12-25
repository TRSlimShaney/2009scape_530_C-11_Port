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
    static JArray<int> innerWidths;
    static JArray<int> yOffsets;
    static JArray<int> innerHeights;
    static JArray<JArray<int8_t>> pixels;
    static JArray<int> xOffsets;
    static JArray<int> palette;
    static int frames;
    static JArray<JArray<int8_t>> alpha;
    static JArray<bool> hasAlpha;
    static int width;
    static int height;

    SpriteLoader();
    virtual ~SpriteLoader();

    static JArray<Ref<SoftwareIndexedSprite>> loadSoftwareIndexedSprites(int fileId, Ref<Js5> js5);
    static bool decode(Ref<Js5> js5, int archive, int fileId);
    static JArray<Ref<SoftwareIndexedSprite>> createSoftwareIndexedSprites();
    static void decode(JArray<int8_t> data);
    static void clear();
    static JArray<Ref<Sprite>> loadAlphaSprites(int fileId, Ref<Js5> js5);
    static JArray<Ref<SoftwareSprite>> loadSoftwareSprites(int fileId, Ref<Js5> js5);
    static Ref<SoftwareSprite> loadSoftwareSprite(int archive, Ref<Js5> js5, int fileId);
    static JArray<Ref<IndexedSprite>> loadIndexedSprites(Ref<Js5> js5, int fileId);
    static JArray<Ref<Sprite>> loadOpaqueSprites(int fileId, Ref<Js5> js5);
    static Ref<Sprite> loadSprites(int fileId, Ref<Js5> js5);
    static JArray<Ref<Sprite>> createAlphaSprites();
    static JArray<Ref<SoftwareSprite>> createSoftwareSprites();
    static Ref<SoftwareSprite> createSingleSoftwareSprite();
    static JArray<Ref<IndexedSprite>> createIndexedSprites();
    static JArray<Ref<Sprite>> createOpaqueSprites();
    static Ref<Sprite> createSingleSprite();
    static bool decode(Ref<Js5> js5, int fileId);
    static JArray<Ref<SoftwareIndexedSprite>> loadSoftwareIndexedSpritesAutoDetect(int fileId, Ref<Js5> js5);
    static Ref<IndexedSprite> loadIndexedSpriteAutoDetect(int fileId, Ref<Js5> js5);
    static Ref<Sprite> loadSpriteAutoDetect(Ref<Js5> js5, int fileId);
    static Ref<IndexedSprite> createSingleIndexedSprite();
    static Ref<SoftwareIndexedSprite> loadSoftwareIndexedSprite(int fileId, Ref<Js5> js5);
    static Ref<SoftwareSprite> loadSoftwareSpriteAutoDetect(Ref<Js5> js5, int fileId);
    static Ref<SoftwareIndexedSprite> createSingleSoftwareIndexedSprite();
};

} // namespace rt4

#endif
