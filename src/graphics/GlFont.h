#ifndef RT4_GLFONT_H
#define RT4_GLFONT_H

#include <cstdint>

#include "core/Array.h"
#include "graphics/Font.h"

namespace rt4 {

class GlSprite;

// A font on the graphics card: one texture with 16 by 16 characters
class GlFont : public Font {
public:
    GlFont(const Array<int8_t>& data, const SpriteFile& sprites);
    virtual ~GlFont();

    // Opaque text is only drawn where the mask, at the corner of the clip, has pixels.
    static void setLineMask(const Ref<GlSprite>& mask);
    static void clearLineMask();

protected:
    virtual void drawGlyph(int character, int x, int y, int color, int alpha) override;

private:
    int texture_, textureSize_, lists_[256];
    const int context_;
};

} // namespace rt4

#endif
