#ifndef RT4_SHADOWMANAGER_H
#define RT4_SHADOWMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class Shadow;
class SoftwareIndexedSprite;

class ShadowManager : public jvm::JObject {
public:
    static jvm::Ref<SoftwareIndexedSprite> shadowMapImage;
    static jvm::JArray<jvm::JArray<jvm::Ref<Shadow> > > shadows;
    static int gridRows;
    static int gridColumns;

    ShadowManager();
    virtual ~ShadowManager();

    static void addShadowSprite(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, int x, int y);
    static void subtractPixels(jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad);
    static void markDirtyRegion(int x, int y, int width, int height);
    static void addFloorShadow(int shape, int orientation, bool flag1, bool flag2, int tileX, int tileY, int heightSW, int heightSE, int heightNE, int heightNW);
    static void renderShadowMapGL(int centerX, int centerY, int radius, int unused, jvm::JArray<jvm::JArray<bool> > visibility, jvm::JArray<jvm::JArray<int> > heightmap);
    static bool hasShadowPixel(jvm::JArray<int8_t> pixels, int offset, int width, int height, int rowPad);
    static bool testSpriteOverlap(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, int x, int y);
    static void init();
    static void removeShadowSprite(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, int x, int y);
    static void destroy();
    static void addPixels(jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad);
    static void subtractRotatedPixels(jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff, int destOff, int destRowPad, int srcStride, int srcRowPad);
    static void removeObjectShadow(jvm::Ref<SoftwareIndexedSprite> sprite, int fineX, int height, int fineZ);
    static void addRotatedPixels(jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff, int destOff, int destRowPad, int srcStride, int srcRowPad);
    static bool isObjectInShadow(jvm::Ref<SoftwareIndexedSprite> sprite, int fineX, int height, int fineZ);
    static void addRotatedFloorShadow(jvm::Ref<SoftwareIndexedSprite> src, jvm::Ref<SoftwareIndexedSprite> dest, int x, int y, int rotation, bool subtract);
    static void addObjectShadow(jvm::Ref<SoftwareIndexedSprite> sprite, int fineX, int height, int fineZ);
};

} // namespace rt4

#endif
