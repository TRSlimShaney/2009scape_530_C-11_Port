// rt4/PlainTile.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/PlainTile.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- PlainTile -------------------------------------------------------------

// client!rh.<init> (IIIIIIZ)V
PlainTile::PlainTile(jint colorSW, jint colorSE, jint colorNE, jint colorNW, jint textureId, jint flatColor, jboolean flat) {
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
