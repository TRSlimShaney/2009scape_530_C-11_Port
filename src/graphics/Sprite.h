#ifndef RT4_SPRITE_H
#define RT4_SPRITE_H

#include "core/Object.h"
#include "core/SecondaryNode.h"
#include "graphics/SpriteSize.h"

namespace rt4 {

class SoftwareSprite;

// A picture that can be drawn on the screen. Alpha and opacity go from 0 to 256.
class Sprite : public SecondaryNode, public SpriteSize {
public:
    // The sprite as the current renderer draws it: itself, or a copy of it on the graphics card
    static Ref<Sprite> forRenderer(const Ref<SoftwareSprite>& sprite);

    virtual void render(int x, int y) = 0;
    virtual void renderAlpha(int x, int y, int alpha) = 0;
    virtual void renderHorizontalFlip(int x, int y) = 0;
    virtual void renderResized(int x, int y, int boxWidth, int boxHeight) = 0;
    virtual void renderAlpha(int x, int y, int boxWidth, int boxHeight, int alpha) = 0;
    // With its middle at x, y. 65536 is a full turn; zoom 4096 is the sprite's own size.
    virtual void renderAngled(int x, int y, int angle, int zoom) = 0;
    // Also the empty pixels, if it has no opacity of its own
    virtual void drawPixels(int x, int y) = 0;

protected:
    Sprite() {}
    explicit Sprite(const SpriteSize& size) : SpriteSize(size) {}
};

} // namespace rt4

#endif
