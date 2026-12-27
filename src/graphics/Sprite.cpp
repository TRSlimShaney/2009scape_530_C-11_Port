#include "graphics/Sprite.h"

#include "client/Client.h"
#include "core/Arithmetic.h"
#include "core/Object.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/SoftwareSprite.h"

namespace rt4 {

SpriteSize::Stretched SpriteSize::stretch(int x, int y, int boxWidth, int boxHeight) const {
    Stretched to = {x, y, boxWidth, boxHeight, 0, 0, divide(innerWidth << 16, boxWidth), divide(innerHeight << 16, boxHeight)};
    if (xOffset > 0) {
        const int empty = divide((xOffset << 16) + to.stepX - 1, to.stepX);
        to.x += empty;
        to.sourceX = empty * to.stepX - (xOffset << 16);
    }
    if (yOffset > 0) {
        const int empty = divide((yOffset << 16) + to.stepY - 1, to.stepY);
        to.y += empty;
        to.sourceY = empty * to.stepY - (yOffset << 16);
    }
    if (width < innerWidth) to.width = divide((width << 16) + to.stepX - to.sourceX - 1, to.stepX);
    if (height < innerHeight) to.height = divide((height << 16) + to.stepY - to.sourceY - 1, to.stepY);
    return to;
}

Ref<Sprite> Sprite::forRenderer(Client& client, const Ref<SoftwareSprite>& sprite) {
    if (sprite == nullptr || !client.gl.enabled) return sprite;
    return makeRef<GlSprite>(client, *sprite);
}

} // namespace rt4
