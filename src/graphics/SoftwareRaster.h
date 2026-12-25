#ifndef RT4_SOFTWARERASTER_H
#define RT4_SOFTWARERASTER_H

#include "jvm/jvm.h"

namespace rt4 {

class FrameBuffer;

class SoftwareRaster {
public:
    static int width;
    static int height;
    static Array<int> lineMaskStarts;
    static Array<int> lineMaskWidths;
    static Array<int> pixels;
    static int clipLeft;
    static int clipTop;
    static int clipRight;
    static int clipBottom;
    static Ref<FrameBuffer> frameBuffer;

    static void clearLineMasks();
    static void drawRect(int x, int y, int w, int h, int color);
    static void fillRectAlpha(int x, int y, int w, int h, int color, int alpha);
    static void drawDot(int x, int y);
    static void setLineMasks(Array<int> starts, Array<int> widths);
    static void drawRectAlpha(int x, int y, int w, int h, int color, int alpha);
    static void restoreClip(Array<int> clip);
    static void drawHorizontalLine(int x, int y, int length, int color);
    static void drawVerticalLine(int x, int y, int length, int color);
    static void setSize(Array<int> pixelData, int w, int h);
    static void clear();
    static void clear(int color);
    static void drawHorizontalLineAlpha(int x, int y, int length, int color, int alpha);
    static void drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness);
    static void fillRect(int x, int y, int w, int h, int color);
    static void setClip(int left, int top, int right, int bottom);
    static void saveClip(Array<int> clip);
    static void shrinkClip(int left, int top, int right, int bottom);
    static void drawVerticalLineAlpha(int x, int y, int length, int color, int alpha);
    static void drawLine(int x1, int y1, int x2, int y2, int color);
    static void fillCircle(int x, int y, int radius);
    static void fillCircleAlpha(int x, int y, int radius, int alpha);
    static void resetClip();
    static void clearMaskedRegion(int x, int y, Array<int> starts, Array<int> widths);
};

} // namespace rt4

#endif
