#ifndef RT4_SOFTWAREINDEXEDSPRITE_H
#define RT4_SOFTWAREINDEXEDSPRITE_H

#include "jvm/jvm.h"
#include "rt4/IndexedSprite.h"

namespace rt4 {

class SoftwareIndexedSprite : public IndexedSprite {
public:
    JArray<int8_t> pixels;
    JArray<int> pallet;

    SoftwareIndexedSprite(int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, JArray<int8_t> pixels, JArray<int> pallet);
    SoftwareIndexedSprite(int width, int height, int palletSize);
    virtual ~SoftwareIndexedSprite();

    static void blitScaledIndexed(JArray<int> dest, JArray<int8_t> src, JArray<int> pallet, int srcX, int srcY, int destOff, int destRowPad, int scaledWidth, int scaledHeight, int srcXStep, int srcYStep, int srcWidth);
    static void blitIndexed(JArray<int> dest, JArray<int8_t> src, JArray<int> pallet, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad);
    static void blitScaledIndexedTinted(JArray<int> dest, JArray<int8_t> src, JArray<int> pallet, int srcX, int srcY, int destOff, int destRowPad, int scaledWidth, int scaledHeight, int srcXStep, int srcYStep, int srcWidth, int tint);
    static void blitAlphaBlended(JArray<int> dest, JArray<int8_t> src, JArray<int> pallet, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad, int alpha);
    void adjustPalette(int redAdj, int greenAdj, int blueAdj);
    void renderScaledTinted(int x, int y, int scaledWidth, int scaledHeight, int tint);
    void clear();
    void flipVertical();
    virtual void renderAlpha(int x, int y, int alpha) override;
    void trim();
    void renderScaled(int x, int y, int scaledWidth, int scaledHeight);
    virtual void renderTransparent(int x, int y) override;
};

} // namespace rt4

#endif
