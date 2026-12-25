#ifndef RT4_SOFTWARESPRITE_H
#define RT4_SOFTWARESPRITE_H

#include "jvm/jvm.h"
#include "graphics/Sprite.h"

namespace rt4 {

class Js5;

class SoftwareSprite : public Sprite {
public:
    JArray<int> pixels;

    SoftwareSprite(int innerWidth, int innerHeight, int xOffset, int yOffset, int width, int height, JArray<int> pixels);
    SoftwareSprite(int width, int height);
    virtual ~SoftwareSprite();

    using Sprite::renderAlpha;
    static void blitOpaque(JArray<int> dst, JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep);
    static void blitOpaqueReverse(JArray<int> dst, JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep);
    static void blitAllPixels(JArray<int> dst, JArray<int> src, int srcOff, int dstOff, int w, int h, int dstStep, int srcStep);
    static void blitResizedAlpha(JArray<int> dst, JArray<int> src, int srcX, int srcY, int dstOff, int dstStep, int w, int h, int xStep, int yStep, int srcWidth, int alpha);
    static void drawAlpha(JArray<int> dst, JArray<int> src, int srcOff, int dstOff, int startX, int startY, int dstStep, int srcStep, int alpha);
    static void drawResized(JArray<int> dst, JArray<int> src, int srcX, int srcY, int dstOff, int dstStep, int startX, int startY, int xStep, int yStep, int srcWidth);
    static Ref<SoftwareSprite> loadSoftwareAlphaSprite(Ref<Js5> js5, int id);
    static Ref<SoftwareSprite> createSoftwareAlphaSprite();
    void pad(int padding);
    void flipHorizontal();
    virtual void drawPixels(int x, int y) override;
    JArray<int> toFullImage();
    virtual void drawRotatedScaled(int x, int y, int pivotX, int pivotY, int angle, int zoom) override;
    void drawOutline(int rgb);
    void makeTarget();
    virtual void drawRotatedFixed(int x, int y, double theta);
    virtual void renderHorizontalFlip(int x, int y) override;
    virtual void renderAlpha(int x, int y, int alpha) override;
    virtual void render(int x, int y) override;
    void flipVertical();
    virtual void renderRotated(int x, int y, int w, int h, int anchorX, int anchorY, int theta, int zoom, JArray<int> lineStarts, JArray<int> lineWidths);
    void trim();
    void drawClipped(int x, int y, JArray<int> clipStarts, JArray<int> clipWidths);
    virtual void renderRotated(int x, int y, int w, int h, int anchorX, int anchorY, int theta, JArray<int> lineStart, JArray<int> lineWidth);
    void drawShadow(int rgb);
    virtual void renderAlpha(int x, int y, int scaledW, int scaledH, int alpha) override;
    void adjustRgb(int rAdj, int gAdj, int bAdj);
    virtual void renderResized(int x, int y, int width, int height) override;
};

} // namespace rt4

#endif
