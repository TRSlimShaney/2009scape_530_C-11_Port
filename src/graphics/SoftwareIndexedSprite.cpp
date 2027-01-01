#include "graphics/SoftwareIndexedSprite.h"

#include <algorithm>
#include <cstdint>

#include "graphics/SoftwareBlit.h"
#include "graphics/SpritePainting.h"

namespace rt4 {

namespace {

painting::Source sourceOf(const SoftwareIndexedSprite& sprite) { return {sprite.id.get(), painting::Source::INDEXED, sprite.width, sprite.height, sprite.pixels.data(), sprite.palette.data(), false}; }

} // namespace

SoftwareIndexedSprite::SoftwareIndexedSprite(int width, int height) : pixels(width * height), palette(0) {
    innerWidth = this->width = width;
    innerHeight = this->height = height;
}

void SoftwareIndexedSprite::renderTransparent(Client& client, int x, int y) {
    if (painting::draw(client, sourceOf(*this), x + xOffset, y + yOffset)) return;
    const int* const colors = palette.data();
    blit::copy(client, pixels.data(), width, height, x + xOffset, y + yOffset, [colors](int& target, int8_t pixel) {
        if (pixel != 0) target = colors[(uint8_t)pixel];
    });
}

void SoftwareIndexedSprite::renderAlpha(Client& client, int x, int y, int alpha) {
    if (painting::draw(client, sourceOf(*this), x + xOffset, y + yOffset, alpha)) return;
    const int* const colors = palette.data();
    blit::copy(client, pixels.data(), width, height, x + xOffset, y + yOffset, [colors, alpha](int& target, int8_t pixel) {
        if (pixel != 0) target = blit::blend(colors[(uint8_t)pixel], target, alpha);
    });
}

void SoftwareIndexedSprite::renderScaled(Client& client, int x, int y, int boxWidth, int boxHeight) {
    if (painting::drawStretched(client, sourceOf(*this), *this, x, y, boxWidth, boxHeight)) return;
    const int* const colors = palette.data();
    blit::copyStretched(client, pixels.data(), width, stretch(x, y, boxWidth, boxHeight), [colors](int& target, int8_t pixel) {
        if (pixel != 0) target = colors[(uint8_t)pixel];
    });
}

void SoftwareIndexedSprite::renderScaledTinted(Client& client, int x, int y, int boxWidth, int boxHeight, int tint) {
    if (painting::drawStretched(client, sourceOf(*this), *this, x, y, boxWidth, boxHeight, 256, tint)) return;
    const int* const colors = palette.data();
    const int red = (tint >> 16) & 0xFF, green = (tint >> 8) & 0xFF, blue = tint & 0xFF;
    blit::copyStretched(client, pixels.data(), width, stretch(x, y, boxWidth, boxHeight), [=](int& target, int8_t pixel) {
        if (pixel == 0) return;
        const int color = colors[(uint8_t)pixel];
        target = ((((color >> 16) & 0xFF) * red >> 8) << 16) + ((((color >> 8) & 0xFF) * green >> 8) << 8) + ((color & 0xFF) * blue >> 8);
    });
}

void SoftwareIndexedSprite::adjustPalette(int red, int green, int blue) {
    id.changed();
    const auto adjusted = [](int value, int change) { return std::max(0, std::min((value & 0xFF) + change, 255)); };
    for (int& color : palette)
        color = (adjusted(color >> 16, red) << 16) + (adjusted(color >> 8, green) << 8) + adjusted(color, blue);
}

void SoftwareIndexedSprite::rotate() {
    id.changed();
    const Array<int8_t> rotated(width * height);
    int at = 0;
    for (int x = 0; x < width; x++)
        for (int y = height - 1; y >= 0; y--) rotated[at++] = pixels[x + y * width];
    pixels = rotated;
    const int left = innerHeight - height - yOffset;
    yOffset = xOffset;
    xOffset = left;
    std::swap(width, height);
    std::swap(innerWidth, innerHeight);
}

void SoftwareIndexedSprite::fillBox() {
    if (width == innerWidth && height == innerHeight) return;
    const Array<int8_t> filled(innerWidth * innerHeight);
    for (int y = 0; y < height; y++) std::copy_n(pixels.data() + y * width, width, filled.data() + (y + yOffset) * innerWidth + xOffset);
    id.changed();
    pixels = filled;
    width = innerWidth;
    height = innerHeight;
    xOffset = yOffset = 0;
}

void SoftwareIndexedSprite::clear() {
    id.changed();
    std::fill(pixels.begin(), pixels.end(), (int8_t)0);
}

} // namespace rt4
