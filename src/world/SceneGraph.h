#ifndef RT4_SCENEGRAPH_H
#define RT4_SCENEGRAPH_H

#include <functional>
#include <memory>
#include <cstdint>
#include <vector>

#include "core/Grid.h"
#include "core/Owned.h"

namespace rt4 {

class Client;
class Entity;
class GlTile;
struct GroundDecor;
template <typename T> class LinkedList;
struct Scenery;
class SoftwareIndexedSprite;
class Tile;
struct Wall;
struct WallDecor;

// The part of the world around the player: 104x104 tiles on four levels, and what is on them.
// SceneRenderer draws it. Heights (zFine) go down, in 128ths of a tile like xFine and yFine.
class SceneGraph {
    Client& client_;

public:
    explicit SceneGraph(Client& client);
    ~SceneGraph();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only SceneGraph.cpp knows

    static const int SIZE = 104;

    struct Map {
        LevelGrids<Owned<Tile>> tiles;           // null where nothing is
        LevelGrids<int> heights;               // of the tiles' south-west corners; empty before a map is loaded
        std::vector<Owned<GlTile>> meshes[4];    // the ground in HD, of each level
    };
    Map surface;
    Map underwater;  // with a single level, or without any
    bool hasUnderwater();

    // The one that is being loaded or drawn
    LevelGrids<Owned<Tile>>& tiles() { return shown->tiles; }
    LevelGrids<int>& tileHeights() { return shown->heights; }
    std::vector<Owned<GlTile>>* meshes() { return shown->meshes; }
    void setUnderwater(bool underwater);
    bool isUnderwater() { return shown == &underwater; }
    int levels();

    Grid<int> tileWaterData;  // the color of the water, and above it how deep one can see

    // 1: can't be walked on, 2: a bridge (on level 1), 4: under a roof, 8: drawn with level 0, 16: not
    // drawn when only one level is
    LevelGrids<int8_t> renderFlags{4, SIZE, SIZE};

    int visibility = 0;         // in tiles
    int startLevel = 0;         // the lowest that is drawn
    int firstVisibleLevel = 99;  // the lowest that has ground
    bool levelsHidden = false;
    int hueJitter = 0, lightnessJitter = 0;
    void pickTint();  // the ground's colors are a little different every time
    bool dynamicMapRegion = false;           // put together from parts of the map
    int centralZoneX = 0, centralZoneY = 0;  // in 8 tiles
    int centralPlane = 0;
    int currentChunkX = 0, currentChunkY = 0;

    void init(int tileVisibility, bool withUnderwater);
    void clear();
    void setBaseLevel(int level);
    void bridgeTile(int x, int y);  // moves everything there down a level
    void mergeNormals();            // after loading
    // The same for one tile. finish(entity) is called for each that is done. areBridged: whether bridges were moved down.
    void mergeNormals(int level, int x, int y, bool areBridged, const std::function<void(Ref<Entity>&)>& finish);
    bool isBridge(int x, int y) { return (renderFlags.at(1, x, y) & 2) != 0; }
    Tile* tileOfGround(int level, int x, int y);  // by the level it had before bridges were moved down; or null
    void packModels();              // SD's, once they are only drawn

    bool allLevelsAreVisible();
    bool isBehindLogin = false;  // not in the original: there SD shows all levels, too, or some places would be bare ground
    bool isShown(int level, int x, int y);  // of the ground and the objects while loading
    int getRenderLevel(int y, int x, int plane);
    int getTileHeight(int level, int xFine, int yFine);
    Tile& makeTile(int level, int x, int y);  // and those below it, if they aren't there

    // Objects. The layer is one of MapLocs::Layer.
    int64_t getKey(int level, int layer, int x, int y);  // or 0
    Ref<Entity>* getEntity(int level, int layer, int x, int y, bool second = false);  // or null; walls can have two
    bool hasKey(int level, int x, int y, int64_t key);
    void setWall(int level, int x, int y, int zFine, const Ref<Entity>& primary, const Ref<Entity>& secondary, int primaryFlags, int secondaryFlags, int64_t key);
    void setWallDecor(int level, int x, int y, int zFine, const Ref<Entity>& primary, const Ref<Entity>& secondary, int flags, int rotation, int xOffset, int yOffset, int64_t key);
    void moveWallDecor(int level, int x, int y, int wallThickness);  // in 16ths of the usual
    void setGroundDecor(int level, int x, int y, int zFine, const Ref<Entity>& entity, int64_t key, bool flat);
    bool addScenery(int level, int x, int y, int zFine, int width, int length, const Ref<Entity>& entity, int64_t key);
    Owned<Wall> removeWall(int level, int x, int y);
    Owned<WallDecor> removeWallDecor(int level, int x, int y);
    Owned<GroundDecor> removeGroundDecor(int level, int x, int y);
    Ref<Scenery> removeScenery(int level, int x, int y);

    void setObjStack(int level, int x, int y, int zFine, const Ref<Entity>& primary, int64_t key, const Ref<Entity>& secondary, const Ref<Entity>& tertiary);
    void removeObjStack(int level, int x, int y);

    // What moves is put there for one frame. isLong: it reaches over the tile behind it.
    void addMoving(int level, int xFine, int yFine, int zFine, int radius, const Ref<Entity>& entity, int angle, int64_t key, bool isLong);
    void addMovingOn(int level, int xFine, int yFine, int zFine, const Ref<Entity>& entity, int angle, int64_t key, int xMin, int yMin, int xMax, int yMax);
    void removeMoving();
    int movingCount();

    Ref<SoftwareIndexedSprite> spareShadow;  // of an object that changed, to be used again

private:
    Map* shown = &surface;
};

} // namespace rt4

#endif
