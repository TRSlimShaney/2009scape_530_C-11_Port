#include "world/Tile.h"

#include "core/Node.h"
#include "world/GroundDecor.h"
#include "world/ObjStackEntity.h"
#include "world/PlainTile.h"
#include "world/Scenery.h"
#include "world/ShapedTile.h"
#include "world/Wall.h"
#include "world/WallDecor.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Tile::Tile(int level, int x, int y) {
    scenery = JArray<Ref<Scenery>>(5);
    interiorFlags = JArray<int>(5);
    this->y = y;
    this->level = drawLevel = level;
    this->x = x;
}

Tile::~Tile() = default;

} // namespace rt4
