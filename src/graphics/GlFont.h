#ifndef RT4_GLFONT_H
#define RT4_GLFONT_H

#include "jvm/jvm.h"
#include "graphics/Font.h"

namespace rt4 {

class GlSprite;

class GlFont : public Font {
public:
    static Ref<GlSprite> masked;
    JArray<int> listIds;
    int contextId{};
    int powerOfTwoSize{};
    int textureId = -1;
    int size = 0;

    GlFont(JArray<int8_t> bytes, JArray<int> xOffsets, JArray<int> yOffsets, JArray<int> innerWidths, JArray<int> innerHeights, JArray<JArray<int8_t>> pixels);
    virtual ~GlFont();

    static void clearLineMask();
    static void setLineMask(Ref<GlSprite> sprite);
    virtual void finalize();
    virtual void renderGlyph(int glyph, int x, int y, int width, int height, int color) override;
    virtual void renderGlyphTransparent(int glyph, int x, int y, int width, int height, int color, int alpha) override;
    void createLists();
    void createTexture(JArray<JArray<int8_t>> pixels);
};

} // namespace rt4

#endif
