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
    jvm::Ref<ShapedTile> shapedTile;
    int sceneryDrawFlags{};
    int sceneryDrawnDirFlags{};
    jvm::Ref<GroundDecor> groundDecor;
    int scenerySkipDirFlags{};
    jvm::Ref<WallDecor> wallDecor;
    jvm::Ref<Wall> wall;
    jvm::Ref<Tile> linkedTile;
    bool hasUpdated{};
    jvm::Ref<PlainTile> plainTile;
    int wallDrawFlags{};
    jvm::Ref<ObjStackEntity> objStack;
    int allInteriorFlags = 0;
    jvm::JArray<jvm::Ref<Scenery> > scenery;
    jvm::JArray<int> interiorFlags;
    int y{};
    int drawLevel{};
    int level{};
    int x{};

    Tile(int level, int x, int y);
    virtual ~Tile();

};

} // namespace rt4

#endif
