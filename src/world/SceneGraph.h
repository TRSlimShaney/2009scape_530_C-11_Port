#ifndef RT4_SCENEGRAPH_H
#define RT4_SCENEGRAPH_H

#include "jvm/jvm.h"

namespace rt4 {

class SpotAnimNode;
class ProjAnimNode;
class ObjStackNode;
class Node;
class Buffer;
class CollisionMap;
class Entity;
class FloType;
class GlTile;
class GroundDecor;
template <typename T> class HashTable;
class Light;
class LightMesh;
template <typename T> class LinkedList;
class ObjStackEntity;
class Occluder;
class PlainTile;
class Scenery;
class ShapedTile;
class Tile;
class Wall;
class WallDecor;

class SceneGraph {
public:
    static Array<Array<Array<int8_t>>> renderFlags;
    static Array<Array<Array<Ref<LinkedList<ObjStackNode>>>>> objStacks;
    static Array<int> WALL_DRAW_FLAGS;
    static Ref<LinkedList<ProjAnimNode>> projectiles;
    static Ref<LinkedList<SpotAnimNode>> spotanims;
    static Array<int> WALL_SCENERY_DIR_TYPE1;
    static Array<int> WALL_SCENERY_DIR_TYPE2;
    static Array<int> WALL_SCENERY_DIR_TYPE3;
    static Array<int> WALL_SCENERY_DIR_TYPE4;
    static Array<int> WALL_UNCULL_FLAGS;
    static Array<int> WALL_VISIBILITY_FLAGS;
    static Array<int> projectedX;
    static Array<int> screenY;
    static Array<int> screenX;
    static Array<int> projectedZ;
    static Array<int> projectedY;
    static Ref<LinkedList<Node>> tileQueue;
    static Array<Array<Array<Ref<Tile>>>> tiles;
    static Array<Array<Array<int>>> tileHeights;
    static Array<Array<Array<int>>> surfaceTileHeights;
    static int firstVisibleLevel;
    static Array<Ref<Occluder>> activeOccluders;
    static int activeOccluderCount;
    static int sceneryLen;
    static Array<Array<Array<Ref<Tile>>>> surfaceGroundTiles;
    static Array<Array<Ref<GlTile>>> surfaceHdTiles;
    static Array<Array<Array<Ref<Tile>>>> underWaterGroundTiles;
    static Array<Array<Ref<GlTile>>> underWaterHdTiles;
    static Array<Ref<Occluder>> occluders;
    static int width;
    static int length;
    static int occluderCount;
    static Array<Ref<Scenery>> scenery;
    static Array<Ref<Scenery>> sceneryBuffer;
    static Array<Array<Array<int>>> underwaterTileHeights;
    static Array<Array<Ref<GlTile>>> underwaterHdTiles;
    static int levels;
    static int visibility;
    static Array<Array<int>> tileWaterData;
    static Array<Array<Array<int>>> occlusionCache;
    static Array<Array<bool>> visibleTiles;
    static Array<Array<bool>> visibilityPoints;
    static int currentChunkY;
    static int currentChunkX;
    static int lightnessJitter;
    static int hueJitter;
    static int cameraY;
    static int cameraTileY;
    static int sinYaw;
    static int lastUnderwaterFogRange;
    static Array<int> roofGroupMaxHeight;
    static int cosPitch;
    static int lastUnderwaterColor;
    static int sinPitch;
    static Array<int> roofGroupMinX;
    static Array<int> roofGroupMaxZ;
    static Array<int> roofGroupMinZ;
    static Array<int> roofGroupMaxX;
    static int cameraZ;
    static int cameraTileX;
    static int cameraX;
    static int startLevel;
    static int drawCycle;
    static int visibleTileCount;
    static bool levelsHidden;
    static int cosYaw;
    static bool dynamicMapRegion;
    static int centralZoneX;
    static int centralZoneY;
    static int centralPlane;

