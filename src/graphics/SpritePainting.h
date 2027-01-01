// Not in the original: the sprites' and fonts' way to ChipPainter. Each returns false if the software renderer has to draw.
#ifndef RT4_SPRITEPAINTING_H
#define RT4_SPRITEPAINTING_H

#include <cmath>

#include "client/Client.h"
#include "graphics/ChipPainter.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SpriteSize.h"

namespace rt4 {
namespace painting {

typedef ChipPainter::Source Source;

inline ChipPainter::Clip clipOf(Client& client) { return {client.raster.clipLeft, client.raster.clipTop, client.raster.clipRight, client.raster.clipBottom}; }

// At x, y, in its own size
inline bool draw(Client& client, const Source& source, int x, int y, int alpha = 256, int tint = 0xFFFFFF) {
    ChipPainter* const chip = client.raster.chip();
    if (chip == nullptr) return false;
    const float width = (float)source.width, height = (float)source.height;
    chip->draw(clipOf(client), source, (float)x, (float)y, width, height, 0, 0, width, height, alpha, tint);
    return true;
}

inline bool drawMirrored(Client& client, const Source& source, int x, int y) {
    ChipPainter* const chip = client.raster.chip();
    if (chip == nullptr) return false;
    const float width = (float)source.width, height = (float)source.height;
    chip->draw(clipOf(client), source, (float)x, (float)y, width, height, width, 0, 0, height);
    return true;
}

inline bool drawStretched(Client& client, const Source& source, const SpriteSize& sprite, int x, int y, int boxWidth, int boxHeight, int alpha = 256, int tint = 0xFFFFFF) {
    ChipPainter* const chip = client.raster.chip();
    if (chip == nullptr) return false;
    if (boxWidth <= 0 || boxHeight <= 0 || sprite.innerWidth <= 0 || sprite.innerHeight <= 0) return true;
    const float scaleX = (float)boxWidth / (float)sprite.innerWidth, scaleY = (float)boxHeight / (float)sprite.innerHeight, width = (float)source.width, height = (float)source.height;
    chip->draw(clipOf(client), source, (float)x + (float)sprite.xOffset * scaleX, (float)y + (float)sprite.yOffset * scaleY, width * scaleX, height * scaleY, 0, 0, width, height, alpha, tint);
    return true;
}

// As Sprite::renderAngled
inline bool drawAngled(Client& client, const Source& source, const SpriteSize& sprite, int x, int y, int angle, int zoom) {
    ChipPainter* const chip = client.raster.chip();
    if (chip == nullptr) return false;
    if (zoom == 0) return true;
    const float turned = (float)(angle & 0xFFFF) * 9.58738e-5f, scale = 4096.0f / (float)zoom;
    const float middleX = (float)x + (sprite.innerWidth & 1 ? 0.5f : 0), middleY = (float)y + (sprite.innerHeight & 1 ? 0.5f : 0);
    chip->drawTurned(clipOf(client), source, {middleX, middleY, (float)sprite.innerWidth / 2 - (float)sprite.xOffset, (float)sprite.innerHeight / 2 - (float)sprite.yOffset, -std::sin(turned) * scale, std::cos(turned) * scale});
    return true;
}

} // namespace painting
} // namespace rt4

#endif
