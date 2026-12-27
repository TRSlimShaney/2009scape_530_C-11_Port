#ifndef RT4_INDEXEDSPRITE_H
#define RT4_INDEXEDSPRITE_H

#include "core/Object.h"
#include "graphics/SpriteSize.h"

namespace rt4 {

class Client;

// A sprite whose pixels are colors of a palette, the first of which is nothing
class IndexedSprite : public Object, public SpriteSize {
public:
    virtual void renderTransparent(Client& client, int x, int y) = 0;
    virtual void renderAlpha(Client& client, int x, int y, int alpha) = 0;  // alpha: 0 to 256

protected:
    IndexedSprite() {}
    explicit IndexedSprite(const SpriteSize& size) : SpriteSize(size) {}
};

} // namespace rt4

#endif
