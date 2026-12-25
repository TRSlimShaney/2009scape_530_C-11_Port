#ifndef RT4_FONT_H
#define RT4_FONT_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class IndexedSprite;
class Js5;

class Font : public SecondaryNode {  // Java abstract class
public:
    static Text buffer;
    static JArray<Text> lines;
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

    static Text escape(Text str);
    static int calculateKerning(JArray<JArray<int8_t>> leftGlyphs, JArray<JArray<int8_t>> rightGlyphs, JArray<int> offsets, JArray<int> widths, JArray<int> heights, int leftIdx, int rightIdx);
    static Ref<Font> createFont(JArray<int8_t> data);
    static Ref<Font> load(int fontId, Ref<Js5> spriteJs5, Ref<Js5> fontJs5);
    int drawInterfaceText(Text text, int x, int y, int w, int h, int color, int shadow, int alpha, int valign, int halign);
    void render(Text text, int x, int y);
    virtual void renderGlyph(int glyph, int x, int y, int w, int h, int color) = 0;
    virtual void renderGlyphTransparent(int glyph, int x, int y, int w, int h, int color, int alpha) = 0;
    int getMaxLineWidth(Text text, int maxWidth);
    void renderLeft(Text text, int x, int y, int color, int shadow);
    int getStringWidth(Text text);
    int renderWavyText(Text text, int x, int y, Ref<jvm::JRandom> random_, int seed);
    int getParagraphLineCount(Text text, int width);
    void parseTag(Text tag);
    int getGlyphWidth(int ch);
    void renderRight(Text string, int x, int y, int color, int shadow);
    void justify(Text text, int lineWidth);
    int splitParagraph(Text text, JArray<int> widths, JArray<Text> result);
    void renderShake(Text text, int x, int y, int color, int tick, int amplitude);
    int renderParagraphAlpha(Text text, int x, int y, int w, int h, int color, int shadow, int halign, int valign, int lineSpacing);
    void renderWave2(Text text, int x, int y, int color, int tick);
    void renderWave(Text text, int x, int y, int color, int tick);
    void setNameIcons(JArray<Ref<IndexedSprite>> icons, JArray<int> heights);
    void setColors(int rgb, int shadow);
    void renderCenter(Text text, int x, int y, int color, int shadow);
    void decode(JArray<int8_t> data);
    void setColors(int rgb, int shadow, int a);
    int renderWavyTextAligned(Text text, int x, int y, int w, int h, int color, int shadow, int halign, int valign, Ref<jvm::JRandom> random_, int seed, JArray<int> bounds);
    void renderOffset(Text text, int x, int y, JArray<int> xOffsets, JArray<int> yOffsets);

    static void clinit();
};

} // namespace rt4

#endif