    static bool allLevelsAreVisible();
    static bool isShown(int level, int x, int y);  // of the ground and the objects while loading
    static Tile& makeTile(int level, int x, int y);  // and those below it, if they aren't there
    static int getTileHeight(int level, int xFine, int yFine);
    static Ref<Wall> removeWall(int level, int x, int y);
    static void clear();
    static Ref<Wall> getWall(int level, int x, int y);
    static Ref<WallDecor> getWallDecor(int level, int x, int y);
    static Ref<Scenery> getScenery(int level, int x, int y);
    static Ref<GroundDecor> getGroundDecor(int level, int x, int y);
    static bool isLocValid(int level, int x, int y, int64_t key);
    static bool isOccluded(int x, int z, int y);
    static int64_t getGroundDecorKey(int level, int x, int y);
    static void setUnderwater(bool underwater);
    static void setGroundDecor(int level, int x, int y, int zFine, Ref<Entity> entity, int64_t key, bool flat);
    static void setWall(int level, int x, int y, int zFine, Ref<Entity> primary, Ref<Entity> secondary, int primaryFlags, int secondaryFlags, int64_t key);
    static void init(int tileVisibility, bool hasUnderWaterMap);
    static int64_t getWallKey(int level, int x, int y);
    static int64_t getWallDecorKey(int level, int x, int y);
    static int64_t getSceneryKey(int level, int x, int y);
    static Ref<WallDecor> removeWallDecor(int level, int x, int y);
    static Ref<Scenery> removeScenery(int level, int x, int y);
    static Ref<GroundDecor> removeGroundDecor(int level, int x, int y);
    static void removeScenery(Ref<Scenery> scenery);
    static void mergeSceneNormals();
    static bool addSceneryEntity(int level, int xMin, int yMin, int xSize, int ySize, int xFine, int yFine, int zFine, Ref<Entity> entity, int orientation, bool temporary, int64_t key);
    static bool add(int level, int xFine, int yFine, int zFine, int radius, Ref<Entity> entity, int orientation, int64_t key, bool extendWithOrientation);
    static void bridgeTile(int x, int y);
    static bool isAreaVisible(int level, int xMin, int xMax, int yMin, int yMax, int height);
    static void setWallDecor(int level, int x, int y, int orientation, Ref<Entity> primary, Ref<Entity> secondary, int flags, int zFine, int xOffset, int yOffset, int64_t key);
    static Ref<ObjStackEntity> removeObjStack(int level, int x, int y);
    static bool hasEntities(Borrowed<Tile> tile);
    static void renderTile(Ref<Tile> startTile, bool checkInterior);
    static bool isTileVisible(int level, int x, int y, int height);
    static bool isWallVisible(int level, int x, int y, int wallFlags);
    static void checkPlaneChange();
    static void mergeGroundDecorNormals(Ref<Entity> entity, int level, int x, int y);
    static void setPlainTile(int camX, int camZ, int camY, int pitch, int yaw, Array<Array<Array<int8_t>>> occlusionData, Array<int> roofMaxHeight, Array<int> roofMinX, Array<int> roofMaxX, Array<int> roofMaxZ, Array<int> roofMinZ, int occlusionLevel, int8_t occlusionFlag, int entityMinX, int entityMinY);
    static void setShapedTile(int camX, int camZ, int camY, Array<Array<Array<int8_t>>> occlusionData, int occlusionLevel, int8_t occlusionFlag, int entityMinX, int entityMinY);
    static void setBaseLevel(int level);
    static void setObjStack(int level, int x, int y, int zFine, Ref<Entity> primary, int64_t key, Ref<Entity> secondary, Ref<Entity> tertiary);
    static void mergeEntityNormals(Ref<Entity> entity, int level, int x, int y, int xSize, int ySize);
    static void setWallDecoration(int level, int x, int y, int walloff);
    static bool addEntity(int level, int x, int y, int zFine, int xSize, int ySize, Ref<Entity> entity, int64_t key);
    static int getRenderLevel(int y, int x, int plane);
    static void drawPlainTile(Ref<PlainTile> tile, int level, int sinPitch, int cosPitch, int cosYaw, int sinYaw, int tileX, int tileY, bool glEnabled);
    static bool isTileOccluded(int level, int x, int y);
    static bool projectToScreen(int xOffset, int zNear, int zFar, int yOffset, int maxDepth);
    static void buildActiveOccluders();
    static bool isRectVisible(int pointX, int pointY, int y0, int y1, int y2, int x0, int x1, int x2);
    static void drawShapedTile(Ref<ShapedTile> tile, int sinPitch, int cosPitch, int cosYaw, int sinYaw, int tileX, int tileY, int level, bool glEnabled);

    static void clinit();
};

} // namespace rt4

#endif
