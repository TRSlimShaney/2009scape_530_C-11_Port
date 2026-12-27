#include "graphics/GlIndexedSprite.h"

#include "client/Client.h"
#include <cstdint>
#include <vector>

#include "graphics/GlRenderer.h"
#include "graphics/HudFilter.h"
#include "platform/OpenGL.h"

namespace rt4 {

namespace {

std::vector<int> argb(const Array<int8_t>& pixels, const Array<int>& palette) {
    std::vector<int> colors(pixels.length());
    for (int i = 0; i < pixels.length(); i++)
        if (pixels[i] != 0) colors[i] = palette[pixels[i] & 0xFF] | (int)0xFF000000;
    return colors;
}

} // namespace

GlIndexedSprite::GlIndexedSprite(Client& client, const SpriteSize& size, const Array<int8_t>& pixels, const Array<int>& palette)
    : IndexedSprite(size), texture_(client, argb(pixels, palette).data(), size.width, size.height) {}

void GlIndexedSprite::renderTransparent(Client& client, int x, int y) {
    client.gl.begin2DReplace();
    texture_.choose();
    const HudFilter filter(client, 0, 0, width, height, 0);
    texture_.draw(x + xOffset, y + yOffset);
}

void GlIndexedSprite::renderAlpha(Client& client, int x, int y, int alpha) {
    client.gl.begin2DModulate();
    texture_.choose();
    const HudFilter filter(client, 0, 0, width, height, HudFilter::Sharp::TINT);
    glColor4f(1.0f, 1.0f, 1.0f, (float)alpha / 256.0f);
    texture_.draw(x + xOffset, y + yOffset);
}

} // namespace rt4
