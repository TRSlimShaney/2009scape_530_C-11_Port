#ifndef RT4_SOFTWAREFONT_H
#define RT4_SOFTWAREFONT_H

#include "jvm/jvm.h"
#include "rt4/Font.h"

namespace rt4 {

class Js5;

class SoftwareFont : public Font {
public:
    jvm::JArray<jvm::JArray<int8_t> > pixels;

    explicit SoftwareFont(jvm::JArray<int8_t> data);
    SoftwareFont(jvm::JArray<int8_t> data, jvm::JArray<int> xOffsets, jvm::JArray<int> yOffsets, jvm::JArray<int> innerWidths, jvm::JArray<int> innerHeights, jvm::JArray<jvm::JArray<int8_t> > pixels);
    virtual ~SoftwareFont();

    static void blit(jvm::JArray<int> dest, jvm::JArray<int8_t> glyphPixels, int color, int srcOff, int destOff, int width, int height, int destStep, int srcStep);
    static void blitMasked(jvm::JArray<int> dest, jvm::JArray<int8_t> glyphPixels, int glyphX, int glyphY, int width, int height, int color, int srcOff, int destOff, int destStep, int srcStep, jvm::JArray<int> maskStarts, jvm::JArray<int> maskWidths);
    static void blitTransparent(jvm::JArray<int> dest, jvm::JArray<int8_t> glyphPixels, int color, int srcOff, int destOff, int width, int height, int destStep, int srcStep, int alpha);
    static jvm::Ref<SoftwareFont> load(int fileId, jvm::Ref<Js5> fontJs5, jvm::Ref<Js5> spriteJs5);
    static jvm::Ref<SoftwareFont> createFont(jvm::JArray<int8_t> data);
    virtual void renderGlyphTransparent(int glyphId, int x, int y, int width, int height, int color, int alpha) override;
    virtual void renderGlyph(int glyphId, int x, int y, int width, int height, int color) override;
};

} // namespace rt4

#endif
