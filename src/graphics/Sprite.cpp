#include "graphics/Sprite.h"

#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Sprite::Sprite() {
}

Sprite::~Sprite() {
}

void Sprite::renderAngled(int y, int angle, int zoom, int x) {
    int scaledW = innerWidth << 3;
    int scaledH = innerHeight << 3;
    int centerX = (x << 4) + (scaledW & 0xF);
    int centerY = (y << 4) + (scaledH & 0xF);
    drawRotatedScaled(scaledW, scaledH, centerX, centerY, angle, zoom);
}

} // namespace rt4
