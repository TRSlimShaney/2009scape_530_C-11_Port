#ifndef RT4_SOFTWARERASTER_H
#define RT4_SOFTWARERASTER_H

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"

namespace rt4 {

class FrameBuffer;

// The picture the software renderer draws on, and Raster's shapes on it
class SoftwareRaster {
public:
    static Array<int> pixels;  // 0x00RRGGBB
    static int width, height;
    static Owned<FrameBuffer> frameBuffer;  // the game's own picture, for the window

    static int clipLeft, clipTop, clipRight, clipBottom;
    // Null, or for each row of the clip where the part starts that text is drawn in, and how long it is
    static ArrayView<const int> lineMaskStarts, lineMaskWidths;

    static void setSize(const Array<int>& pixels, int width, int height);  // and the clip to all of it
    static void clear();
    // Puts the picture, its size and the clip back when it goes.
    class SavedTarget {
    public:
        SavedTarget() {}
        ~SavedTarget();
        SavedTarget(const SavedTarget&) = delete;
        SavedTarget& operator=(const SavedTarget&) = delete;

    private:
        const Array<int> pixels_ = pixels;
        const int width_ = width, height_ = height;
        const int left_ = clipLeft, top_ = clipTop, right_ = clipRight, bottom_ = clipBottom;
    };

    // Each of these also clears the line masks.
    static void setClip(int left, int top, int right, int bottom);
    static void shrinkClip(int left, int top, int right, int bottom);
    static void resetClip();
    static void setLineMasks(ArrayView<const int> starts, ArrayView<const int> widths);
    static void clearLineMasks();

    static void drawHorizontalLine(int x, int y, int length, int color);
    static void drawVerticalLine(int x, int y, int length, int color);
    static void drawLine(int x1, int y1, int x2, int y2, int color);
    static void drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness);
    static void drawRect(int x, int y, int width, int height, int color);
    static void drawRectAlpha(int x, int y, int width, int height, int color, int alpha);
    static void fillRect(int x, int y, int width, int height, int color);
    static void fillRectAlpha(int x, int y, int width, int height, int color, int alpha);
    static void fillCircleAlpha(int x, int y, int radius, int color, int alpha);
    static void clearMasked(int x, int y, ArrayView<const int> starts, ArrayView<const int> widths);  // to black, for each row from y on
};

} // namespace rt4

#endif
