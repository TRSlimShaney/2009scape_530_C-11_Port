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

Tile::Tile(int level, int x, int y) {
    scenery = jvm::JArray<jvm::Ref<Scenery> >(5);
    interiorFlags = jvm::JArray<int>(5);
    this->y = y;
    this->level = drawLevel = level;
    this->x = x;
}

Tile::~Tile() {
}

} // namespace rt4
