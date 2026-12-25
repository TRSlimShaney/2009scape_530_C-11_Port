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
    static jvm::Ref<JagString> TAG_GT;
    static jvm::Ref<JagString> TAG_LT;
    static jvm::Ref<JagString> TAG_SHAD1;
    static jvm::Ref<JagString> TAB_SHY;
    static jvm::Ref<JagString> TAG_TRANS1;
    static jvm::Ref<JagString> TAG_U1;
    static jvm::Ref<JagString> TAG_STR1;
    static jvm::Ref<JagString> TAB_EURO;
    static jvm::Ref<JagString> TAG_COL2;
    static jvm::Ref<JagString> TAG_SHAD3;
    static jvm::Ref<JagString> TAG_COL1;
    static jvm::Ref<JagString> TAG_U2;
    static jvm::Ref<JagString> TAB_TIMES;
    static jvm::Ref<JagString> TAG_TRANS2;
    static jvm::Ref<JagString> TAG_NBSP;
    static jvm::Ref<JagString> TAG_U3;
    static jvm::Ref<JagString> TAG_BR;
    static jvm::Ref<JagString> TAG_SHAD2;
    static jvm::Ref<JagString> TAG_IMG;
    static jvm::Ref<JagString> TAB_COPY;
    static jvm::Ref<JagString> TAG_STR3;
    static jvm::Ref<JagString> TAG_REG;
    static jvm::Ref<JagString> TAG_STR2;
    static jvm::Ref<JagString> buffer;
    static jvm::JArray<jvm::Ref<JagString> > lines;
    static jvm::Ref<JagString> ESCAPED_GT;
    static jvm::Ref<JagString> ESCAPED_LT;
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
    jvm::JArray<int> nameIconHeights;
    jvm::JArray<int8_t> kerning;
    jvm::JArray<int> glyphWidths;
    jvm::JArray<jvm::Ref<IndexedSprite> > nameIcons;
    int lineHeight = 0;
    jvm::JArray<int> spriteXOffsets;
    jvm::JArray<int> spriteYOffsets;
    jvm::JArray<int> spriteInnerWidths;
    jvm::JArray<int> spriteInnerHeights;
    int paragraphTopPadding{};
    int paragraphBottomPadding{};

    Font(jvm::JArray<int8_t> data, jvm::JArray<int> xOffsets, jvm::JArray<int> yOffsets, jvm::JArray<int> innerWidths, jvm::JArray<int> innerHeights);
    explicit Font(jvm::JArray<int8_t> data);
    virtual ~Font();

    static jvm::Ref<JagString> escape(jvm::Ref<JagString> str);
    static int calculateKerning(jvm::JArray<jvm::JArray<int8_t> > leftGlyphs, jvm::JArray<jvm::JArray<int8_t> > rightGlyphs, jvm::JArray<int> offsets, jvm::JArray<int> widths, jvm::JArray<int> heights, int leftIdx, int rightIdx);
    static jvm::Ref<Font> createFont(jvm::JArray<int8_t> data);
    static jvm::Ref<Font> load(int fontId, jvm::Ref<Js5> spriteJs5, jvm::Ref<Js5> fontJs5);
    int drawInterfaceText(jvm::Ref<JagString> text, int x, int y, int w, int h, int color, int shadow, int alpha, int valign, int halign);
    void render(jvm::Ref<JagString> text, int x, int y);
    virtual void renderGlyph(int glyph, int x, int y, int w, int h, int color) = 0;
    virtual void renderGlyphTransparent(int glyph, int x, int y, int w, int h, int color, int alpha) = 0;
    int getMaxLineWidth(jvm::Ref<JagString> text, int maxWidth);
    void renderLeft(jvm::Ref<JagString> text, int x, int y, int color, int shadow);
    int getStringWidth(jvm::Ref<JagString> text);
    int renderWavyText(jvm::Ref<JagString> text, int x, int y, jvm::Ref<jvm::JRandom> random_, int seed);
    int getParagraphLineCount(jvm::Ref<JagString> text, int width);
    void parseTag(jvm::Ref<JagString> tag);
    int getGlyphWidth(int ch);
    void renderRight(jvm::Ref<JagString> string, int x, int y, int color, int shadow);
    void justify(jvm::Ref<JagString> text, int lineWidth);
    int splitParagraph(jvm::Ref<JagString> text, jvm::JArray<int> widths, jvm::JArray<jvm::Ref<JagString> > result);
    void renderShake(jvm::Ref<JagString> text, int x, int y, int color, int tick, int amplitude);
    int renderParagraphAlpha(jvm::Ref<JagString> text, int x, int y, int w, int h, int color, int shadow, int halign, int valign, int lineSpacing);
    void renderWave2(jvm::Ref<JagString> text, int x, int y, int color, int tick);
    void renderWave(jvm::Ref<JagString> text, int x, int y, int color, int tick);
    void setNameIcons(jvm::JArray<jvm::Ref<IndexedSprite> > icons, jvm::JArray<int> heights);
    void setColors(int rgb, int shadow);
    void renderCenter(jvm::Ref<JagString> text, int x, int y, int color, int shadow);
    void decode(jvm::JArray<int8_t> data);
    void setColors(int rgb, int shadow, int a);
    int renderWavyTextAligned(jvm::Ref<JagString> text, int x, int y, int w, int h, int color, int shadow, int halign, int valign, jvm::Ref<jvm::JRandom> random_, int seed, jvm::JArray<int> bounds);
    void renderOffset(jvm::Ref<JagString> text, int x, int y, jvm::JArray<int> xOffsets, jvm::JArray<int> yOffsets);

    static void clinit();
};

} // namespace rt4

#endif
