#ifndef RT4_SHADOWMANAGER_H
#define RT4_SHADOWMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class Shadow;
class SoftwareIndexedSprite;

class ShadowManager : public jvm::JObject {
public:
    static Ref<SoftwareIndexedSprite> shadowMapImage;
    static JArray<JArray<Ref<Shadow>>> shadows;
    static int gridRows;
    static int gridColumns;

    ShadowManager();
    virtual ~ShadowManager();

    static void addShadowSprite(Ref<SoftwareIndexedSprite> src, Ref<SoftwareIndexedSprite> dest, int x, int y);
    static void subtractPixels(JArray<int8_t> dest, JArray<int8_t> src, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad);
    static void markDirtyRegion(int x, int y, int width, int height);
    static void addFloorShadow(int shape, int orientation, bool flag1, bool flag2, int tileX, int tileY, int heightSW, int heightSE, int heightNE, int heightNW);
    static void renderShadowMapGL(int centerX, int centerY, int radius, int unused, JArray<JArray<bool>> visibility, JArray<JArray<int>> heightmap);
    static bool hasShadowPixel(JArray<int8_t> pixels, int offset, int width, int height, int rowPad);
    static bool testSpriteOverlap(Ref<SoftwareIndexedSprite> src, Ref<SoftwareIndexedSprite> dest, int x, int y);
    static void init();
    static void removeShadowSprite(Ref<SoftwareIndexedSprite> src, Ref<SoftwareIndexedSprite> dest, int x, int y);
    static void destroy();
    static void addPixels(JArray<int8_t> dest, JArray<int8_t> src, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad);
    static void subtractRotatedPixels(JArray<int8_t> dest, JArray<int8_t> src, int srcOff, int destOff, int destRowPad, int srcStride, int srcRowPad);
    static void removeObjectShadow(Ref<SoftwareIndexedSprite> sprite, int fineX, int height, int fineZ);
    static void addRotatedPixels(JArray<int8_t> dest, JArray<int8_t> src, int srcOff, int destOff, int destRowPad, int srcStride, int srcRowPad);
    static bool isObjectInShadow(Ref<SoftwareIndexedSprite> sprite, int fineX, int height, int fineZ);
    static void addRotatedFloorShadow(Ref<SoftwareIndexedSprite> src, Ref<SoftwareIndexedSprite> dest, int x, int y, int rotation, bool subtract);
    static void addObjectShadow(Ref<SoftwareIndexedSprite> sprite, int fineX, int height, int fineZ);
};

} // namespace rt4

#endif
