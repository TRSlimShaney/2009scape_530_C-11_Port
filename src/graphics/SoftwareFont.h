#ifndef RT4_SOFTWAREFONT_H
#define RT4_SOFTWAREFONT_H

#include <cstdint>

#include "core/Array.h"
#include "graphics/Font.h"
#include "graphics/PictureId.h"

namespace rt4 {

class Client;

// One drawn by the software renderer
class SoftwareFont : public Font {
public:
    static Ref<SoftwareFont> load(int id, Js5& sprites, Js5& metrics);  // null if not loaded yet

    SoftwareFont(const Array<int8_t>& data, const SpriteFile& sprites);

    // Not in the original: each pixel as a square of two by two, by either renderer, and without tags. y: the baseline
    int doubledWidth(const Text& text) const;
    void renderDoubled(Client& client, const Text& text, int x, int y, int color) const;

protected:
    virtual void drawGlyph(Client& client, int character, int x, int y, int color, int alpha) override;

private:
    Array<int8_t> pixels_[256];  // not 0 where a character is
    PictureId ids_[256];
};

} // namespace rt4

#endif
