#ifndef RT4_SOFTWARERASTER_H
#define RT4_SOFTWARERASTER_H

#include "jvm/jvm.h"

namespace rt4 {

class FrameBuffer;

class SoftwareRaster : public jvm::JObject {
public:
    static int width;
    static int height;
    static jvm::JArray<int> lineMaskStarts;
    static jvm::JArray<int> lineMaskWidths;
    static jvm::JArray<int> pixels;
    static int clipLeft;
    static int clipTop;
    static int clipRight;
    static int clipBottom;
    static jvm::Ref<FrameBuffer> frameBuffer;

    SoftwareRaster();
    virtual ~SoftwareRaster();

    static void clearLineMasks();
    static void drawRect(int x, int y, int w, int h, int color);
    static void fillRectAlpha(int x, int y, int w, int h, int color, int alpha);
    static void drawDot(int x, int y);
    static void setLineMasks(jvm::JArray<int> starts, jvm::JArray<int> widths);
    static void drawRectAlpha(int x, int y, int w, int h, int color, int alpha);
    static void restoreClip(jvm::JArray<int> clip);
    static void drawHorizontalLine(int x, int y, int length, int color);
    static void drawVerticalLine(int x, int y, int length, int color);
    static void setSize(jvm::JArray<int> pixelData, int w, int h);
    static void clear();
    static void clear(int color);
    static void drawHorizontalLineAlpha(int x, int y, int length, int color, int alpha);
    static void drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness);
    static void fillRect(int x, int y, int w, int h, int color);
    static void setClip(int left, int top, int right, int bottom);
    static void saveClip(jvm::JArray<int> clip);
    static void shrinkClip(int left, int top, int right, int bottom);
    static void drawVerticalLineAlpha(int x, int y, int length, int color, int alpha);
    static void drawLine(int x1, int y1, int x2, int y2, int color);
    static void fillCircle(int x, int y, int radius);
    static void fillCircleAlpha(int x, int y, int radius, int alpha);
    static void resetClip();
    static void clearMaskedRegion(int x, int y, jvm::JArray<int> starts, jvm::JArray<int> widths);
};

} // namespace rt4

#endif
