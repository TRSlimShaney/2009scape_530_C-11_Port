#ifndef RT4_GLRASTER_H
#define RT4_GLRASTER_H

#include "jvm/jvm.h"

namespace rt4 {

class GlRaster : public jvm::JObject {
public:
    static int clipTop;
    static int clipLeft;
    static int clipRight;
    static int clipBottom;

    GlRaster();
    virtual ~GlRaster();

    static void drawHorizontalLine(int x, int y, int length, int color);
    static void drawVerticalLine(int x, int y, int height, int color);
    static void resetClipRegion();
    static void drawPixels(jvm::JArray<int> pixels, int x, int y, int width, int height);
    static void drawRect(int x, int y, int width, int height, int color);
    static void drawRectAlpha(int x, int y, int width, int height, int color, int alpha);
    static void drawThickLine(int x1, int y1, int x2, int y2, int color, int lineWidth);
    static void fillRectAlpha(int x, int y, int width, int height, int color, int alpha);
    static void setClipRegion(int left, int top, int right, int bottom);
    static void clear();
    static void drawLine(int x1, int y1, int x2, int y2, int color);
    static void fillRect(int x, int y, int width, int height, int color);
    static void setClip(int left, int top, int right, int bottom);
};

} // namespace rt4

#endif
