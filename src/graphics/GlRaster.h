#ifndef RT4_GLRASTER_H
#define RT4_GLRASTER_H

#include "core/Array.h"

namespace rt4 {

// Raster's shapes with OpenGL
class GlRaster {
public:
    static int clipLeft, clipTop, clipRight, clipBottom;

    static void clear();
    static void setClip(int left, int top, int right, int bottom);
    static void shrinkClip(int left, int top, int right, int bottom);
    static void resetClip();

    static void drawHorizontalLine(int x, int y, int length, int color);
    static void drawVerticalLine(int x, int y, int length, int color);
    static void drawLine(int x1, int y1, int x2, int y2, int color);
    static void drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness);
    static void drawRect(int x, int y, int width, int height, int color);
    static void drawRectAlpha(int x, int y, int width, int height, int color, int alpha);
    static void fillRect(int x, int y, int width, int height, int color);
    static void fillRectAlpha(int x, int y, int width, int height, int color, int alpha);
    static void drawPixels(const Array<int>& pixels, int x, int y, int width, int height);  // 0xRRGGBB
};

} // namespace rt4

#endif
