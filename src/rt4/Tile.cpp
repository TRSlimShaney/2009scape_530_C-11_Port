// rt4/Tile.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Tile.h"

#include "rt4/GroundDecor.h"
#include "rt4/Node.h"
#include "rt4/ObjStackEntity.h"
#include "rt4/PlainTile.h"
#include "rt4/Scenery.h"
#include "rt4/ShapedTile.h"
#include "rt4/Wall.h"
#include "rt4/WallDecor.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Tile ------------------------------------------------------------------

// client!bj.<init> (III)V
Tile::Tile(jint level, jint x, jint y) {
    this->scenery = jvm::JArray<jvm::Ref<Scenery> >(5);  // field initializer
    this->interiorFlags = jvm::JArray<jint>(5);  // field initializer
    this->y = y;
    this->level = this->drawLevel = level;
    this->x = x;
}

Tile::~Tile() {
}


} // namespace rt4
