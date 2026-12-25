#include "world/PlainTile.h"

#include "jvm/JavaExternals.h"

namespace rt4 {

PlainTile::PlainTile(int colorSW, int colorSE, int colorNE, int colorNW, int textureId, int flatColor, bool flat) {
    this->colorSE = colorSE;
    this->colorNE = colorNE;
    this->colorSW = colorSW;
    this->flatColor = flatColor;
    this->flat = flat;
    this->colorNW = colorNW;
    this->textureId = textureId;
}

} // namespace rt4
