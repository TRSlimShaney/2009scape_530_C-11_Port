#ifndef RT4_TILE_H
#define RT4_TILE_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class GroundDecor;
class ObjStackEntity;
class PlainTile;
class Scenery;
class ShapedTile;
class Wall;
class WallDecor;

class Tile : public Node {
public:
    bool visible{};
    int sceneryLen{};
    bool checkedBelowLevel{};
    Ref<ShapedTile> shapedTile;
    int sceneryDrawFlags{};
    int sceneryDrawnDirFlags{};
    Ref<GroundDecor> groundDecor;
    int scenerySkipDirFlags{};
    Ref<WallDecor> wallDecor;
    Ref<Wall> wall;
    Ref<Tile> linkedTile;
    bool hasUpdated{};
    Ref<PlainTile> plainTile;
    int wallDrawFlags{};
    Ref<ObjStackEntity> objStack;
    int allInteriorFlags = 0;
    JArray<Ref<Scenery>> scenery;
    JArray<int> interiorFlags;
    int y{};
    int drawLevel{};
    int level{};
    int x{};

    Tile(int level, int x, int y);
    virtual ~Tile();

};

} // namespace rt4

#endif
