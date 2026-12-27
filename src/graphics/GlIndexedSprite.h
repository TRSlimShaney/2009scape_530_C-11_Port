#ifndef RT4_GLINDEXEDSPRITE_H
#define RT4_GLINDEXEDSPRITE_H

#include <cstdint>

#include "core/Array.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SpriteTexture.h"

namespace rt4 {

class Client;

// One on the graphics card
class GlIndexedSprite : public IndexedSprite {
public:
    GlIndexedSprite(Client& client, const SpriteSize& size, const Array<int8_t>& pixels, const Array<int>& palette);

    virtual void renderTransparent(Client& client, int x, int y) override;
    virtual void renderAlpha(Client& client, int x, int y, int alpha) override;

private:
    SpriteTexture texture_;
};

} // namespace rt4

#endif
