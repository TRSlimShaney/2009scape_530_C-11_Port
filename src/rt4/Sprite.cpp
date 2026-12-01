// rt4/Sprite.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Sprite.h"

#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Sprite ----------------------------------------------------------------

// client!qf.<init> ()V
Sprite::Sprite() {
}

Sprite::~Sprite() {
}

// client!qf.a (IIIII)V
void Sprite::renderAngled(jint y, jint angle, jint zoom, jint x) {
    jint scaledW = this->innerWidth << 3;
    jint scaledH = this->innerHeight << 3;
    jint centerX = (x << 4) + (scaledW & 0xF);
    jint centerY = (y << 4) + (scaledH & 0xF);
    this->drawRotatedScaled(scaledW, scaledH, centerX, centerY, angle, zoom);
}


} // namespace rt4
