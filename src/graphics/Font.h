#ifndef RT4_FONT_H
#define RT4_FONT_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "graphics/IndexedSprite.h"
#include "core/Random.h"
#include "core/Text.h"

namespace rt4 {

class Client;
class Js5;
class SpriteFile;

// How wide text is in a font, and where its lines break. Text can have tags in it, such as <col=ff0000>,
// <br>, <img=0> (a name icon) and <lt> for the character <.
class FontMetrics : public Object {
public:
    int lineHeight = 0;  // from the line above to the baseline

    explicit FontMetrics(const Array<int8_t>& data);

    static Text escape(const Text& text);  // with < and > as tags

    void setNameIcons(ArrayView<const Ref<IndexedSprite>> icons) { nameIcons_ = icons.clone(); }

    int getStringWidth(const Text& text) const;
    enum { NO_LIMIT = 0x7FFFFFFF };
    std::vector<Text> splitParagraph(const Text& text, int maxWidth) const;
    int getParagraphLineCount(const Text& text, int maxWidth) const { return (int)splitParagraph(text, maxWidth).size(); }
    int getMaxLineWidth(const Text& text, int maxWidth) const;

protected:
    int advance(int previous, int character) const;  // the character's width, with the kerning after previous (0: none)
    int kerning(int previous, int character) const;
    IndexedSprite* nameIcon(const Text& tag) const;  // the one an img tag names, or null
    static int tagCharacter(const Text& tag);        // the character a tag stands for, or 0

    int widths_[256];

private:
    void readKerning(const Array<int8_t>& data);

    std::vector<int8_t> kerning_;  // for each pair of characters; empty if there is none
    UniqueArray<Ref<IndexedSprite>> nameIcons_;
};

// A font that can be drawn. y is the baseline of the (first) line; shadow is its color or -1.
class Font : public FontMetrics {
public:
    static Ref<Font> load(Client& client, int id, Js5& sprites, Js5& metrics);  // for the current renderer; null if not loaded yet

    void renderLeft(Client& client, const Text& text, int x, int y, int color, int shadow);
    void renderCenter(Client& client, const Text& text, int x, int y, int color, int shadow);
    void renderRight(Client& client, const Text& text, int x, int y, int color, int shadow);
    // In a box. halign: 0 left, 1 center, 2 right, 3 justified; valign: 0 top, 1 middle, 2 bottom, 3 spread
    // out. lineSpacing 0 is the font's own.
    void renderParagraph(Client& client, const Text& text, int x, int y, int width, int height, int color, int shadow, int halign, int valign, int lineSpacing);

    // For what players say
    void renderWave(Client& client, const Text& text, int x, int y, int color, int tick);
    void renderWave2(Client& client, const Text& text, int x, int y, int color, int tick);
    void renderShake(Client& client, const Text& text, int x, int y, int color, int tick, int age);

    // With gaps and an opacity that seed decides, against programs that read the screen. Return how much
    // wider that made the text.
    int renderIrregular(Client& client, const Text& text, int x, int y, Random& random, int seed);
    // bounds: null, or gets x, y, width and height of what was drawn
    int renderIrregular(Client& client, const Text& text, int x, int y, int width, int height, int color, int shadow, int halign, int valign, Random& random, int seed, ArrayView<int> bounds);

protected:
    struct Glyph {
        int xOffset = 0, yOffset = 0, width = 0, height = 0;
    };
    Glyph glyphs_[256];

    Font(const Array<int8_t>& data, const SpriteFile& sprites);

    // x, y: its top left corner; alpha: 256 is opaque
    virtual void drawGlyph(Client& client, int character, int x, int y, int color, int alpha) = 0;

private:
    struct Style {
        const int color, shadow, alpha;                         // what the text started with
        int currentColor, currentShadow, currentAlpha;          // what its tags made of that
        int strikethrough = -1, underline = -1;                 // colors
        int extraPerSpace = 0, extraRest = 0;                   // to justify a line, in 256ths of a pixel

        Style(int color, int shadow, int alpha = 256);
        void reset();
        void apply(const Text& tag);
    };
    typedef std::vector<int> Offsets;  // of each character; empty for none

    void render(Client& client, const Text& text, int x, int y, Style& style, const Offsets& xOffsets = Offsets(), const Offsets& yOffsets = Offsets());
    void renderMoved(Client& client, const Text& text, int x, int y, int color, const Offsets& xOffsets, const Offsets& yOffsets);
    void justify(const Text& line, int width, Style& style) const;

    int topPadding_, bottomPadding_;  // from the top of the box to the first baseline, and from the last to its bottom
};

} // namespace rt4

#endif
