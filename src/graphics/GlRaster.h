#ifndef RT4_GLRASTER_H
#define RT4_GLRASTER_H

#include "core/Array.h"

namespace rt4 {

class Client;

// Raster's shapes with OpenGL
class GlRaster {
    Client& client_;


public:
    explicit GlRaster(Client& client) : client_(client) {}

    int clipLeft = 0, clipTop = 0, clipRight = 0, clipBottom = 0;

    void clear();
    void setClip(int left, int top, int right, int bottom);
    void shrinkClip(int left, int top, int right, int bottom);
    void resetClip();

    void drawHorizontalLine(int x, int y, int length, int color);
    void drawVerticalLine(int x, int y, int length, int color);
    void drawLine(int x1, int y1, int x2, int y2, int color);
    void drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness);
    void drawRect(int x, int y, int width, int height, int color);
    void drawRectAlpha(int x, int y, int width, int height, int color, int alpha);
    void fillRect(int x, int y, int width, int height, int color);
    void fillRectAlpha(int x, int y, int width, int height, int color, int alpha);
    void drawPixels(const Array<int>& pixels, int x, int y, int width, int height);  // 0xRRGGBB
};

} // namespace rt4

#endif
