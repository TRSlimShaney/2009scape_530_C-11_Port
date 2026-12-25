#ifndef RT4_WORLDMAPFONT_H
#define RT4_WORLDMAPFONT_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class JagString;

class WorldMapFont : public jvm::JObject {
public:
    static jvm::String ALPHABET;
    static int ALPHABET_SIZE;  // initializer not ported
    static jvm::JArray<int> CHAR_INDEXES;
    int dataIndex{};
    bool grayscale{};
    jvm::JArray<int8_t> data;

    WorldMapFont(int size, bool bold, jvm::Ref<jext::java_awt_Component> component);
    virtual ~WorldMapFont();

    void renderString(jvm::Ref<JagString> s, int x, int y, int color, bool shadow);
    int getLineHeight();
    void renderGlyphGrayscale(jvm::JArray<int> dest, jvm::JArray<int8_t> src, int color, int srcIndex, int destIndex, int w, int h, int destStride, int srcStride);
    void renderGlyph(int index, int x, int y, int color, jvm::JArray<int8_t> src);
    void renderGlyphMono(jvm::JArray<int> dest, jvm::JArray<int8_t> src, int color, int srcIndex, int destIndex, int w, int h, int destStride, int srcStride);
    void renderStringCenter(jvm::Ref<JagString> text, int x, int y, int color);
    void preRenderGlyph(jvm::Ref<jext::java_awt_Font> font, jvm::Ref<jext::java_awt_FontMetrics> metrics, uint16_t ch, int glyphIndex, bool doubleRender);
    int getStringWidth(jvm::Ref<JagString> text);
    int getAscent();

    static void clinit();
};

} // namespace rt4

#endif
