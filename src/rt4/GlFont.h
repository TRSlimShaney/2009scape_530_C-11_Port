#ifndef RT4_GLFONT_H
#define RT4_GLFONT_H

#include "jvm/jvm.h"
#include "rt4/Font.h"

namespace rt4 {

class GlSprite;

class GlFont : public Font {
public:
    static jvm::Ref<GlSprite> masked;
    jvm::JArray<int> listIds;
    int contextId{};
    int powerOfTwoSize{};
    int textureId = -1;
    int size = 0;

    GlFont(jvm::JArray<int8_t> bytes, jvm::JArray<int> xOffsets, jvm::JArray<int> yOffsets, jvm::JArray<int> innerWidths, jvm::JArray<int> innerHeights, jvm::JArray<jvm::JArray<int8_t> > pixels);
    virtual ~GlFont();

    static void clearLineMask();
    static void setLineMask(jvm::Ref<GlSprite> sprite);
    virtual void finalize();
    virtual void renderGlyph(int glyph, int x, int y, int width, int height, int color) override;
    virtual void renderGlyphTransparent(int glyph, int x, int y, int width, int height, int color, int alpha) override;
    void createLists();
    void createTexture(jvm::JArray<jvm::JArray<int8_t> > pixels);
};

} // namespace rt4

#endif
