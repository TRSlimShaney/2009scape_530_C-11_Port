#ifndef RT4_SCENEGRAPH_H
#define RT4_SCENEGRAPH_H

#include <cstdint>
#include <vector>

#include "core/Array.h"

namespace rt4 {

class Entity;
class GlTile;
struct GroundDecor;
template <typename T> class LinkedList;
class ObjStackNode;
class ProjAnimNode;
struct Scenery;
class SpotAnimNode;
class Tile;
struct Wall;
struct WallDecor;

// The part of the world around the player: 104x104 tiles on four levels, and what is on them.
// SceneRenderer draws it. Heights (zFine) go down, in 128ths of a tile like xFine and yFine.
class SceneGraph {
public:
    static const int SIZE = 104;

    // Of the map being shown. There can be another one under the water, with a single level.
    static Array<Array<Array<Ref<Tile>>>> tiles;     // by level, x and y; null if nothing is there
    static Array<Array<Array<int>>> tileHeights;     // of their south-west corners
    static Array<Array<Ref<GlTile>>> meshes;         // the ground in HD, by level
    static void setUnderwater(bool underwater);      // which of the two it is
    static bool hasUnderwater();
    static int levels();

    static Array<Array<Array<int>>> surfaceTileHeights, underwaterTileHeights;
    static Array<Array<Ref<GlTile>>> surfaceMeshes;
    static Array<Array<int>> tileWaterData;  // the color of the water, and above it how deep one can see

    // 1: can't be walked on, 2: a bridge (on level 1), 4: under a roof, 8: drawn with level 0, 16: not
    // drawn when only one level is
    static Array<Array<Array<int8_t>>> renderFlags;

    static Array<Array<Array<Ref<LinkedList<ObjStackNode>>>>> objStacks;  // items on the ground
    static Ref<LinkedList<ProjAnimNode>> projectiles;
    static Ref<LinkedList<SpotAnimNode>> spotanims;

    static int visibility;         // in tiles
    static int startLevel;         // the lowest that is drawn
    static int firstVisibleLevel;  // the lowest that has ground
    static bool levelsHidden;
    static int hueJitter, lightnessJitter;  // the ground's colors are a little different every time
    static bool dynamicMapRegion;           // put together from parts of the map
    static int centralZoneX, centralZoneY;  // in 8 tiles
    static int centralPlane;
    static int currentChunkX, currentChunkY;

    static void init(int tileVisibility, bool withUnderwater);
    static void clear();
    static void setBaseLevel(int level);
    static void bridgeTile(int x, int y);  // moves everything there down a level
    static void mergeNormals();            // after loading

    static bool allLevelsAreVisible();
    static bool isShown(int level, int x, int y);  // of the ground and the objects while loading
    static int getRenderLevel(int y, int x, int plane);
    static int getTileHeight(int level, int xFine, int yFine);
    static Tile& makeTile(int level, int x, int y);  // and those below it, if they aren't there

    // Objects. The layer is one of MapLocs::Layer.
    static int64_t getKey(int level, int layer, int x, int y);  // or 0
    static Ref<Entity>* getEntity(int level, int layer, int x, int y, bool second = false);  // or null; walls can have two
    static bool hasKey(int level, int x, int y, int64_t key);
    static void setWall(int level, int x, int y, int zFine, const Ref<Entity>& primary, const Ref<Entity>& secondary, int primaryFlags, int secondaryFlags, int64_t key);
    static void setWallDecor(int level, int x, int y, int zFine, const Ref<Entity>& primary, const Ref<Entity>& secondary, int flags, int rotation, int xOffset, int yOffset, int64_t key);
    static void moveWallDecor(int level, int x, int y, int wallThickness);  // in 16ths of the usual
    static void setGroundDecor(int level, int x, int y, int zFine, const Ref<Entity>& entity, int64_t key, bool flat);
    static bool addScenery(int level, int x, int y, int zFine, int width, int length, const Ref<Entity>& entity, int64_t key);
    static Ref<Wall> removeWall(int level, int x, int y);
    static Ref<WallDecor> removeWallDecor(int level, int x, int y);
    static Ref<GroundDecor> removeGroundDecor(int level, int x, int y);
    static Ref<Scenery> removeScenery(int level, int x, int y);

    static void setObjStack(int level, int x, int y, int zFine, const Ref<Entity>& primary, int64_t key, const Ref<Entity>& secondary, const Ref<Entity>& tertiary);
    static void removeObjStack(int level, int x, int y);

    // What moves is put there for one frame. isLong: it reaches over the tile behind it.
    static void addMoving(int level, int xFine, int yFine, int zFine, int radius, const Ref<Entity>& entity, int angle, int64_t key, bool isLong);
    static void addMovingOn(int level, int xFine, int yFine, int zFine, const Ref<Entity>& entity, int angle, int64_t key, int xMin, int yMin, int xMax, int yMax);
    static void removeMoving();
    static int movingCount();

    static void clinit();
};

} // namespace rt4

#endif
