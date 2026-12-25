#ifndef RT4_SOFTWAREALPHASPRITE_H
#define RT4_SOFTWAREALPHASPRITE_H

#include "jvm/jvm.h"
#include "graphics/SoftwareSprite.h"

namespace rt4 {

class SoftwareAlphaSprite : public SoftwareSprite {
public:
    SoftwareAlphaSprite(int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, JArray<int> pixels);
    virtual ~SoftwareAlphaSprite();

    using SoftwareSprite::renderAlpha;
    using SoftwareSprite::renderRotated;
    static void blitAlphaScaledWithOpacity(JArray<int> dst, JArray<int> src, int srcX, int srcY, int dstOff, int dstStep, int w, int h, int xStep, int yStep, int srcWidth, int opacity);
    static void blitAlphaFlipped(JArray<int> dst, JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep);
    static void blitAlpha(JArray<int> dst, JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep);
    static void blitAlphaWithOpacity(JArray<int> dst, JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep, int opacity);
    static void blitAlphaScaled(JArray<int> dst, JArray<int> src, int srcX, int srcY, int dstOff, int dstStep, int w, int h, int xStep, int yStep, int srcWidth);
    virtual void drawRotatedFixed(int x, int y, double theta) override;
    virtual void render(int x, int y) override;
    virtual void drawPixels(int x, int y) override;
    virtual void drawRotatedScaled(int x, int y, int pivotX, int pivotY, int angle, int zoom) override;
    virtual void renderRotated(int x, int y, int w, int h, int anchorX, int anchorY, int theta, int zoom, JArray<int> lineStarts, JArray<int> lineWidths) override;
    virtual void renderRotated(int x, int y, int w, int h, int anchorX, int anchorY, int theta, JArray<int> lineStart, JArray<int> lineWidth) override;
    virtual void renderAlpha(int x, int y, int scaledW, int scaledH, int opacity) override;
    virtual void renderResized(int x, int y, int width, int height) override;
    virtual void renderHorizontalFlip(int x, int y) override;
    virtual void renderAlpha(int x, int y, int alpha) override;
};

} // namespace rt4

#endif
