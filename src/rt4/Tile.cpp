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

Tile::Tile(int level, int x, int y) {
    scenery = JArray<Ref<Scenery>>(5);
    interiorFlags = JArray<int>(5);
    this->y = y;
    this->level = drawLevel = level;
    this->x = x;
}

Tile::~Tile() {
}

} // namespace rt4
