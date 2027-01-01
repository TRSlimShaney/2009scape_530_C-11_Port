#ifndef RT4_SOFTWARERASTER_H
#define RT4_SOFTWARERASTER_H

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Client;
class ChipPainter;
class FrameBuffer;

// The picture the software renderer draws on, and Raster's shapes on it
class SoftwareRaster {
    Client& client_;


public:
    explicit SoftwareRaster(Client& client);

    Array<int> pixels;  // 0x00RRGGBB
    int width = 0, height = 0;
    Owned<FrameBuffer> frameBuffer;  // the game's own picture, for the window

    // Not in the original: while it is there, what is drawn on the picture it was set for goes to a graphics chip instead.
    // Shapes, sprites and fonts ask; whatever writes the pixels itself has to be left out.
    ChipPainter* screenPainter = nullptr;  // for the game's picture; null if the software renderer draws it
    void paintWith(ChipPainter* painter);
    ChipPainter* chip() const { return painter_ != nullptr && pixels.data() == painted_ ? painter_ : nullptr; }

    int clipLeft = 0, clipTop = 0, clipRight = 0, clipBottom = 0;
    // Null, or for each row of the clip where the part starts that text is drawn in, and how long it is
    ArrayView<const int> lineMaskStarts, lineMaskWidths;

    void setSize(const Array<int>& pixels, int width, int height);  // and the clip to all of it
    void clear();
    // Puts the picture, its size and the clip back when it goes.
    class SavedTarget {
    public:
        explicit SavedTarget(SoftwareRaster& raster) : raster_(raster) {}
        ~SavedTarget();
        SavedTarget(const SavedTarget&) = delete;
        SavedTarget& operator=(const SavedTarget&) = delete;

    private:
        SoftwareRaster& raster_;
        const Array<int> pixels_ = raster_.pixels;
        const int width_ = raster_.width, height_ = raster_.height;
        const int left_ = raster_.clipLeft, top_ = raster_.clipTop, right_ = raster_.clipRight, bottom_ = raster_.clipBottom;
    };

    // Each of these also clears the line masks.
    void setClip(int left, int top, int right, int bottom);
    void shrinkClip(int left, int top, int right, int bottom);
    void resetClip();
    void setLineMasks(ArrayView<const int> starts, ArrayView<const int> widths);
    void clearLineMasks();

    void drawHorizontalLine(int x, int y, int length, int color);
    void drawVerticalLine(int x, int y, int length, int color);
    void drawLine(int x1, int y1, int x2, int y2, int color);
    void drawThickLine(int x1, int y1, int x2, int y2, int color, int thickness);
    void drawRect(int x, int y, int width, int height, int color);
    static void drawRectAlpha(Client& client, int x, int y, int width, int height, int color, int alpha);
    void fillRect(int x, int y, int width, int height, int color);
    static void fillRectAlpha(Client& client, int x, int y, int width, int height, int color, int alpha);
    static void fillCircleAlpha(Client& client, int x, int y, int radius, int color, int alpha);
    void clearMasked(int x, int y, ArrayView<const int> starts, ArrayView<const int> widths);  // to black, for each row from y on

private:
    ChipPainter* painter_ = nullptr;
    const int* painted_ = nullptr;
};

} // namespace rt4

#endif
