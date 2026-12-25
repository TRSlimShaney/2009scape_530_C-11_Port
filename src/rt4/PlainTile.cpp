#include "rt4/PlainTile.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

PlainTile::PlainTile(int colorSW, int colorSE, int colorNE, int colorNW, int textureId, int flatColor, bool flat) {
    this->colorSE = colorSE;
    this->colorNE = colorNE;
    this->colorSW = colorSW;
    this->flatColor = flatColor;
    this->flat = flat;
    this->colorNW = colorNW;
    this->textureId = textureId;
}

PlainTile::~PlainTile() {
}

} // namespace rt4
