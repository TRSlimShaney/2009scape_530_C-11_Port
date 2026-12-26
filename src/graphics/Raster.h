#ifndef RT4_RASTER_H
#define RT4_RASTER_H

namespace rt4 {

// Lines and rectangles on the screen with the current renderer: SoftwareRaster or GlRaster. Colors are
// 0xRRGGBB; alpha goes from 0 to 256.
class Raster {
public:
    static void clear();
    static void setClip(int left, int top, int right, int bottom);
    static void shrinkClip(int left, int top, int right, int bottom);  // to what is also in this one
    static void resetClip();

    static void drawHorizontalLine(int x, int y, int length, int color);
    static void drawVerticalLine(int x, int y, int length, int color);
    static void drawLine(int x1, int y1, int x2, int y2, int color);
    static void drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness);
    static void drawRect(int x, int y, int width, int height, int color);
    static void drawRectAlpha(int x, int y, int width, int height, int color, int alpha);
    static void fillRect(int x, int y, int width, int height, int color);
    static void fillRectAlpha(int x, int y, int width, int height, int color, int alpha);
};

// A thick line as a rectangle, which the renderers fill
struct ThickLine {
    int x[4], y[4];
    bool counterClockwise;

    ThickLine(int x1, int y1, int x2, int y2, int thickness);  // which must not be the same place
};

} // namespace rt4

#endif
