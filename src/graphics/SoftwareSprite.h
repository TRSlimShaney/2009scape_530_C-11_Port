#ifndef RT4_SOFTWARESPRITE_H
#define RT4_SOFTWARESPRITE_H

#include <cstdint>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "graphics/PictureId.h"
#include "graphics/Sprite.h"

namespace rt4 {

class Client;

// A sprite in memory, drawn by the software renderer. Its pixels are 0x00RRGGBB, with 0 for nothing.
class SoftwareSprite : public Sprite {
public:
    Array<int> pixels;
    PictureId id, wholeId;  // not in the original; wholeId: with the empty pixels. Whoever writes the pixels after they were drawn calls changed.
    void changed() { id.changed(); wholeId.changed(); }
    bool isBrief = false;  // not in the original: it is drawn once

    Ref<SoftwareSprite> withoutEdges() const;  // not in the original: without the empty rows and columns around it; null if it is empty

    SoftwareSprite(const SpriteSize& size, const Array<int>& pixels) : Sprite(size), pixels(pixels) {}
    SoftwareSprite(int width, int height);

    virtual bool hasOpacity() const { return false; }  // true: its pixels' top byte is their opacity

    virtual void render(Client& client, int x, int y) override;
    virtual void renderAlpha(Client& client, int x, int y, int alpha) override;
    virtual void renderHorizontalFlip(Client& client, int x, int y) override;
    virtual void renderResized(Client& client, int x, int y, int boxWidth, int boxHeight) override;
    virtual void renderAlpha(Client& client, int x, int y, int boxWidth, int boxHeight, int alpha) override;
    virtual void renderAngled(Client& client, int x, int y, int angle, int zoom) override;
    virtual void drawPixels(Client& client, int x, int y) override;

    // The next ones draw the pixels as they are, also with an opacity of their own.
    void drawClipped(Client& client, int x, int y, ArrayView<const int> maskStarts, ArrayView<const int> maskWidths);
    // Its middle 20 by 20 pixels, turned by angle (in radians)
    void drawRotatedFixed(Client& client, int x, int y, double angle);
    // Turned by angle (2048 is a full turn) around anchorX, anchorY, which comes to the middle of the
    // area x, y, width, height, and smoothed. zoom: 256 is its own size, more is smaller. The first
    // draws the empty pixels too.
    // False if it stopped early, at the edge of either picture
    bool renderRotated(Client& client, int x, int y, int width, int height, int anchorX, int anchorY, int angle, int zoom, ArrayView<const int> maskStarts, ArrayView<const int> maskWidths);
    void renderRotated(Client& client, int x, int y, int width, int height, int anchorX, int anchorY, int angle, ArrayView<const int> maskStarts, ArrayView<const int> maskWidths);

    void makeTarget(Client& client);  // the software renderer draws on it from now on

    void flipHorizontal();
    void flipVertical();
    void fillBox();         // gives it pixels for the whole box
    void pad(int padding);  // gives it that many more empty pixels on each side, if the box has room
    void drawOutline(int rgb);
    void drawShadow(int rgb);
    void adjustRgb(int red, int green, int blue);
    Array<int> toFullImage() const;  // the whole box, as 0xAARRGGBB

    // Not in the original: one that looks the same and can only be drawn, with its colours in a palette: a quarter as large, or
    // half with opacities. This one itself if it has too many colours.
    Ref<Sprite> withPalette();

private:
    void resize(int left, int top, int newWidth, int newHeight);
};

// Not in the original: a picture in 16-bit colours (565), for a console. Only what is inside its border is kept; the border
// is black.
class SmallPicture : public Object {
public:
    SmallPicture(const SoftwareSprite& from, int border);
    void become(const SoftwareSprite& from);  // another of the same size, in the same memory
    // As SoftwareSprite's, the one with a zoom
    bool renderRotated(Client& client, int x, int y, int width, int height, int anchorX, int anchorY, int angle, int zoom, ArrayView<const int> maskStarts, ArrayView<const int> maskWidths) const;

private:
    const int width_, height_, border_;
    UniqueArray<uint16_t> pixels_;
    PictureId id_;
};

// One whose pixels have an opacity: 0xAARRGGBB
class SoftwareAlphaSprite : public SoftwareSprite {
public:
    SoftwareAlphaSprite(const SpriteSize& size, const Array<int>& pixels) : SoftwareSprite(size, pixels) {}

    virtual bool hasOpacity() const override { return true; }

    virtual void render(Client& client, int x, int y) override;
    virtual void renderAlpha(Client& client, int x, int y, int alpha) override;
    virtual void renderHorizontalFlip(Client& client, int x, int y) override;
    virtual void renderResized(Client& client, int x, int y, int boxWidth, int boxHeight) override;
    virtual void renderAlpha(Client& client, int x, int y, int boxWidth, int boxHeight, int alpha) override;
    virtual void renderAngled(Client& client, int x, int y, int angle, int zoom) override;
    virtual void drawPixels(Client& client, int x, int y) override { render(client, x, y); }
};

} // namespace rt4

#endif
