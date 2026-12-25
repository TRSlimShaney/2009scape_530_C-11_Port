#ifndef RT4_FONT_H
#define RT4_FONT_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/SecondaryNode.h"

namespace rt4 {

class IndexedSprite;
class JagString;
class Js5;

class Font : public SecondaryNode {  // Java abstract class
public:
    static Ref<JagString> TAG_GT;
    static Ref<JagString> TAG_LT;
    static Ref<JagString> TAG_SHAD1;
    static Ref<JagString> TAB_SHY;
    static Ref<JagString> TAG_TRANS1;
    static Ref<JagString> TAG_U1;
    static Ref<JagString> TAG_STR1;
    static Ref<JagString> TAB_EURO;
    static Ref<JagString> TAG_COL2;
    static Ref<JagString> TAG_SHAD3;
    static Ref<JagString> TAG_COL1;
    static Ref<JagString> TAG_U2;
    static Ref<JagString> TAB_TIMES;
    static Ref<JagString> TAG_TRANS2;
    static Ref<JagString> TAG_NBSP;
    static Ref<JagString> TAG_U3;
    static Ref<JagString> TAG_BR;
    static Ref<JagString> TAG_SHAD2;
    static Ref<JagString> TAG_IMG;
    static Ref<JagString> TAB_COPY;
    static Ref<JagString> TAG_STR3;
    static Ref<JagString> TAG_REG;
    static Ref<JagString> TAG_STR2;
    static Ref<JagString> buffer;
    static JArray<Ref<JagString>> lines;
    static Ref<JagString> ESCAPED_GT;
    static Ref<JagString> ESCAPED_LT;
    static int strikethroughColor;
    static int underlineColor;
    static int extraSpaceWidth;
    static int color;
    static int alphaOverride;
    static int alpha;
    static int shadowColor;
    static int shadowColorOverride;
    static int colorOverride;
    static int spaceWidth;
    JArray<int> nameIconHeights;
    JArray<int8_t> kerning;
    JArray<int> glyphWidths;
    JArray<Ref<IndexedSprite>> nameIcons;
    int lineHeight = 0;
    JArray<int> spriteXOffsets;
    JArray<int> spriteYOffsets;
    JArray<int> spriteInnerWidths;
    JArray<int> spriteInnerHeights;
    int paragraphTopPadding{};
    int paragraphBottomPadding{};

    Font(JArray<int8_t> data, JArray<int> xOffsets, JArray<int> yOffsets, JArray<int> innerWidths, JArray<int> innerHeights);
    explicit Font(JArray<int8_t> data);
    virtual ~Font();

    static Ref<JagString> escape(Ref<JagString> str);
    static int calculateKerning(JArray<JArray<int8_t>> leftGlyphs, JArray<JArray<int8_t>> rightGlyphs, JArray<int> offsets, JArray<int> widths, JArray<int> heights, int leftIdx, int rightIdx);
    static Ref<Font> createFont(JArray<int8_t> data);
    static Ref<Font> load(int fontId, Ref<Js5> spriteJs5, Ref<Js5> fontJs5);
    int drawInterfaceText(Ref<JagString> text, int x, int y, int w, int h, int color, int shadow, int alpha, int valign, int halign);
    void render(Ref<JagString> text, int x, int y);
    virtual void renderGlyph(int glyph, int x, int y, int w, int h, int color) = 0;
    virtual void renderGlyphTransparent(int glyph, int x, int y, int w, int h, int color, int alpha) = 0;
    int getMaxLineWidth(Ref<JagString> text, int maxWidth);
    void renderLeft(Ref<JagString> text, int x, int y, int color, int shadow);
    int getStringWidth(Ref<JagString> text);
    int renderWavyText(Ref<JagString> text, int x, int y, Ref<jvm::JRandom> random_, int seed);
    int getParagraphLineCount(Ref<JagString> text, int width);
    void parseTag(Ref<JagString> tag);
    int getGlyphWidth(int ch);
    void renderRight(Ref<JagString> string, int x, int y, int color, int shadow);
    void justify(Ref<JagString> text, int lineWidth);
    int splitParagraph(Ref<JagString> text, JArray<int> widths, JArray<Ref<JagString>> result);
    void renderShake(Ref<JagString> text, int x, int y, int color, int tick, int amplitude);
    int renderParagraphAlpha(Ref<JagString> text, int x, int y, int w, int h, int color, int shadow, int halign, int valign, int lineSpacing);
    void renderWave2(Ref<JagString> text, int x, int y, int color, int tick);
    void renderWave(Ref<JagString> text, int x, int y, int color, int tick);
    void setNameIcons(JArray<Ref<IndexedSprite>> icons, JArray<int> heights);
    void setColors(int rgb, int shadow);
    void renderCenter(Ref<JagString> text, int x, int y, int color, int shadow);
    void decode(JArray<int8_t> data);
    void setColors(int rgb, int shadow, int a);
    int renderWavyTextAligned(Ref<JagString> text, int x, int y, int w, int h, int color, int shadow, int halign, int valign, Ref<jvm::JRandom> random_, int seed, JArray<int> bounds);
    void renderOffset(Ref<JagString> text, int x, int y, JArray<int> xOffsets, JArray<int> yOffsets);

    static void clinit();
};

} // namespace rt4

#endif
