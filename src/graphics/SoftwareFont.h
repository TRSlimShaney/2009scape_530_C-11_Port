#ifndef RT4_SOFTWAREFONT_H
#define RT4_SOFTWAREFONT_H

#include "jvm/jvm.h"
#include "graphics/Font.h"

namespace rt4 {

class Js5;

class SoftwareFont : public Font {
public:
    Array<Array<int8_t>> pixels;

    explicit SoftwareFont(Array<int8_t> data);
    SoftwareFont(Array<int8_t> data, Array<int> xOffsets, Array<int> yOffsets, Array<int> innerWidths, Array<int> innerHeights, Array<Array<int8_t>> pixels);

    static void blit(Array<int> dest, Array<int8_t> glyphPixels, int color, int srcOff, int destOff, int width, int height, int destStep, int srcStep);
    static void blitMasked(Array<int> dest, Array<int8_t> glyphPixels, int glyphX, int glyphY, int width, int height, int color, int srcOff, int destOff, int destStep, int srcStep, Array<int> maskStarts, Array<int> maskWidths);
    static void blitTransparent(Array<int> dest, Array<int8_t> glyphPixels, int color, int srcOff, int destOff, int width, int height, int destStep, int srcStep, int alpha);
    static Ref<SoftwareFont> load(int fileId, Ref<Js5> fontJs5, Ref<Js5> spriteJs5);
    static Ref<SoftwareFont> createFont(Array<int8_t> data);
    virtual void renderGlyphTransparent(int glyphId, int x, int y, int width, int height, int color, int alpha) override;
    virtual void renderGlyph(int glyphId, int x, int y, int width, int height, int color) override;
};

} // namespace rt4

#endif
