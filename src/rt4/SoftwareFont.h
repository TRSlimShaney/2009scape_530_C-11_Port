#ifndef RT4_SOFTWAREFONT_H
#define RT4_SOFTWAREFONT_H

#include "jvm/jvm.h"
#include "rt4/Font.h"

namespace rt4 {

class Js5;

class SoftwareFont : public Font {
public:
    JArray<JArray<int8_t>> pixels;

    explicit SoftwareFont(JArray<int8_t> data);
    SoftwareFont(JArray<int8_t> data, JArray<int> xOffsets, JArray<int> yOffsets, JArray<int> innerWidths, JArray<int> innerHeights, JArray<JArray<int8_t>> pixels);
    virtual ~SoftwareFont();

    static void blit(JArray<int> dest, JArray<int8_t> glyphPixels, int color, int srcOff, int destOff, int width, int height, int destStep, int srcStep);
    static void blitMasked(JArray<int> dest, JArray<int8_t> glyphPixels, int glyphX, int glyphY, int width, int height, int color, int srcOff, int destOff, int destStep, int srcStep, JArray<int> maskStarts, JArray<int> maskWidths);
    static void blitTransparent(JArray<int> dest, JArray<int8_t> glyphPixels, int color, int srcOff, int destOff, int width, int height, int destStep, int srcStep, int alpha);
    static Ref<SoftwareFont> load(int fileId, Ref<Js5> fontJs5, Ref<Js5> spriteJs5);
    static Ref<SoftwareFont> createFont(JArray<int8_t> data);
    virtual void renderGlyphTransparent(int glyphId, int x, int y, int width, int height, int color, int alpha) override;
    virtual void renderGlyph(int glyphId, int x, int y, int width, int height, int color) override;
};

} // namespace rt4

#endif
