#ifndef RT4_RASTER_H
#define RT4_RASTER_H

namespace rt4 {

class Client;

// Lines and rectangles on the screen with the current renderer: SoftwareRaster or GlRaster. Colors are
// 0xRRGGBB; alpha goes from 0 to 256.
class Raster {
public:
    static void clear(Client& client);
    static void setClip(Client& client, int left, int top, int right, int bottom);
    static void shrinkClip(Client& client, int left, int top, int right, int bottom);  // to what is also in this one
    static void resetClip(Client& client);

    static void drawHorizontalLine(Client& client, int x, int y, int length, int color);
    static void drawVerticalLine(Client& client, int x, int y, int length, int color);
    static void drawLine(Client& client, int x1, int y1, int x2, int y2, int color);
    static void drawThickLine(Client& client, int x1, int y1, int x2, int y2, int color, int thickness);
    static void drawRect(Client& client, int x, int y, int width, int height, int color);
    static void drawRectAlpha(Client& client, int x, int y, int width, int height, int color, int alpha);
    static void fillRect(Client& client, int x, int y, int width, int height, int color);
    static void fillRectAlpha(Client& client, int x, int y, int width, int height, int color, int alpha);
};

// A thick line as a rectangle, which the renderers fill
struct ThickLine {
    int x[4], y[4];
    bool counterClockwise;

    ThickLine(int x1, int y1, int x2, int y2, int thickness);  // which must not be the same place
};

} // namespace rt4

#endif
