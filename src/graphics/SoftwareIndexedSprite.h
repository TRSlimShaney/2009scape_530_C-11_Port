#ifndef RT4_SOFTWAREINDEXEDSPRITE_H
#define RT4_SOFTWAREINDEXEDSPRITE_H

#include <cstdint>

#include "core/Array.h"
#include "graphics/IndexedSprite.h"
#include "graphics/PictureId.h"

namespace rt4 {

class Client;

// One in memory, drawn by the software renderer
class SoftwareIndexedSprite : public IndexedSprite {
public:
    Array<int8_t> pixels;
    Array<int> palette;
    PictureId id;  // not in the original

    SoftwareIndexedSprite(const SpriteSize& size, const Array<int8_t>& pixels, const Array<int>& palette)
        : IndexedSprite(size), pixels(pixels), palette(palette) {}
    SoftwareIndexedSprite(int width, int height);  // empty and without colors, for shadows

    virtual void renderTransparent(Client& client, int x, int y) override;
    virtual void renderAlpha(Client& client, int x, int y, int alpha) override;
    void renderScaled(Client& client, int x, int y, int boxWidth, int boxHeight);
    void renderScaledTinted(Client& client, int x, int y, int boxWidth, int boxHeight, int tint);

    void adjustPalette(int red, int green, int blue);
    void rotate();   // a quarter turn to the right
    void fillBox();  // gives it pixels for the whole box
    void clear();
};

} // namespace rt4

#endif
