#ifndef RT4_SOFTWAREINDEXEDSPRITE_H
#define RT4_SOFTWAREINDEXEDSPRITE_H

#include "jvm/jvm.h"
#include "graphics/IndexedSprite.h"

namespace rt4 {

class SoftwareIndexedSprite : public IndexedSprite {
public:
    Array<int8_t> pixels;
    Array<int> pallet;

    SoftwareIndexedSprite(int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, Array<int8_t> pixels, Array<int> pallet);
    SoftwareIndexedSprite(int width, int height, int palletSize);

    static void blitScaledIndexed(Array<int> dest, Array<int8_t> src, Array<int> pallet, int srcX, int srcY, int destOff, int destRowPad, int scaledWidth, int scaledHeight, int srcXStep, int srcYStep, int srcWidth);
    static void blitIndexed(Array<int> dest, Array<int8_t> src, Array<int> pallet, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad);
    static void blitScaledIndexedTinted(Array<int> dest, Array<int8_t> src, Array<int> pallet, int srcX, int srcY, int destOff, int destRowPad, int scaledWidth, int scaledHeight, int srcXStep, int srcYStep, int srcWidth, int tint);
    static void blitAlphaBlended(Array<int> dest, Array<int8_t> src, Array<int> pallet, int srcOff, int destOff, int width, int height, int destRowPad, int srcRowPad, int alpha);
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
