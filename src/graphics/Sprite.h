#ifndef RT4_SPRITE_H
#define RT4_SPRITE_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class Sprite : public SecondaryNode {  // Java abstract class
public:
    int height{};
    int innerWidth{};
    int yOffset{};
    int xOffset{};
    int innerHeight{};
    int width{};

    Sprite();
    virtual ~Sprite();

    virtual void drawPixels(int x, int y) = 0;
    virtual void drawRotatedScaled(int w, int h, int centerX, int centerY, int angle, int zoom) = 0;
    virtual void renderAlpha(int x, int y, int alpha) = 0;
    virtual void renderResized(int x, int y, int w, int h) = 0;
    void renderAngled(int y, int angle, int zoom, int x);
    virtual void renderHorizontalFlip(int x, int y) = 0;
    virtual void renderAlpha(int x, int y, int w, int h, int alpha) = 0;
    virtual void render(int x, int y) = 0;
};

} // namespace rt4

#endif
