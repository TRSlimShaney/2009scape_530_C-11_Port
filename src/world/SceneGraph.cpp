#include "world/SceneGraph.h"

#include <cmath>

#include "config/GlobalConfig.h"
#include "config/Preferences.h"
#include "core/Arrays.h"
#include "core/ColorUtils.h"
#include "core/LinkedList.h"
#include "core/MathUtils.h"
#include "core/Node.h"
#include "graphics/Atmosphere.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlTile.h"
#include "graphics/Materials.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/Textures.h"
#include "net/LoginManager.h"
#include "script/ScriptRunner.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "world/Entity.h"
#include "world/GroundDecor.h"
#include "world/LightingManager.h"
#include "world/ObjStackEntity.h"
#include "world/ObjStackNode.h"
#include "world/Occluder.h"
#include "world/ParticleSystem.h"
#include "world/PlainTile.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/ProjAnimNode.h"
#include "world/Scenery.h"
#include "world/ShadowManager.h"
#include "world/ShapedTile.h"
#include "world/SpotAnimNode.h"
#include "world/Tile.h"
#include "world/Wall.h"
#include "world/WallDecor.h"
#include "jvm/JavaExternals.h"
#include "platform/OpenGL.h"

namespace rt4 {

Array<Array<Array<int8_t>>> SceneGraph::renderFlags = newArray3D<int8_t>(4, 104, 104);
Array<Array<Array<Ref<LinkedList<ObjStackNode>>>>> SceneGraph::objStacks = newArray3D<Ref<LinkedList<ObjStackNode>>>(4, 104, 104);
Array<int> SceneGraph::WALL_DRAW_FLAGS = Array<int>{76, 8, 137, 4, 0, 1, 38, 2, 19};
Ref<LinkedList<ProjAnimNode>> SceneGraph::projectiles = makeRef<LinkedList<ProjAnimNode>>();
Ref<LinkedList<SpotAnimNode>> SceneGraph::spotanims = makeRef<LinkedList<SpotAnimNode>>();
Array<int> SceneGraph::WALL_SCENERY_DIR_TYPE1 = Array<int>{0, 0, 2, 0, 0, 2, 1, 1, 0};
Array<int> SceneGraph::WALL_SCENERY_DIR_TYPE2 = Array<int>{2, 0, 0, 2, 0, 0, 0, 4, 4};
Array<int> SceneGraph::WALL_SCENERY_DIR_TYPE3 = Array<int>{0, 4, 4, 8, 0, 0, 8, 0, 0};
Array<int> SceneGraph::WALL_SCENERY_DIR_TYPE4 = Array<int>{1, 1, 0, 0, 0, 8, 0, 0, 8};
Array<int> SceneGraph::WALL_UNCULL_FLAGS = Array<int>{160, 192, 80, 96, 0, 144, 80, 48, 160};
Array<int> SceneGraph::WALL_VISIBILITY_FLAGS = Array<int>{19, 55, 38, 155, 255, 110, 137, 205, 76};
Array<int> SceneGraph::projectedX = Array<int>(6);
Array<int> SceneGraph::screenY = Array<int>(6);
Array<int> SceneGraph::screenX = Array<int>(6);
Array<int> SceneGraph::projectedZ = Array<int>(6);
Array<int> SceneGraph::projectedY = Array<int>(6);
Ref<LinkedList<Node>> SceneGraph::tileQueue = makeRef<LinkedList<Node>>();
Array<Array<Array<Ref<Tile>>>> SceneGraph::tiles;
Array<Array<Array<int>>> SceneGraph::tileHeights;
Array<Array<Array<int>>> SceneGraph::surfaceTileHeights;
int SceneGraph::firstVisibleLevel = 99;
Array<Ref<Occluder>> SceneGraph::activeOccluders;
int SceneGraph::activeOccluderCount = 0;
int SceneGraph::sceneryLen = 0;
Array<Array<Array<Ref<Tile>>>> SceneGraph::surfaceGroundTiles;
Array<Array<Ref<GlTile>>> SceneGraph::surfaceHdTiles;
Array<Array<Array<Ref<Tile>>>> SceneGraph::underWaterGroundTiles;
Array<Array<Ref<GlTile>>> SceneGraph::underWaterHdTiles;
Array<Ref<Occluder>> SceneGraph::occluders;
int SceneGraph::width;
int SceneGraph::length;
int SceneGraph::occluderCount;
Array<Ref<Scenery>> SceneGraph::scenery;
Array<Ref<Scenery>> SceneGraph::sceneryBuffer;
Array<Array<Array<int>>> SceneGraph::underwaterTileHeights;
Array<Array<Ref<GlTile>>> SceneGraph::underwaterHdTiles;
int SceneGraph::levels;
int SceneGraph::visibility;
Array<Array<int>> SceneGraph::tileWaterData;
Array<Array<Array<int>>> SceneGraph::occlusionCache;
Array<Array<bool>> SceneGraph::visibleTiles;
Array<Array<bool>> SceneGraph::visibilityPoints;
int SceneGraph::currentChunkY;
int SceneGraph::currentChunkX;
int SceneGraph::lightnessJitter;
int SceneGraph::hueJitter;
int SceneGraph::cameraY;
int SceneGraph::cameraTileY;
int SceneGraph::sinYaw;
int SceneGraph::lastUnderwaterFogRange = -1;
Array<int> SceneGraph::roofGroupMaxHeight;
int SceneGraph::cosPitch;
int SceneGraph::lastUnderwaterColor = -1;
int SceneGraph::sinPitch;
Array<int> SceneGraph::roofGroupMinX;
Array<int> SceneGraph::roofGroupMaxZ;
Array<int> SceneGraph::roofGroupMinZ;
Array<int> SceneGraph::roofGroupMaxX;
int SceneGraph::cameraZ;
int SceneGraph::cameraTileX;
int SceneGraph::cameraX;
int SceneGraph::startLevel = 0;
int SceneGraph::drawCycle;
int SceneGraph::visibleTileCount = 0;
bool SceneGraph::levelsHidden = false;
int SceneGraph::cosYaw;
bool SceneGraph::dynamicMapRegion = false;
int SceneGraph::centralZoneX;
int SceneGraph::centralZoneY;
int SceneGraph::centralPlane = 0;

bool SceneGraph::allLevelsAreVisible() {
    return GlRenderer::enabled || Preferences::allLevelsVisible;
}

bool SceneGraph::isShown(int level, int x, int y) {
    if (allLevelsAreVisible() || (renderFlags[0][x][y] & 2) != 0) return true;
    return (renderFlags[level][x][y] & 16) == 0 && getRenderLevel(y, x, level) == centralPlane;
}

Tile& SceneGraph::makeTile(int level, int x, int y) {
    for (int l = level; l >= 0; l--) {
        if (tiles[l][x][y] == nullptr) tiles[l][x][y] = makeRef<Tile>(l, x, y);
    }
    return *tiles[level][x][y];
}

int SceneGraph::getTileHeight(int level, int xFine, int yFine) {
    if (tileHeights == nullptr) {
        return 0;
    }
    int x = xFine >> 7;
    int y = yFine >> 7;
    if ((x < 0) || (y < 0) || (x > 103) || (y > 103)) {
        return 0;
    }
    int xFine2 = xFine & 0x7F;
    int yFine2 = yFine & 0x7F;
    int virtualLevel = level;
    if (level < 3 && (renderFlags[1][x][y] & 0x2) == 2) {
        virtualLevel = level + 1;
    }
    int heightZ0 = (xFine2 * tileHeights[virtualLevel][x + 1][y + 1] + tileHeights[virtualLevel][x][y + 1] * (128 - xFine2)) >> 7;
    int heightZ1 = (xFine2 * tileHeights[virtualLevel][x + 1][y] + (128 - xFine2) * tileHeights[virtualLevel][x][y]) >> 7;
    return (yFine2 * heightZ0 + (128 - yFine2) * heightZ1) >> 7;
}

Ref<Wall> SceneGraph::removeWall(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        Ref<Wall> wall = tile->wall;
        tile->wall = nullptr;
        return wall;
    }
}

void SceneGraph::clear() {
    int i = 0;
    int x = 0;
    int y = 0;
    if (surfaceGroundTiles != nullptr) {
        for (i = 0; i < surfaceGroundTiles.length(); i++) {
            for (x = 0; x < width; x++) {
                for (y = 0; y < length; y++) {
                    surfaceGroundTiles[i][x][y] = nullptr;
                }
            }
        }
    }
    surfaceHdTiles = nullptr;
    if (underWaterGroundTiles != nullptr) {
        for (i = 0; i < underWaterGroundTiles.length(); i++) {
            for (x = 0; x < width; x++) {
                for (y = 0; y < length; y++) {
                    underWaterGroundTiles[i][x][y] = nullptr;
                }
            }
        }
    }
    underWaterHdTiles = nullptr;
    occluderCount = 0;
    if (occluders != nullptr) {
        for (i = 0; i < occluderCount; i++) {
            occluders[i] = nullptr;
        }
    }
    if (scenery != nullptr) {
        for (i = 0; i < sceneryLen; i++) {
            scenery[i] = nullptr;
        }
        sceneryLen = 0;
    }
    if (sceneryBuffer != nullptr) {
        for (i = 0; i < sceneryBuffer.length(); i++) {
            sceneryBuffer[i] = nullptr;
        }
    }
}

Ref<Wall> SceneGraph::getWall(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    return tile == nullptr ? Ref<Wall>() : tile->wall;
}

Ref<WallDecor> SceneGraph::getWallDecor(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    return tile == nullptr ? Ref<WallDecor>() : tile->wallDecor;
}

Ref<Scenery> SceneGraph::getScenery(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    }
    for (int i = 0; i < tile->sceneryLen; i++) {
        Ref<Scenery> scenery = tile->scenery[i];
        if (((scenery->key >> 29) & INT64_C(3)) == INT64_C(2) && scenery->xMin == x && scenery->yMin == y) {
            return scenery;
        }
    }
    return nullptr;
}

Ref<GroundDecor> SceneGraph::getGroundDecor(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    return (tile == nullptr) || (tile->groundDecor == nullptr) ? Ref<GroundDecor>() : tile->groundDecor;
}

bool SceneGraph::isLocValid(int level, int x, int y, int64_t key) {
    Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return false;
    } else if (tile->wall != nullptr && tile->wall->key == key) {
        return true;
    } else if (tile->wallDecor != nullptr && tile->wallDecor->key == key) {
        return true;
    } else if (tile->groundDecor != nullptr && tile->groundDecor->key == key) {
        return true;
    } else {
        for (int i = 0; i < tile->sceneryLen; i++) {
            if (tile->scenery[i]->key == key) {
                return true;
            }
        }
        return false;
    }
}

bool SceneGraph::isOccluded(int x, int z, int y) {
    for (int i = 0; i < activeOccluderCount; i++) {
        Borrowed<Occluder> occluder = activeOccluders[i];
        int delta = 0;
        int boundMin1 = 0;
        int boundMax1 = 0;
        int boundMin2 = 0;
        int boundMax2 = 0;
        if (occluder->direction == 1) {
            delta = occluder->minX - x;
            if (delta > 0) {
                boundMin1 = occluder->minY + ((occluder->nearYSlope * delta) >> 8);
                boundMax1 = occluder->maxY + ((occluder->farYSlope * delta) >> 8);
                boundMin2 = occluder->minZ + ((occluder->nearZSlope * delta) >> 8);
                boundMax2 = occluder->maxZ + ((occluder->farZSlope * delta) >> 8);
                if (y >= boundMin1 && y <= boundMax1 && z >= boundMin2 && z <= boundMax2) {
                    return true;
                }
            }
        } else if (occluder->direction == 2) {
            delta = x - occluder->minX;
            if (delta > 0) {
                boundMin1 = occluder->minY + ((occluder->nearYSlope * delta) >> 8);
                boundMax1 = occluder->maxY + ((occluder->farYSlope * delta) >> 8);
                boundMin2 = occluder->minZ + ((occluder->nearZSlope * delta) >> 8);
                boundMax2 = occluder->maxZ + ((occluder->farZSlope * delta) >> 8);
                if (y >= boundMin1 && y <= boundMax1 && z >= boundMin2 && z <= boundMax2) {
                    return true;
                }
            }
        } else if (occluder->direction == 3) {
            delta = occluder->minY - y;
            if (delta > 0) {
                boundMin1 = occluder->minX + ((occluder->farXSlope * delta) >> 8);
                boundMax1 = occluder->maxX + ((occluder->nearXSlope * delta) >> 8);
                boundMin2 = occluder->minZ + ((occluder->nearZSlope * delta) >> 8);
                boundMax2 = occluder->maxZ + ((occluder->farZSlope * delta) >> 8);
                if (x >= boundMin1 && x <= boundMax1 && z >= boundMin2 && z <= boundMax2) {
                    return true;
                }
            }
        } else if (occluder->direction == 4) {
            delta = y - occluder->minY;
            if (delta > 0) {
                boundMin1 = occluder->minX + ((occluder->farXSlope * delta) >> 8);
                boundMax1 = occluder->maxX + ((occluder->nearXSlope * delta) >> 8);
                boundMin2 = occluder->minZ + ((occluder->nearZSlope * delta) >> 8);
                boundMax2 = occluder->maxZ + ((occluder->farZSlope * delta) >> 8);
                if (x >= boundMin1 && x <= boundMax1 && z >= boundMin2 && z <= boundMax2) {
                    return true;
                }
            }
        } else if (occluder->direction == 5) {
            delta = z - occluder->minZ;
            if (delta > 0) {
                boundMin1 = occluder->minX + ((occluder->farXSlope * delta) >> 8);
                boundMax1 = occluder->maxX + ((occluder->nearXSlope * delta) >> 8);
                boundMin2 = occluder->minY + ((occluder->nearYSlope * delta) >> 8);
                boundMax2 = occluder->maxY + ((occluder->farYSlope * delta) >> 8);
                if (x >= boundMin1 && x <= boundMax1 && y >= boundMin2 && y <= boundMax2) {
                    return true;
                }
            }
        }
    }
    return false;
}

int64_t SceneGraph::getGroundDecorKey(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    return (tile == nullptr) || (tile->groundDecor == nullptr) ? INT64_C(0) : tile->groundDecor->key;
}

void SceneGraph::setUnderwater(bool underwater) {
    if (underwater) {
        tiles = underWaterGroundTiles;
        tileHeights = underwaterTileHeights;
        underwaterHdTiles = underWaterHdTiles;
    } else {
        tiles = surfaceGroundTiles;
        tileHeights = surfaceTileHeights;
        underwaterHdTiles = surfaceHdTiles;
    }
    levels = tiles.length();
}

void SceneGraph::setGroundDecor(int level, int x, int y, int zFine, Ref<Entity> entity, int64_t key, bool flat) {
    if (entity == nullptr) {
        return;
    }
    Ref<GroundDecor> groundDecor = makeRef<GroundDecor>();
    groundDecor->entity = entity;
    groundDecor->xFine = x * 128 + 64;
    groundDecor->yFine = y * 128 + 64;
    groundDecor->zFine = zFine;
    groundDecor->key = key;
    groundDecor->flat = flat;
    if (tiles[level][x][y] == nullptr) {
        tiles[level][x][y] = makeRef<Tile>(level, x, y);
    }
    tiles[level][x][y]->groundDecor = groundDecor;
}

void SceneGraph::setWall(int level, int x, int y, int zFine, Ref<Entity> primary, Ref<Entity> secondary, int primaryFlags, int secondaryFlags, int64_t key) {
    if (primary == nullptr && secondary == nullptr) {
        return;
    }
    Ref<Wall> wall = makeRef<Wall>();
    wall->key = key;
    wall->xFine = x * 128 + 64;
    wall->yFine = y * 128 + 64;
    wall->zFine = zFine;
    wall->primary = primary;
    wall->secondary = secondary;
    wall->primaryFlags = primaryFlags;
    wall->secondaryFlags = secondaryFlags;
    for (int level0 = level; level0 >= 0; level0--) {
        if (tiles[level0][x][y] == nullptr) {
            tiles[level0][x][y] = makeRef<Tile>(level0, x, y);
        }
    }
    tiles[level][x][y]->wall = wall;
}

void SceneGraph::init(int tileVisibility, bool hasUnderWaterMap) {
    width = 104;
    length = 104;
    visibility = tileVisibility;
    surfaceGroundTiles = newArray3D<Ref<Tile>>(4, width, length);
    surfaceTileHeights = newArray3D<int>(4, width + 1, length + 1);
    if (GlRenderer::enabled) {
        surfaceHdTiles = Array<Array<Ref<GlTile>>>(4);
    }
    if (hasUnderWaterMap) {
        underWaterGroundTiles = newArray3D<Ref<Tile>>(1, width, length);
        tileWaterData = newArray2D<int>(width, length);
        underwaterTileHeights = newArray3D<int>(1, width + 1, length + 1);
        if (GlRenderer::enabled) {
            underWaterHdTiles = Array<Array<Ref<GlTile>>>(1);
        }
    } else {
        underWaterGroundTiles = nullptr;
        tileWaterData = nullptr;
        underwaterTileHeights = nullptr;
        underWaterHdTiles = nullptr;
    }
    setUnderwater(false);
    occluders = Array<Ref<Occluder>>(500);
    occluderCount = 0;
    activeOccluders = Array<Ref<Occluder>>(500);
    activeOccluderCount = 0;
    occlusionCache = newArray3D<int>(4, width + 1, length + 1);
    scenery = Array<Ref<Scenery>>(5000);
    sceneryLen = 0;
    sceneryBuffer = Array<Ref<Scenery>>(100);
    visibleTiles = newArray2D<bool>(visibility + visibility + 1, visibility + visibility + 1);
    visibilityPoints = newArray2D<bool>(visibility + visibility + 2, visibility + visibility + 2);
}

int64_t SceneGraph::getWallKey(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    return (tile == nullptr) || (tile->wall == nullptr) ? INT64_C(0) : tile->wall->key;
}

int64_t SceneGraph::getWallDecorKey(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    return (tile == nullptr) || (tile->wallDecor == nullptr) ? INT64_C(0) : tile->wallDecor->key;
}

int64_t SceneGraph::getSceneryKey(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return INT64_C(0);
    }
    for (int i = 0; i < tile->sceneryLen; i++) {
        Ref<Scenery> scenery = tile->scenery[i];
        if (((scenery->key >> 29) & INT64_C(3)) == INT64_C(2) && scenery->xMin == x && scenery->yMin == y) {
            return scenery->key;
        }
    }
    return INT64_C(0);
}

Ref<WallDecor> SceneGraph::removeWallDecor(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        Ref<WallDecor> wallDecor = tile->wallDecor;
        tile->wallDecor = nullptr;
        return wallDecor;
    }
}

Ref<Scenery> SceneGraph::removeScenery(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    }
    for (int i = 0; i < tile->sceneryLen; i++) {
        Ref<Scenery> scenery = tile->scenery[i];
        if (((scenery->key >> 29) & INT64_C(3)) == INT64_C(2) && scenery->xMin == x && scenery->yMin == y) {
            removeScenery(scenery);
            return scenery;
        }
    }
    return nullptr;
}

Ref<GroundDecor> SceneGraph::removeGroundDecor(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        Ref<GroundDecor> groundDecor = tile->groundDecor;
        tile->groundDecor = nullptr;
        return groundDecor;
    }
}

void SceneGraph::removeScenery(Ref<Scenery> scenery) {
    for (int x = scenery->xMin; x <= scenery->xMax; x++) {
        for (int y = scenery->yMin; y <= scenery->yMax; y++) {
            Ref<Tile> tile = tiles[scenery->level][x][y];
            if (tile != nullptr) {
                int i = 0;
                for (i = 0; i < tile->sceneryLen; i++) {
                    if (tile->scenery[i] == scenery) {
                        tile->sceneryLen--;
                        for (int j = i; j < tile->sceneryLen; j++) {
                            tile->scenery[j] = tile->scenery[j + 1];
                            tile->interiorFlags[j] = tile->interiorFlags[j + 1];
                        }
                        tile->scenery[tile->sceneryLen] = nullptr;
                        break;
                    }
                }
                tile->allInteriorFlags = 0;
                for (i = 0; i < tile->sceneryLen; i++) {
                    tile->allInteriorFlags |= tile->interiorFlags[i];
                }
            }
        }
    }
}

void SceneGraph::mergeSceneNormals() {
    for (int level = 0; level < levels; level++) {
        for (int x = 0; x < width; x++) {
            for (int y = 0; y < length; y++) {
                Ref<Tile> tile = tiles[level][x][y];
                if (tile != nullptr) {
                    Ref<Wall> wall = tile->wall;
                    if (wall != nullptr && wall->primary->canMerge()) {
                        mergeEntityNormals(wall->primary, level, x, y, 1, 1);
                        if (wall->secondary != nullptr && wall->secondary->canMerge()) {
                            mergeEntityNormals(wall->secondary, level, x, y, 1, 1);
                            wall->primary->mergeNormals(wall->secondary, 0, 0, 0, false);
                            wall->secondary = wall->secondary->createModel();
                        }
                        wall->primary = wall->primary->createModel();
                    }
                    for (int i = 0; i < tile->sceneryLen; i++) {
                        Ref<Scenery> s = tile->scenery[i];
                        if (s != nullptr && s->entity->canMerge()) {
                            mergeEntityNormals(s->entity, level, x, y, s->xMax + 1 - s->xMin, s->yMax - s->yMin + 1);
                            s->entity = s->entity->createModel();
                        }
                    }
                    Ref<GroundDecor> groundDecor = tile->groundDecor;
                    if (groundDecor != nullptr && groundDecor->entity->canMerge()) {
                        mergeGroundDecorNormals(groundDecor->entity, level, x, y);
                        groundDecor->entity = groundDecor->entity->createModel();
                    }
                }
            }
        }
    }
}

bool SceneGraph::addSceneryEntity(int level, int xMin, int yMin, int xSize, int ySize, int xFine, int yFine, int zFine, Ref<Entity> entity, int orientation, bool temporary, int64_t key) {
    bool isUnderwater = tileHeights == underwaterTileHeights;
    int waterData = 0;
    int x = 0;
    for (int tx = xMin; tx < xMin + xSize; tx++) {
        for (x = yMin; x < yMin + ySize; x++) {
            if ((tx < 0) || (x < 0) || (tx >= width) || (x >= length)) {
                return false;
            }
            Ref<Tile> tile = tiles[level][tx][x];
            if (tile != nullptr && tile->sceneryLen >= 5) {
                return false;
            }
        }
    }
    Ref<Scenery> s = makeRef<Scenery>();
    s->key = key;
    s->level = level;
    s->xFine = xFine;
    s->yFine = yFine;
    s->zFine = zFine;
    s->entity = entity;
    s->orientation = orientation;
    s->xMin = xMin;
    s->yMin = yMin;
    s->xMax = xMin + xSize - 1;
    s->yMax = yMin + ySize - 1;
    int y = 0;
    for (x = xMin; x < xMin + xSize; x++) {
        for (y = yMin; y < yMin + ySize; y++) {
            int flags = 0;
            if (x > xMin) {
                flags++;
            }
            if (x < xMin + xSize - 1) {
                flags += 4;
            }
            if (y > yMin) {
                flags += 8;
            }
            if (y < yMin + ySize - 1) {
                flags += 2;
            }
            for (int lvl = level; lvl >= 0; lvl--) {
                if (tiles[lvl][x][y] == nullptr) {
                    tiles[lvl][x][y] = makeRef<Tile>(lvl, x, y);
                }
            }
            Ref<Tile> tile = tiles[level][x][y];
            tile->scenery[tile->sceneryLen] = s;
            tile->interiorFlags[tile->sceneryLen] = flags;
            tile->allInteriorFlags |= flags;
            tile->sceneryLen++;
            if (isUnderwater && SceneGraph::tileWaterData[x][y] != 0) {
                waterData = tileWaterData[x][y];
            }
        }
    }
    if (isUnderwater && waterData != 0) {
        for (x = xMin; x < xMin + xSize; x++) {
            for (y = yMin; y < yMin + ySize; y++) {
                if (tileWaterData[x][y] == 0) {
                    tileWaterData[x][y] = waterData;
                }
            }
        }
    }
    if (temporary) {
        scenery[sceneryLen++] = s;
    }
    return true;
}

bool SceneGraph::add(int level, int xFine, int yFine, int zFine, int radius, Ref<Entity> entity, int orientation, int64_t key, bool extendWithOrientation) {
    if (entity == nullptr) {
        return true;
    }
    int xMin = xFine - radius;
    int yMin = yFine - radius;
    int xMax = xFine + radius;
    int yMax = yFine + radius;
    if (extendWithOrientation) {
        if (orientation > 640 && orientation < 1408) {
            yMax += 128;
        }
        if (orientation > 1152 && orientation < 1920) {
            xMax += 128;
        }
        if ((orientation > 1664) || (orientation < 384)) {
            yMin -= 128;
        }
        if (orientation > 128 && orientation < 896) {
            xMin -= 128;
        }
    }
    xMin /= 128;
    yMin /= 128;
    xMax /= 128;
    yMax /= 128;
    return addSceneryEntity(level, xMin, yMin, xMax + 1 - xMin, yMax - yMin + 1, xFine, yFine, zFine, entity, orientation, true, key);
}

void SceneGraph::bridgeTile(int x, int y) {
    Ref<Tile> groundTile = tiles[0][x][y];
    for (int level = 0; level < 3; level++) {
        Ref<Tile> tile = tiles[level][x][y] = tiles[level + 1][x][y];
        if (tile != nullptr) {
            tile->drawLevel--;
            for (int i = 0; i < tile->sceneryLen; i++) {
                Ref<Scenery> s = tile->scenery[i];
                if (((s->key >> 29) & INT64_C(3)) == INT64_C(2) && s->xMin == x && s->yMin == y) {
                    s->level--;
                }
            }
        }
    }
    if (tiles[0][x][y] == nullptr) {
        tiles[0][x][y] = makeRef<Tile>(0, x, y);
    }
    tiles[0][x][y]->linkedTile = groundTile;
    tiles[3][x][y] = nullptr;
}

bool SceneGraph::isAreaVisible(int level, int xMin, int xMax, int yMin, int yMax, int height) {
    int xFine = 0;
    int yFine = 0;
    if ((xMin != xMax) || (yMin != yMax)) {
        for (xFine = xMin; xFine <= xMax; xFine++) {
            for (yFine = yMin; yFine <= yMax; yFine++) {
                if (occlusionCache[level][xFine][yFine] == -drawCycle) {
                    return false;
                }
            }
        }
        xFine = (xMin << 7) + 1;
        yFine = (yMin << 7) + 2;
        int z = tileHeights[level][xMin][yMin] + height;
        if (!isOccluded(xFine, z, yFine)) {
            return false;
        }
        int xFineMax = (xMax << 7) - 1;
        if (!isOccluded(xFineMax, z, yFine)) {
            return false;
        }
        int yFineMax = (yMax << 7) - 1;
        if (!isOccluded(xFine, z, yFineMax)) {
            return false;
        } else {
            return isOccluded(xFineMax, z, yFineMax);
        }
    } else if (isTileOccluded(level, xMin, yMin)) {
        xFine = xMin << 7;
        yFine = yMin << 7;
        return isOccluded(xFine + 1, tileHeights[level][xMin][yMin] + height, yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, tileHeights[level][xMin + 1][yMin] + height, yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, tileHeights[level][xMin + 1][yMin + 1] + height, yFine + 128 - 1) && SceneGraph::isOccluded(xFine + 1, tileHeights[level][xMin][yMin + 1] + height, yFine + 128 - 1);
    } else {
        return false;
    }
}

void SceneGraph::setWallDecor(int level, int x, int y, int orientation, Ref<Entity> primary, Ref<Entity> secondary, int flags, int zFine, int xOffset, int yOffset, int64_t key) {
    if (primary == nullptr) {
        return;
    }
    Ref<WallDecor> wallDecor = makeRef<WallDecor>();
    wallDecor->key = key;
    wallDecor->xFine = x * 128 + 64;
    wallDecor->yFine = y * 128 + 64;
    wallDecor->orientation = orientation;
    wallDecor->primary = primary;
    wallDecor->secondary = secondary;
    wallDecor->flags = flags;
    wallDecor->zFine = zFine;
    wallDecor->xOffset = xOffset;
    wallDecor->yOffset = yOffset;
    for (int level0 = level; level0 >= 0; level0--) {
        if (tiles[level0][x][y] == nullptr) {
            tiles[level0][x][y] = makeRef<Tile>(level0, x, y);
        }
    }
    tiles[level][x][y]->wallDecor = wallDecor;
}

Ref<ObjStackEntity> SceneGraph::removeObjStack(int level, int x, int y) {
    Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        Ref<ObjStackEntity> entity = tile->objStack;
        tile->objStack = nullptr;
        return entity;
    }
}

// The water of the last underwater tile, if renderTile did not set it up (not in Java)
static bool skippedWater = false;
static int skippedWaterData = 0;

// Whether renderTile has anything to draw on a tile besides the ground (not in Java)
bool SceneGraph::hasEntities(Borrowed<Tile> tile) {
    return tile->sceneryLen > 0 || tile->wall != nullptr || tile->wallDecor != nullptr || tile->groundDecor != nullptr || tile->objStack != nullptr || tile->linkedTile != nullptr;
}

void SceneGraph::renderTile(Ref<Tile> startTile, bool checkInterior) {
    tileQueue->addTail(startTile);
    // SceneGraph::tiles owns every tile below, and nothing changes it while the scene is drawn
    Array<Array<Ref<Tile>>> levelTiles;
    while (true) {
        Ref<Node> queued;
        Borrowed<Tile> tile;
        int tileX = 0;
        int tileY = 0;
        int drawLevel = 0;
        int level = 0;
        int i = 0;
        int bestIndex = 0;
        int flags = 0;
        int distY = 0;
        int distMax = 0;
        Borrowed<Tile> adjacentTile;
        int k = 0;
        do {
            do {
                do {
                    do {
                        do {
                            do {
                                while (true) {
                                    int var9 = 0;
                                    int var10 = 0;
                                    int var17 = 0;
                                    int var18 = 0;
                                    Ref<Wall> var22;
                                    bool var24 = false;
                                    Ref<Scenery> var25;
                                    Borrowed<Tile> var32;
                                    while (true) {
                                        do {
                                            queued = tileQueue->removeHead();
                                            tile = Borrowed<Tile>(static_cast<Tile*>(queued.get()));  // the queue only holds tiles
                                            if (tile == nullptr) {
                                                return;
                                            }
                                        } while (!tile->checkedBelowLevel);
                                        tileX = tile->x;
                                        tileY = tile->y;
                                        drawLevel = tile->drawLevel;
                                        level = tile->level;
                                        if (levelTiles != tiles[drawLevel]) {
                                            levelTiles = tiles[drawLevel];
                                        }
                                        float depthLayer = 0.0f;
                                        if (GlRenderer::enabled) {
                                            if (underwaterTileHeights == tileHeights) {
                                                var9 = tileWaterData[tileX][tileY];
                                                // Java sets up the water for every tile. Most have nothing under it to
                                                // draw, and skipping those halves the GL calls of a frame (70000 to 35000).
                                                if (!hasEntities(tile)) {
                                                    skippedWater = true;
                                                    skippedWaterData = var9;
                                                } else {
                                                    skippedWater = false;
                                                    var10 = var9 & 0xFFFFFF;
                                                    if (var10 != lastUnderwaterColor) {
                                                        lastUnderwaterColor = var10;
                                                        Materials::setWaterColor(var10);
                                                        float fogColor[4];
                                                        Materials::getWaterFogColor(fogColor);
                                                        Atmosphere::setFogColor(fogColor);
                                                    }
                                                    i = ushr(var9, 24) << 3;
                                                    if (i != lastUnderwaterFogRange) {
                                                        lastUnderwaterFogRange = i;
                                                        Materials::setWaterDepth(i);
                                                    }
                                                    bestIndex = (surfaceTileHeights[0][tileX][tileY] + surfaceTileHeights[0][tileX + 1][tileY] + surfaceTileHeights[0][tileX][tileY + 1] + surfaceTileHeights[0][tileX + 1][tileY + 1]) >> 2;
                                                    Materials::set(Materials::UNDERWATER, -bestIndex);
                                                }
                                                depthLayer = 201.5f;
                                                GlRenderer::setDepthLayer(depthLayer);
                                            } else {
                                                depthLayer = 201.5f - (float)(level + 1) * 50.0f;
                                                GlRenderer::setDepthLayer(depthLayer);
                                            }
                                        }
                                        if (!tile->visible) {
                                            break;
                                        }
                                        if (checkInterior) {
                                            if (drawLevel > 0) {
                                                adjacentTile = tiles[drawLevel - 1][tileX][tileY];
                                                if (adjacentTile != nullptr && adjacentTile->checkedBelowLevel) {
                                                    continue;
                                                }
                                            }
                                            if (tileX <= cameraTileX && tileX > LightingManager::visibleMinX) {
                                                adjacentTile = levelTiles[tileX - 1][tileY];
                                                if (adjacentTile != nullptr && adjacentTile->checkedBelowLevel && (adjacentTile->visible || ((tile->allInteriorFlags & 0x1) == 0))) {
                                                    continue;
                                                }
                                            }
                                            if (tileX >= cameraTileX && tileX < LightingManager::visibleMaxX - 1) {
                                                adjacentTile = levelTiles[tileX + 1][tileY];
                                                if (adjacentTile != nullptr && adjacentTile->checkedBelowLevel && (adjacentTile->visible || ((tile->allInteriorFlags & 0x4) == 0))) {
                                                    continue;
                                                }
                                            }
                                            if (tileY <= cameraTileY && tileY > LightingManager::visibleMinY) {
                                                adjacentTile = levelTiles[tileX][tileY - 1];
                                                if (adjacentTile != nullptr && adjacentTile->checkedBelowLevel && (adjacentTile->visible || ((tile->allInteriorFlags & 0x8) == 0))) {
                                                    continue;
                                                }
                                            }
                                            if (tileY >= cameraTileY && tileY < LightingManager::visibleMaxY - 1) {
                                                adjacentTile = levelTiles[tileX][tileY + 1];
                                                if (adjacentTile != nullptr && adjacentTile->checkedBelowLevel && (adjacentTile->visible || ((tile->allInteriorFlags & 0x2) == 0))) {
                                                    continue;
                                                }
                                            }
                                        } else {
                                            checkInterior = true;
                                        }
                                        tile->visible = false;
                                        if (tile->linkedTile != nullptr) {
                                            adjacentTile = tile->linkedTile;
                                            if (GlRenderer::enabled) {
                                                GlRenderer::setDepthLayer(201.5f - (float)(adjacentTile->level + 1) * 50.0f);
                                            }
                                            if (adjacentTile->plainTile == nullptr) {
                                                if (adjacentTile->shapedTile != nullptr) {
                                                    drawShapedTile(adjacentTile->shapedTile, sinPitch, cosPitch, sinYaw, cosYaw, tileX, tileY, 0, isTileOccluded(0, tileX, tileY));
                                                }
                                            } else {
                                                drawPlainTile(adjacentTile->plainTile, 0, sinPitch, cosPitch, sinYaw, cosYaw, tileX, tileY, isTileOccluded(0, tileX, tileY));
                                            }
                                            var22 = adjacentTile->wall;
                                            if (var22 != nullptr) {
                                                if (GlRenderer::enabled) {
                                                    if ((var22->primaryFlags & tile->wallDrawFlags) == 0) {
                                                        LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                    } else {
                                                        LightingManager::updateLightsForWallPiece(var22->primaryFlags, cameraX, cameraZ, cameraY, level, tileX, tileY);
                                                    }
                                                }
                                                var22->primary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, var22->xFine - cameraX, var22->zFine - cameraZ, var22->yFine - cameraY, var22->key, drawLevel, nullptr);
                                            }
                                            for (i = 0; i < adjacentTile->sceneryLen; i++) {
                                                var25 = adjacentTile->scenery[i];
                                                if (var25 != nullptr) {
                                                    if (GlRenderer::enabled) {
                                                        LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                    }
                                                    var25->entity->render(var25->orientation, sinPitch, cosPitch, sinYaw, cosYaw, var25->xFine - cameraX, var25->zFine - cameraZ, var25->yFine - cameraY, var25->key, drawLevel, nullptr);
                                                }
                                            }
                                            if (GlRenderer::enabled) {
                                                GlRenderer::setDepthLayer(depthLayer);
                                            }
                                        }
                                        var24 = false;
                                        if (tile->plainTile == nullptr) {
                                            if (tile->shapedTile != nullptr) {
                                                if (isTileOccluded(level, tileX, tileY)) {
                                                    drawShapedTile(tile->shapedTile, sinPitch, cosPitch, sinYaw, cosYaw, tileX, tileY, level, true);
                                                } else {
                                                    var24 = true;
                                                    drawShapedTile(tile->shapedTile, sinPitch, cosPitch, sinYaw, cosYaw, tileX, tileY, level, false);
                                                }
                                            }
                                        } else if (isTileOccluded(level, tileX, tileY)) {
                                            drawPlainTile(tile->plainTile, level, sinPitch, cosPitch, sinYaw, cosYaw, tileX, tileY, true);
                                        } else {
                                            var24 = true;
                                            if ((tile->plainTile->colorNE != 12345678) || (MiniMenu::walkPending && drawLevel <= MiniMenu::walkDestPlane)) {
                                                drawPlainTile(tile->plainTile, level, sinPitch, cosPitch, sinYaw, cosYaw, tileX, tileY, false);
                                            }
                                        }
                                        if (var24) {
                                            Ref<GroundDecor> groundDecor = tile->groundDecor;
                                            if (groundDecor != nullptr && (groundDecor->key & INT64_C(2147483648)) != INT64_C(0)) {
                                                if (GlRenderer::enabled && groundDecor->flat) {
                                                    GlRenderer::setDepthLayer(depthLayer + 50.0f - 1.5f);
                                                }
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                }
                                                groundDecor->entity->render(0, sinPitch, cosPitch, sinYaw, cosYaw, groundDecor->xFine - cameraX, groundDecor->zFine - cameraZ, groundDecor->yFine - cameraY, groundDecor->key, drawLevel, nullptr);
                                                if (GlRenderer::enabled && groundDecor->flat) {
                                                    GlRenderer::setDepthLayer(depthLayer);
                                                }
                                            }
                                        }
                                        var10 = 0;
                                        i = 0;
                                        Ref<Wall> wall = tile->wall;
                                        Ref<WallDecor> wallDecor = tile->wallDecor;
                                        if ((wall != nullptr) || (wallDecor != nullptr)) {
                                            if (cameraTileX == tileX) {
                                                var10++;
                                            } else if (cameraTileX < tileX) {
                                                var10 += 2;
                                            }
                                            if (cameraTileY == tileY) {
                                                var10 += 3;
                                            } else if (cameraTileY > tileY) {
                                                var10 += 6;
                                            }
                                            i = WALL_VISIBILITY_FLAGS[var10];
                                            tile->wallDrawFlags = WALL_DRAW_FLAGS[var10];
                                        }
                                        if (wall != nullptr) {
                                            if ((wall->primaryFlags & SceneGraph::WALL_UNCULL_FLAGS[var10]) == 0) {
                                                tile->sceneryDrawFlags = 0;
                                            } else if (wall->primaryFlags == 16) {
                                                tile->sceneryDrawFlags = 3;
                                                tile->sceneryDrawnDirFlags = WALL_SCENERY_DIR_TYPE1[var10];
                                                tile->scenerySkipDirFlags = 3 - tile->sceneryDrawnDirFlags;
                                            } else if (wall->primaryFlags == 32) {
                                                tile->sceneryDrawFlags = 6;
                                                tile->sceneryDrawnDirFlags = WALL_SCENERY_DIR_TYPE2[var10];
                                                tile->scenerySkipDirFlags = 6 - tile->sceneryDrawnDirFlags;
                                            } else if (wall->primaryFlags == 64) {
                                                tile->sceneryDrawFlags = 12;
                                                tile->sceneryDrawnDirFlags = WALL_SCENERY_DIR_TYPE3[var10];
                                                tile->scenerySkipDirFlags = 12 - tile->sceneryDrawnDirFlags;
                                            } else {
                                                tile->sceneryDrawFlags = 9;
                                                tile->sceneryDrawnDirFlags = WALL_SCENERY_DIR_TYPE4[var10];
                                                tile->scenerySkipDirFlags = 9 - tile->sceneryDrawnDirFlags;
                                            }
                                            if ((wall->primaryFlags & i) != 0 && !isWallVisible(level, tileX, tileY, wall->primaryFlags)) {
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                }
                                                wall->primary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, wall->xFine - cameraX, wall->zFine - cameraZ, wall->yFine - cameraY, wall->key, drawLevel, nullptr);
                                            }
                                            if ((wall->secondaryFlags & i) != 0 && !isWallVisible(level, tileX, tileY, wall->secondaryFlags)) {
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                }
                                                wall->secondary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, wall->xFine - cameraX, wall->zFine - cameraZ, wall->yFine - cameraY, wall->key, drawLevel, nullptr);
                                            }
                                        }
                                        if (wallDecor != nullptr && !isTileVisible(level, tileX, tileY, wallDecor->primary->getMinY())) {
                                            if (GlRenderer::enabled) {
                                                GlRenderer::setDepthLayer(depthLayer - 0.5f);
                                            }
                                            if ((wallDecor->flags & i) != 0) {
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                }
                                                wallDecor->primary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, wallDecor->xFine + wallDecor->xOffset - cameraX, wallDecor->orientation - cameraZ, wallDecor->yFine + wallDecor->yOffset - cameraY, wallDecor->key, drawLevel, nullptr);
                                            } else if (wallDecor->flags == 256) {
                                                flags = wallDecor->xFine - cameraX;
                                                distY = wallDecor->orientation - cameraZ;
                                                distMax = wallDecor->yFine - cameraY;
                                                var17 = wallDecor->zFine;
                                                if ((var17 == 1) || (var17 == 2)) {
                                                    var18 = -flags;
                                                } else {
                                                    var18 = flags;
                                                }
                                                int rotatedY = 0;
                                                if ((var17 == 2) || (var17 == 3)) {
                                                    rotatedY = -distMax;
                                                } else {
                                                    rotatedY = distMax;
                                                }
                                                if (rotatedY < var18) {
                                                    if (GlRenderer::enabled) {
                                                        LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                    }
                                                    wallDecor->primary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, flags + wallDecor->xOffset, distY, distMax + wallDecor->yOffset, wallDecor->key, drawLevel, nullptr);
                                                } else if (wallDecor->secondary != nullptr) {
                                                    if (GlRenderer::enabled) {
                                                        LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                    }
                                                    wallDecor->secondary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, flags, distY, distMax, wallDecor->key, drawLevel, nullptr);
                                                }
                                            }
                                            if (GlRenderer::enabled) {
                                                GlRenderer::setDepthLayer(depthLayer);
                                            }
                                        }
                                        if (var24) {
                                            Ref<GroundDecor> groundDecor2 = tile->groundDecor;
                                            if (groundDecor2 != nullptr && (groundDecor2->key & INT64_C(2147483648)) == INT64_C(0)) {
                                                if (GlRenderer::enabled && groundDecor2->flat) {
                                                    GlRenderer::setDepthLayer(depthLayer + 50.0f - 1.5f);
                                                }
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                }
                                                groundDecor2->entity->render(0, sinPitch, cosPitch, sinYaw, cosYaw, groundDecor2->xFine - cameraX, groundDecor2->zFine - cameraZ, groundDecor2->yFine - cameraY, groundDecor2->key, drawLevel, nullptr);
                                                if (GlRenderer::enabled && groundDecor2->flat) {
                                                    GlRenderer::setDepthLayer(depthLayer);
                                                }
                                            }
                                            Ref<ObjStackEntity> objStack = tile->objStack;
                                            if (objStack != nullptr && objStack->heightOffset == 0) {
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                }
                                                if (objStack->secondary != nullptr) {
                                                    objStack->secondary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, objStack->xFine - cameraX, objStack->zFine - cameraZ, objStack->yFine - cameraY, objStack->key, drawLevel, nullptr);
                                                }
                                                if (objStack->tertiary != nullptr) {
                                                    objStack->tertiary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, objStack->xFine - cameraX, objStack->zFine - cameraZ, objStack->yFine - cameraY, objStack->key, drawLevel, nullptr);
                                                }
                                                if (objStack->primary != nullptr) {
                                                    objStack->primary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, objStack->xFine - cameraX, objStack->zFine - cameraZ, objStack->yFine - cameraY, objStack->key, drawLevel, nullptr);
                                                }
                                            }
                                        }
                                        flags = tile->allInteriorFlags;
                                        if (flags != 0) {
                                            if (tileX < cameraTileX && (flags & 0x4) != 0) {
                                                var32 = levelTiles[tileX + 1][tileY];
                                                if (var32 != nullptr && var32->checkedBelowLevel) {
                                                    tileQueue->addTail(var32);
                                                }
                                            }
                                            if (tileY < cameraTileY && (flags & 0x2) != 0) {
                                                var32 = levelTiles[tileX][tileY + 1];
                                                if (var32 != nullptr && var32->checkedBelowLevel) {
                                                    tileQueue->addTail(var32);
                                                }
                                            }
                                            if (tileX > cameraTileX && (flags & 0x1) != 0) {
                                                var32 = levelTiles[tileX - 1][tileY];
                                                if (var32 != nullptr && var32->checkedBelowLevel) {
                                                    tileQueue->addTail(var32);
                                                }
                                            }
                                            if (tileY > cameraTileY && (flags & 0x8) != 0) {
                                                var32 = levelTiles[tileX][tileY - 1];
                                                if (var32 != nullptr && var32->checkedBelowLevel) {
                                                    tileQueue->addTail(var32);
                                                }
                                            }
                                        }
                                        break;
                                    }
                                    if (tile->sceneryDrawFlags != 0) {
                                        var24 = true;
                                        for (var10 = 0; var10 < tile->sceneryLen; var10++) {
                                            if (tile->scenery[var10]->drawCycle != drawCycle && (tile->interiorFlags[var10] & tile->sceneryDrawFlags) == tile->sceneryDrawnDirFlags) {
                                                var24 = false;
                                                break;
                                            }
                                        }
                                        if (var24) {
                                            var22 = tile->wall;
                                            if (!isWallVisible(level, tileX, tileY, var22->primaryFlags)) {
                                                if (GlRenderer::enabled) {
                                                    {
                                                        if ((var22->key & INT64_C(1032192)) == INT64_C(16384)) {
                                                            i = var22->xFine - cameraX;
                                                            bestIndex = var22->yFine - cameraY;
                                                            k = (int)((var22->key >> 20) & INT64_C(3));
                                                            if (k == 0) {
                                                                i -= 64;
                                                                bestIndex += 64;
                                                                if (bestIndex < i && tileX > 0 && tileY < length - 1) {
                                                                    LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX - 1, tileY + 1);
                                                                    goto wallLighting_break1;
                                                                }
                                                            } else if (k == 1) {
                                                                i += 64;
                                                                bestIndex += 64;
                                                                if (bestIndex < -i && tileX < width - 1 && tileY < length - 1) {
                                                                    LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX + 1, tileY + 1);
                                                                    goto wallLighting_break1;
                                                                }
                                                            } else if (k == 2) {
                                                                i += 64;
                                                                bestIndex -= 64;
                                                                if (bestIndex > i && tileX < width - 1 && tileY > 0) {
                                                                    LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX + 1, tileY - 1);
                                                                    goto wallLighting_break1;
                                                                }
                                                            } else if (k == 3) {
                                                                i -= 64;
                                                                bestIndex -= 64;
                                                                if (bestIndex > -i && tileX > 0 && tileY > 0) {
                                                                    LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX - 1, tileY - 1);
                                                                    goto wallLighting_break1;
                                                                }
                                                            }
                                                        }
                                                        LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                    }
                                                    wallLighting_break1:;
                                                }
                                                var22->primary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, var22->xFine - cameraX, var22->zFine - cameraZ, var22->yFine - cameraY, var22->key, drawLevel, nullptr);
                                            }
                                            tile->sceneryDrawFlags = 0;
                                        }
                                    }
                                    if (!tile->hasUpdated) {
                                        break;
                                    }
                                    try {
                                        var9 = tile->sceneryLen;
                                        tile->hasUpdated = false;
                                        var10 = 0;
                                        for (i = 0; i < var9; i++) {
                                            {
                                                var25 = tile->scenery[i];
                                                if (var25->drawCycle != drawCycle) {
                                                    for (k = var25->xMin; k <= var25->xMax; k++) {
                                                        for (flags = var25->yMin; flags <= var25->yMax; flags++) {
                                                            var32 = levelTiles[k][flags];
                                                            if (var32->visible) {
                                                                tile->hasUpdated = true;
                                                                goto sceneryLoop_continue2;
                                                            }
                                                            if (var32->sceneryDrawFlags != 0) {
                                                                distMax = 0;
                                                                if (k > var25->xMin) {
                                                                    distMax++;
                                                                }
                                                                if (k < var25->xMax) {
                                                                    distMax += 4;
                                                                }
                                                                if (flags > var25->yMin) {
                                                                    distMax += 8;
                                                                }
                                                                if (flags < var25->yMax) {
                                                                    distMax += 2;
                                                                }
                                                                if ((distMax & var32->sceneryDrawFlags) == tile->scenerySkipDirFlags) {
                                                                    tile->hasUpdated = true;
                                                                    goto sceneryLoop_continue2;
                                                                }
                                                            }
                                                        }
                                                    }
                                                    sceneryBuffer[var10++] = var25;
                                                    k = cameraTileX - var25->xMin;
                                                    flags = var25->xMax - cameraTileX;
                                                    if (flags > k) {
                                                        k = flags;
                                                    }
                                                    distY = cameraTileY - var25->yMin;
                                                    distMax = var25->yMax - cameraTileY;
                                                    if (distMax > distY) {
                                                        var25->drawPriority = k + distMax;
                                                    } else {
                                                        var25->drawPriority = k + distY;
                                                    }
                                                }
                                            }
                                            sceneryLoop_continue2:;
                                        }
                                        while (var10 > 0) {
                                            i = -50;
                                            bestIndex = -1;
                                            for (k = 0; k < var10; k++) {
                                                Borrowed<Scenery> candidate = sceneryBuffer[k];
                                                if (candidate->drawCycle != drawCycle) {
                                                    if (candidate->drawPriority > i) {
                                                        i = candidate->drawPriority;
                                                        bestIndex = k;
                                                    } else if (candidate->drawPriority == i) {
                                                        distY = candidate->xFine - cameraX;
                                                        distMax = candidate->yFine - cameraY;
                                                        var17 = sceneryBuffer[bestIndex]->xFine - cameraX;
                                                        var18 = sceneryBuffer[bestIndex]->yFine - cameraY;
                                                        if (distY * distY + distMax * distMax > var17 * var17 + var18 * var18) {
                                                            bestIndex = k;
                                                        }
                                                    }
                                                }
                                            }
                                            if (bestIndex == -1) {
                                                break;
                                            }
                                            Ref<Scenery> selected = sceneryBuffer[bestIndex];
                                            selected->drawCycle = drawCycle;
                                            if (!isAreaVisible(level, selected->xMin, selected->xMax, selected->yMin, selected->yMax, selected->entity->getMinY())) {
                                                if (GlRenderer::enabled) {
                                                    if ((selected->key & INT64_C(1032192)) == INT64_C(147456)) {
                                                        LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                                                        flags = selected->xFine - cameraX;
                                                        distY = selected->yFine - cameraY;
                                                        distMax = (int)((selected->key >> 20) & INT64_C(3));
                                                        if ((distMax == 1) || (distMax == 3)) {
                                                            if (distY > -flags) {
                                                                LightingManager::pruneInactiveLights(drawLevel, tileX, tileY - 1, tileX - 1, tileY);
                                                            } else {
                                                                LightingManager::pruneInactiveLights(drawLevel, tileX, tileY + 1, tileX + 1, tileY);
                                                            }
                                                        } else if (distY > flags) {
                                                            LightingManager::pruneInactiveLights(drawLevel, tileX, tileY - 1, tileX + 1, tileY);
                                                        } else {
                                                            LightingManager::pruneInactiveLights(drawLevel, tileX, tileY + 1, tileX - 1, tileY);
                                                        }
                                                    } else {
                                                        LightingManager::updateLightsForRegion(cameraX, cameraZ, cameraY, drawLevel, selected->xMin, selected->yMin, selected->xMax, selected->yMax);
                                                    }
                                                }
                                                selected->entity->render(selected->orientation, sinPitch, cosPitch, sinYaw, cosYaw, selected->xFine - cameraX, selected->zFine - cameraZ, selected->yFine - cameraY, selected->key, drawLevel, nullptr);
                                            }
                                            for (flags = selected->xMin; flags <= selected->xMax; flags++) {
                                                for (distY = selected->yMin; distY <= selected->yMax; distY++) {
                                                    Borrowed<Tile> neighborTile = levelTiles[flags][distY];
                                                    if (neighborTile->sceneryDrawFlags != 0) {
                                                        tileQueue->addTail(neighborTile);
                                                    } else if (((flags != tileX) || (distY != tileY)) && neighborTile->checkedBelowLevel) {
                                                        tileQueue->addTail(neighborTile);
                                                    }
                                                }
                                            }
                                        }
                                        if (!tile->hasUpdated) {
                                            break;
                                        }
                                    } catch (const jvm::Exception&) {
                                        tile->hasUpdated = false;
                                        break;
                                    }
                                }
                            } while (!tile->checkedBelowLevel);
                        } while (tile->sceneryDrawFlags != 0);
                        if ((tileX > cameraTileX) || (tileX <= LightingManager::visibleMinX)) {
                            break;
                        }
                        adjacentTile = levelTiles[tileX - 1][tileY];
                    } while (adjacentTile != nullptr && adjacentTile->checkedBelowLevel);
                    if ((tileX < cameraTileX) || (tileX >= LightingManager::visibleMaxX - 1)) {
                        break;
                    }
                    adjacentTile = levelTiles[tileX + 1][tileY];
                } while (adjacentTile != nullptr && adjacentTile->checkedBelowLevel);
                if ((tileY > cameraTileY) || (tileY <= LightingManager::visibleMinY)) {
                    break;
                }
                adjacentTile = levelTiles[tileX][tileY - 1];
            } while (adjacentTile != nullptr && adjacentTile->checkedBelowLevel);
            if ((tileY < cameraTileY) || (tileY >= LightingManager::visibleMaxY - 1)) {
                break;
            }
            adjacentTile = levelTiles[tileX][tileY + 1];
        } while (adjacentTile != nullptr && adjacentTile->checkedBelowLevel);
        tile->checkedBelowLevel = false;
        visibleTileCount--;
        Ref<ObjStackEntity> objStack2 = tile->objStack;
        if (objStack2 != nullptr && objStack2->heightOffset != 0) {
            if (GlRenderer::enabled) {
                LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
            }
            if (objStack2->secondary != nullptr) {
                objStack2->secondary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, objStack2->xFine - cameraX, objStack2->zFine - cameraZ - objStack2->heightOffset, objStack2->yFine - cameraY, objStack2->key, drawLevel, nullptr);
            }
            if (objStack2->tertiary != nullptr) {
                objStack2->tertiary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, objStack2->xFine - cameraX, objStack2->zFine - cameraZ - objStack2->heightOffset, objStack2->yFine - cameraY, objStack2->key, drawLevel, nullptr);
            }
            if (objStack2->primary != nullptr) {
                objStack2->primary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, objStack2->xFine - cameraX, objStack2->zFine - cameraZ - objStack2->heightOffset, objStack2->yFine - cameraY, objStack2->key, drawLevel, nullptr);
            }
        }
        if (tile->wallDrawFlags != 0) {
            Ref<WallDecor> wallDecor2 = tile->wallDecor;
            if (wallDecor2 != nullptr && !isTileVisible(level, tileX, tileY, wallDecor2->primary->getMinY())) {
                if ((wallDecor2->flags & tile->wallDrawFlags) != 0) {
                    if (GlRenderer::enabled) {
                        LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                    }
                    wallDecor2->primary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, wallDecor2->xFine + wallDecor2->xOffset - cameraX, wallDecor2->orientation - cameraZ, wallDecor2->yFine + wallDecor2->yOffset - cameraY, wallDecor2->key, drawLevel, nullptr);
                } else if (wallDecor2->flags == 256) {
                    i = wallDecor2->xFine - cameraX;
                    bestIndex = wallDecor2->orientation - cameraZ;
                    k = wallDecor2->yFine - cameraY;
                    flags = wallDecor2->zFine;
                    if ((flags == 1) || (flags == 2)) {
                        distY = -i;
                    } else {
                        distY = i;
                    }
                    if ((flags == 2) || (flags == 3)) {
                        distMax = -k;
                    } else {
                        distMax = k;
                    }
                    if (distMax >= distY) {
                        if (GlRenderer::enabled) {
                            LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                        }
                        wallDecor2->primary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, i + wallDecor2->xOffset, bestIndex, k + wallDecor2->yOffset, wallDecor2->key, drawLevel, nullptr);
                    } else if (wallDecor2->secondary != nullptr) {
                        if (GlRenderer::enabled) {
                            LightingManager::updateLightsForTile(cameraX, cameraZ, cameraY, drawLevel, tileX, tileY);
                        }
                        wallDecor2->secondary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, i, bestIndex, k, wallDecor2->key, drawLevel, nullptr);
                    }
                }
            }
            Ref<Wall> wall2 = tile->wall;
            if (wall2 != nullptr) {
                if ((wall2->secondaryFlags & tile->wallDrawFlags) != 0 && !isWallVisible(level, tileX, tileY, wall2->secondaryFlags)) {
                    if (GlRenderer::enabled) {
                        LightingManager::updateLightsForWallPiece(wall2->secondaryFlags, cameraX, cameraZ, cameraY, level, tileX, tileY);
                    }
                    wall2->secondary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, wall2->xFine - cameraX, wall2->zFine - cameraZ, wall2->yFine - cameraY, wall2->key, drawLevel, nullptr);
                }
                if ((wall2->primaryFlags & tile->wallDrawFlags) != 0 && !isWallVisible(level, tileX, tileY, wall2->primaryFlags)) {
                    if (GlRenderer::enabled) {
                        LightingManager::updateLightsForWallPiece(wall2->primaryFlags, cameraX, cameraZ, cameraY, level, tileX, tileY);
                    }
                    wall2->primary->render(0, sinPitch, cosPitch, sinYaw, cosYaw, wall2->xFine - cameraX, wall2->zFine - cameraZ, wall2->yFine - cameraY, wall2->key, drawLevel, nullptr);
                }
            }
        }
        Borrowed<Tile> nextTile;
        if (drawLevel < levels - 1) {
            nextTile = tiles[drawLevel + 1][tileX][tileY];
            if (nextTile != nullptr && nextTile->checkedBelowLevel) {
                tileQueue->addTail(nextTile);
            }
        }
        if (tileX < cameraTileX) {
            nextTile = levelTiles[tileX + 1][tileY];
            if (nextTile != nullptr && nextTile->checkedBelowLevel) {
                tileQueue->addTail(nextTile);
            }
        }
        if (tileY < cameraTileY) {
            nextTile = levelTiles[tileX][tileY + 1];
            if (nextTile != nullptr && nextTile->checkedBelowLevel) {
                tileQueue->addTail(nextTile);
            }
        }
        if (tileX > cameraTileX) {
            nextTile = levelTiles[tileX - 1][tileY];
            if (nextTile != nullptr && nextTile->checkedBelowLevel) {
                tileQueue->addTail(nextTile);
            }
        }
        if (tileY > cameraTileY) {
            nextTile = levelTiles[tileX][tileY - 1];
            if (nextTile != nullptr && nextTile->checkedBelowLevel) {
                tileQueue->addTail(nextTile);
            }
        }
    }
}

bool SceneGraph::isTileVisible(int level, int x, int y, int height) {
    if (isTileOccluded(level, x, y)) {
        int xFine = x << 7;
        int yFine = y << 7;
        return isOccluded(xFine + 1, tileHeights[level][x][y] + height, yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, tileHeights[level][x + 1][y] + height, yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, tileHeights[level][x + 1][y + 1] + height, yFine + 128 - 1) && SceneGraph::isOccluded(xFine + 1, tileHeights[level][x][y + 1] + height, yFine + 128 - 1);
    } else {
        return false;
    }
}

bool SceneGraph::isWallVisible(int level, int x, int y, int wallFlags) {
    if (!isTileOccluded(level, x, y)) {
        return false;
    }
    int xFine = x << 7;
    int yFine = y << 7;
    int tileHeight = tileHeights[level][x][y] - 1;
    int midHeight = tileHeight - 120;
    int topHeight = tileHeight - 230;
    int peakHeight = tileHeight - 238;
    if (wallFlags < 16) {
        if (wallFlags == 1) {
            if (xFine > cameraX) {
                if (!isOccluded(xFine, tileHeight, yFine)) {
                    return false;
                }
                if (!isOccluded(xFine, tileHeight, yFine + 128)) {
                    return false;
                }
            }
            if (level > 0) {
                if (!isOccluded(xFine, midHeight, yFine)) {
                    return false;
                }
                if (!isOccluded(xFine, midHeight, yFine + 128)) {
                    return false;
                }
            }
            if (!isOccluded(xFine, topHeight, yFine)) {
                return false;
            }
            return isOccluded(xFine, topHeight, yFine + 128);
        }
        if (wallFlags == 2) {
            if (yFine < cameraY) {
                if (!isOccluded(xFine, tileHeight, yFine + 128)) {
                    return false;
                }
                if (!isOccluded(xFine + 128, tileHeight, yFine + 128)) {
                    return false;
                }
            }
            if (level > 0) {
                if (!isOccluded(xFine, midHeight, yFine + 128)) {
                    return false;
                }
                if (!isOccluded(xFine + 128, midHeight, yFine + 128)) {
                    return false;
                }
            }
            if (!isOccluded(xFine, topHeight, yFine + 128)) {
                return false;
            }
            return isOccluded(xFine + 128, topHeight, yFine + 128);
        }
        if (wallFlags == 4) {
            if (xFine < cameraX) {
                if (!isOccluded(xFine + 128, tileHeight, yFine)) {
                    return false;
                }
                if (!isOccluded(xFine + 128, tileHeight, yFine + 128)) {
                    return false;
                }
            }
            if (level > 0) {
                if (!isOccluded(xFine + 128, midHeight, yFine)) {
                    return false;
                }
                if (!isOccluded(xFine + 128, midHeight, yFine + 128)) {
                    return false;
                }
            }
            if (!isOccluded(xFine + 128, topHeight, yFine)) {
                return false;
            }
            return isOccluded(xFine + 128, topHeight, yFine + 128);
        }
        if (wallFlags == 8) {
            if (yFine > cameraY) {
                if (!isOccluded(xFine, tileHeight, yFine)) {
                    return false;
                }
                if (!isOccluded(xFine + 128, tileHeight, yFine)) {
                    return false;
                }
            }
            if (level > 0) {
                if (!isOccluded(xFine, midHeight, yFine)) {
                    return false;
                }
                if (!isOccluded(xFine + 128, midHeight, yFine)) {
                    return false;
                }
            }
            if (!isOccluded(xFine, topHeight, yFine)) {
                return false;
            }
            return isOccluded(xFine + 128, topHeight, yFine);
        }
    }
    if (!isOccluded(xFine + 64, peakHeight, yFine + 64)) {
        return false;
    } else if (wallFlags == 16) {
        return isOccluded(xFine, topHeight, yFine + 128);
    } else if (wallFlags == 32) {
        return isOccluded(xFine + 128, topHeight, yFine + 128);
    } else if (wallFlags == 64) {
        return isOccluded(xFine + 128, topHeight, yFine);
    } else if (wallFlags == 128) {
        return isOccluded(xFine, topHeight, yFine);
    } else {
        return true;
    }
}

void SceneGraph::checkPlaneChange() {
    if (!allLevelsAreVisible() && SceneGraph::centralPlane != Player::plane) {
        LoginManager::loadRegion(Player::plane, centralZoneY, centralZoneX, PlayerList::self->movementQueueY[0], false, PlayerList::self->movementQueueX[0]);
    } else if (Player::plane != LightingManager::minimapRenderedPlane && MiniMap::renderMap(Player::plane)) {
        LightingManager::minimapRenderedPlane = Player::plane;
        ScriptRunner::updateRoofRemovalMode();
    }
}

void SceneGraph::mergeGroundDecorNormals(Ref<Entity> entity, int level, int x, int y) {
    Ref<Tile> neighbor;
    if (x < width) {
        neighbor = tiles[level][x + 1][y];
        if (neighbor != nullptr && neighbor->groundDecor != nullptr && neighbor->groundDecor->entity->canMerge()) {
            entity->mergeNormals(neighbor->groundDecor->entity, 128, 0, 0, true);
        }
    }
    if (y < width) {
        neighbor = tiles[level][x][y + 1];
        if (neighbor != nullptr && neighbor->groundDecor != nullptr && neighbor->groundDecor->entity->canMerge()) {
            entity->mergeNormals(neighbor->groundDecor->entity, 0, 0, 128, true);
        }
    }
    if (x < width && y < length) {
        neighbor = tiles[level][x + 1][y + 1];
        if (neighbor != nullptr && neighbor->groundDecor != nullptr && neighbor->groundDecor->entity->canMerge()) {
            entity->mergeNormals(neighbor->groundDecor->entity, 128, 0, 128, true);
        }
    }
    if (x < width && y > 0) {
        neighbor = tiles[level][x + 1][y - 1];
        if (neighbor != nullptr && neighbor->groundDecor != nullptr && neighbor->groundDecor->entity->canMerge()) {
            entity->mergeNormals(neighbor->groundDecor->entity, 128, 0, -128, true);
        }
    }
}

void SceneGraph::setPlainTile(int camX, int camZ, int camY, int pitch, int yaw, Array<Array<Array<int8_t>>> occlusionData, Array<int> roofMaxHeight, Array<int> roofMinX, Array<int> roofMaxX, Array<int> roofMaxZ, Array<int> roofMinZ, int occlusionLevel, int8_t occlusionFlag, int entityMinX, int entityMinY) {
    if (camX < 0) {
        camX = 0;
    } else if (camX >= width * 128) {
        camX = width * 128 - 1;
    }
    if (camY < 0) {
        camY = 0;
    } else if (camY >= length * 128) {
        camY = length * 128 - 1;
    }
    sinPitch = MathUtils::sin[pitch];
    cosPitch = MathUtils::cos[pitch];
    sinYaw = MathUtils::sin[yaw];
    cosYaw = MathUtils::cos[yaw];
    cameraX = camX;
    cameraZ = camZ;
    cameraY = camY;
    cameraTileX = camX / 128;
    cameraTileY = camY / 128;
    LightingManager::visibleMinX = cameraTileX - visibility;
    if (LightingManager::visibleMinX < 0) {
        LightingManager::visibleMinX = 0;
    }
    LightingManager::visibleMinY = cameraTileY - visibility;
    if (LightingManager::visibleMinY < 0) {
        LightingManager::visibleMinY = 0;
    }
    LightingManager::visibleMaxX = cameraTileX + visibility;
    if (LightingManager::visibleMaxX > width) {
        LightingManager::visibleMaxX = width;
    }
    LightingManager::visibleMaxY = cameraTileY + visibility;
    if (LightingManager::visibleMaxY > length) {
        LightingManager::visibleMaxY = length;
    }
    int16_t viewDistance = 0;
    if (GlRenderer::enabled) {
        viewDistance = (int16_t)GlobalConfig::VIEW_DISTANCE;
    } else {
        viewDistance = (int16_t)3500;
    }
    int vx = 0;
    int vy = 0;
    for (vx = 0; vx < visibility + visibility + 2; vx++) {
        for (vy = 0; vy < visibility + visibility + 2; vy++) {
            int dx = ((vx - visibility) << 7) - (cameraX & 0x7F);
            int dy = ((vy - visibility) << 7) - (cameraY & 0x7F);
            int tx = cameraTileX + vx - visibility;
            int ty = cameraTileY + vy - visibility;
            if (tx >= 0 && ty >= 0 && tx < width && ty < length) {
                int highZ = 0;
                if (underwaterTileHeights == nullptr) {
                    highZ = surfaceTileHeights[0][tx][ty] + 128 - cameraZ;
                } else {
                    highZ = underwaterTileHeights[0][tx][ty] + 128 - cameraZ;
                }
                int lowZ = surfaceTileHeights[3][tx][ty] - cameraZ - 1000;
                visibilityPoints[vx][vy] = projectToScreen(dx, lowZ, highZ, dy, (int)viewDistance);
            } else {
                visibilityPoints[vx][vy] = false;
            }
        }
    }
    for (vx = 0; vx < visibility + visibility + 1; vx++) {
        for (vy = 0; vy < visibility + visibility + 1; vy++) {
            visibleTiles[vx][vy] = visibilityPoints[vx][vy] || visibilityPoints[vx + 1][vy] || visibilityPoints[vx][vy + 1] || visibilityPoints[vx + 1][vy + 1];
        }
    }
    roofGroupMaxHeight = roofMaxHeight;
    roofGroupMinX = roofMinX;
    roofGroupMaxX = roofMaxX;
    roofGroupMaxZ = roofMaxZ;
    roofGroupMinZ = roofMinZ;
    buildActiveOccluders();
    if (underWaterGroundTiles != nullptr) {
        setUnderwater(true);
        setShapedTile(camX, camZ, camY, nullptr, 0, (int8_t)0, entityMinX, entityMinY);
        if (GlRenderer::enabled) {
            Materials::endBottom();
            Atmosphere::resetFogColor();
            if (skippedWater) {  // leave the colour and range Java would, for water drawn above
                Materials::setWaterColor(skippedWaterData & 0xFFFFFF);
                Materials::setWaterDepth(ushr(skippedWaterData, 24) << 3);
                skippedWater = false;
            }
            LightingManager::resetActiveLights();
        }
        setUnderwater(false);
    }
    setShapedTile(camX, camZ, camY, occlusionData, occlusionLevel, occlusionFlag, entityMinX, entityMinY);
}

void SceneGraph::setShapedTile(int camX, int camZ, int camY, Array<Array<Array<int8_t>>> occlusionData, int occlusionLevel, int8_t occlusionFlag, int entityMinX, int entityMinY) {
    drawCycle++;
    visibleTileCount = 0;
    int minX = entityMinX - 16;
    int maxX = entityMinX + 16;
    int minY = entityMinY - 16;
    int maxY = entityMinY + 16;
    int x = 0;
    int y = 0;
    int farX = 0;
    for (int lvl = startLevel; lvl < levels; lvl++) {
        Array<Array<Ref<Tile>>> levelTiles = tiles[lvl];
        for (x = LightingManager::visibleMinX; x < LightingManager::visibleMaxX; x++) {
            const Array<Ref<Tile>>& column = levelTiles[x];
            for (y = LightingManager::visibleMinY; y < LightingManager::visibleMaxY; y++) {
                Borrowed<Tile> tile = column[y];
                if (tile != nullptr) {
                    if (visibleTiles[x + visibility - cameraTileX][y + visibility - cameraTileY] && ((occlusionData == nullptr) || (lvl < occlusionLevel) || (occlusionData[lvl][x][y] != occlusionFlag))) {
                        tile->visible = true;
                        tile->checkedBelowLevel = true;
                        tile->hasUpdated = tile->sceneryLen > 0;
                        visibleTileCount++;
                    } else {
                        tile->visible = false;
                        tile->checkedBelowLevel = false;
                        tile->sceneryDrawFlags = 0;
                        if (x >= minX && x <= maxX && y >= minY && y <= maxY) {
                            if (tile->wall != nullptr) {
                                Ref<Wall> wall = tile->wall;
                                wall->primary->updateModel(0, lvl, wall->zFine, wall->xFine, wall->yFine);
                                if (wall->secondary != nullptr) {
                                    wall->secondary->updateModel(0, lvl, wall->zFine, wall->xFine, wall->yFine);
                                }
                            }
                            if (tile->wallDecor != nullptr) {
                                Ref<WallDecor> wallDecor = tile->wallDecor;
                                wallDecor->primary->updateModel(wallDecor->zFine, lvl, wallDecor->orientation, wallDecor->xFine, wallDecor->yFine);
                                if (wallDecor->secondary != nullptr) {
                                    wallDecor->secondary->updateModel(wallDecor->zFine, lvl, wallDecor->orientation, wallDecor->xFine, wallDecor->yFine);
                                }
                            }
                            if (tile->groundDecor != nullptr) {
                                Ref<GroundDecor> groundDecor = tile->groundDecor;
                                groundDecor->entity->updateModel(0, lvl, groundDecor->zFine, groundDecor->xFine, groundDecor->yFine);
                            }
                            if (tile->scenery != nullptr) {
                                for (farX = 0; farX < tile->sceneryLen; farX++) {
                                    Ref<Scenery> s = tile->scenery[farX];
                                    s->entity->updateModel(s->orientation, lvl, s->zFine, s->xFine, s->yFine);
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    bool isUnderwater = tileHeights == underwaterTileHeights;
    if (GlRenderer::enabled) {
        glPushMatrix();
        glTranslatef((float)(-camX), (float)(-camZ), (float)(-camY));
        if (isUnderwater) {
            Materials::darkenSurface();
            Materials::beginBottom();
            lastUnderwaterColor = -1;
            lastUnderwaterFogRange = -1;
            for (x = 0; x < underwaterHdTiles[0].length(); x++) {
                Ref<GlTile> hdTile = underwaterHdTiles[0][x];
                float depth = 251.5f - (hdTile->blend ? 1.0f : 0.5f);
                if (hdTile->underwaterColor != lastUnderwaterColor) {
                    lastUnderwaterColor = hdTile->underwaterColor;
                    Materials::setWaterColor(hdTile->underwaterColor);
                    float fogColor[4];
                    Materials::getWaterFogColor(fogColor);
                    Atmosphere::setFogColor(fogColor);
                }
                hdTile->renderTiles(tiles, depth, false);
            }
            Materials::disableDepthCoordinates();
        } else {
            x = startLevel;
            while (true) {
                if (x >= levels) {
                    LightingManager::renderLightMeshes(cameraTileX, cameraTileY, tiles);
                    break;
                }
                for (y = 0; y < underwaterHdTiles[x].length(); y++) {
                    Ref<GlTile> hdTile = underwaterHdTiles[x][y];
                    float depth = 201.5f - (float)x * 50.0f - (hdTile->blend ? 1.0f : 0.5f);
                    if (hdTile->texture != -1 && Rasteriser::textures->info(hdTile->texture).material == Materials::WATER && Preferences::highWaterDetail) {
                        Materials::setWaterColor(hdTile->underwaterColor);
                    }
                    hdTile->renderTiles(tiles, depth, false);
                }
                if (x == 0 && Preferences::sceneryShadowsType > 0) {
                    GlRenderer::setDepthLayer(101.5f);
                    ShadowManager::renderShadowMapGL(cameraTileX, cameraTileY, visibility, camZ, visibleTiles, tileHeights[0]);
                }
                x++;
            }
        }
        glPopMatrix();
    }
    int nearY = 0;
    int farY = 0;
    Borrowed<Tile> tile;
    int lvl = 0;
    Array<Array<Ref<Tile>>> levelTiles;
    int nearX = 0;
    int dy = 0;
    for (lvl = startLevel; lvl < levels; lvl++) {
        levelTiles = tiles[lvl];
        for (y = -visibility; y <= 0; y++) {
            nearX = cameraTileX + y;
            farX = cameraTileX - y;
            if ((nearX >= LightingManager::visibleMinX) || (farX < LightingManager::visibleMaxX)) {
                for (dy = -visibility; dy <= 0; dy++) {
                    nearY = cameraTileY + dy;
                    farY = cameraTileY - dy;
                    if (nearX >= LightingManager::visibleMinX) {
                        if (nearY >= LightingManager::visibleMinY) {
                            tile = levelTiles[nearX][nearY];
                            if (tile != nullptr && tile->visible) {
                                renderTile(tile, true);
                            }
                        }
                        if (farY < LightingManager::visibleMaxY) {
                            tile = levelTiles[nearX][farY];
                            if (tile != nullptr && tile->visible) {
                                renderTile(tile, true);
                            }
                        }
                    }
                    if (farX < LightingManager::visibleMaxX) {
                        if (nearY >= LightingManager::visibleMinY) {
                            tile = levelTiles[farX][nearY];
                            if (tile != nullptr && tile->visible) {
                                renderTile(tile, true);
                            }
                        }
                        if (farY < LightingManager::visibleMaxY) {
                            tile = levelTiles[farX][farY];
                            if (tile != nullptr && tile->visible) {
                                renderTile(tile, true);
                            }
                        }
                    }
                    if (visibleTileCount == 0) {
                        if (!isUnderwater) {
                            MiniMenu::walkPending = false;
                        }
                        return;
                    }
                }
            }
        }
    }
    for (lvl = startLevel; lvl < levels; lvl++) {
        levelTiles = tiles[lvl];
        for (y = -visibility; y <= 0; y++) {
            nearX = cameraTileX + y;
            farX = cameraTileX - y;
            if ((nearX >= LightingManager::visibleMinX) || (farX < LightingManager::visibleMaxX)) {
                for (dy = -visibility; dy <= 0; dy++) {
                    nearY = cameraTileY + dy;
                    farY = cameraTileY - dy;
                    if (nearX >= LightingManager::visibleMinX) {
                        if (nearY >= LightingManager::visibleMinY) {
                            tile = levelTiles[nearX][nearY];
                            if (tile != nullptr && tile->visible) {
                                renderTile(tile, false);
                            }
                        }
                        if (farY < LightingManager::visibleMaxY) {
                            tile = levelTiles[nearX][farY];
                            if (tile != nullptr && tile->visible) {
                                renderTile(tile, false);
                            }
                        }
                    }
                    if (farX < LightingManager::visibleMaxX) {
                        if (nearY >= LightingManager::visibleMinY) {
                            tile = levelTiles[farX][nearY];
                            if (tile != nullptr && tile->visible) {
                                renderTile(tile, false);
                            }
                        }
                        if (farY < LightingManager::visibleMaxY) {
                            tile = levelTiles[farX][farY];
                            if (tile != nullptr && tile->visible) {
                                renderTile(tile, false);
                            }
                        }
                    }
                    if (visibleTileCount == 0) {
                        if (!isUnderwater) {
                            MiniMenu::walkPending = false;
                        }
                        return;
                    }
                }
            }
        }
    }
    MiniMenu::walkPending = false;
}

void SceneGraph::setBaseLevel(int level) {
    startLevel = level;
    for (int x = 0; x < width; x++) {
        for (int y = 0; y < length; y++) {
            if (tiles[level][x][y] == nullptr) {
                tiles[level][x][y] = makeRef<Tile>(level, x, y);
            }
        }
    }
}

void SceneGraph::setObjStack(int level, int x, int y, int zFine, Ref<Entity> primary, int64_t key, Ref<Entity> secondary, Ref<Entity> tertiary) {
    Ref<ObjStackEntity> entity = makeRef<ObjStackEntity>();
    entity->primary = primary;
    entity->xFine = x * 128 + 64;
    entity->yFine = y * 128 + 64;
    entity->zFine = zFine;
    entity->key = key;
    entity->secondary = secondary;
    entity->tertiary = tertiary;
    int maxSupportHeight = 0;
    Ref<Tile> tile = tiles[level][x][y];
    if (tile != nullptr) {
        for (int i = 0; i < tile->sceneryLen; i++) {
            Ref<Scenery> scenery = tile->scenery[i];
            if ((scenery->key & INT64_C(4194304)) == INT64_C(4194304)) {
                int minY = scenery->entity->getMinY();
                if (minY != -32768 && minY < maxSupportHeight) {
                    maxSupportHeight = minY;
                }
            }
        }
    }
    entity->heightOffset = -maxSupportHeight;
    if (tiles[level][x][y] == nullptr) {
        tiles[level][x][y] = makeRef<Tile>(level, x, y);
    }
    tiles[level][x][y]->objStack = entity;
}

void SceneGraph::mergeEntityNormals(Ref<Entity> entity, int level, int x, int y, int xSize, int ySize) {
    bool sameLevel = true;
    int startX = x;
    int endX = x + xSize;
    int startY = y - 1;
    int endY = y + ySize;
    for (int lvl = level; lvl <= level + 1; lvl++) {
        if (lvl != levels) {
            for (int tx = startX; tx <= endX; tx++) {
                if (tx >= 0 && tx < width) {
                    for (int ty = startY; ty <= endY; ty++) {
                        if (ty >= 0 && ty < length && (!sameLevel || (tx >= endX) || (ty >= endY) || (ty < y && tx != x))) {
                            Ref<Tile> tile = tiles[lvl][tx][ty];
                            if (tile != nullptr) {
                                int heightDelta = (tileHeights[lvl][tx][ty] + tileHeights[lvl][tx + 1][ty] + tileHeights[lvl][tx][ty + 1] + tileHeights[lvl][tx + 1][ty + 1]) / 4 - (tileHeights[level][x][y] + tileHeights[level][x + 1][y] + tileHeights[level][x][y + 1] + tileHeights[level][x + 1][y + 1]) / 4;
                                Ref<Wall> wall = tile->wall;
                                if (wall != nullptr) {
                                    if (wall->primary->canMerge()) {
                                        entity->mergeNormals(wall->primary, (tx - x) * 128 + (1 - xSize) * 64, heightDelta, (ty - y) * 128 + (1 - ySize) * 64, sameLevel);
                                    }
                                    if (wall->secondary != nullptr && wall->secondary->canMerge()) {
                                        entity->mergeNormals(wall->secondary, (tx - x) * 128 + (1 - xSize) * 64, heightDelta, (ty - y) * 128 + (1 - ySize) * 64, sameLevel);
                                    }
                                }
                                for (int i = 0; i < tile->sceneryLen; i++) {
                                    Ref<Scenery> s = tile->scenery[i];
                                    if (s != nullptr && s->entity->canMerge() && ((tx == s->xMin) || (tx == startX)) && ((ty == s->yMin) || (ty == startY))) {
                                        int sWidth = s->xMax + 1 - s->xMin;
                                        int sLength = s->yMax + 1 - s->yMin;
                                        entity->mergeNormals(s->entity, (s->xMin - x) * 128 + (sWidth - xSize) * 64, heightDelta, (s->yMin - y) * 128 + (sLength - ySize) * 64, sameLevel);
                                    }
                                }
                            }
                        }
                    }
                }
            }
            startX--;
            sameLevel = false;
        }
    }
}

void SceneGraph::setWallDecoration(int level, int x, int y, int walloff) {
    Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return;
    }
    Ref<WallDecor> wallDecor = tile->wallDecor;
    if (wallDecor != nullptr) {
        wallDecor->xOffset = wallDecor->xOffset * walloff / 16;
        wallDecor->yOffset = wallDecor->yOffset * walloff / 16;
    }
}

bool SceneGraph::addEntity(int level, int x, int y, int zFine, int xSize, int ySize, Ref<Entity> entity, int64_t key) {
    if (entity == nullptr) {
        return true;
    } else {
        int xFine = x * 128 + xSize * 64;
        int yFine = y * 128 + ySize * 64;
        return addSceneryEntity(level, x, y, xSize, ySize, xFine, yFine, zFine, entity, 0, false, key);
    }
}

int SceneGraph::getRenderLevel(int y, int x, int plane) {
    if ((renderFlags[plane][x][y] & 0x8) == 0) {
        return (plane <= 0) || ((renderFlags[1][x][y] & 0x2) == 0) ? plane : plane - 1;
    } else {
        return 0;
    }
}

void SceneGraph::drawPlainTile(Ref<PlainTile> tile, int level, int sinPitch, int cosPitch, int cosYaw, int sinYaw, int tileX, int tileY, bool glEnabled) {
    int xSW = 0;
    int x0 = xSW = (tileX << 7) - cameraX;
    int ySW = 0;
    int y0 = ySW = (tileY << 7) - cameraY;
    int xNE = 0;
    int x1 = xNE = x0 + 128;
    int yNW = 0;
    int y1 = yNW = y0 + 128;
    int heightSW = tileHeights[level][tileX][tileY] - cameraZ;
    int heightSE = tileHeights[level][tileX + 1][tileY] - cameraZ;
    int heightNE = tileHeights[level][tileX + 1][tileY + 1] - cameraZ;
    int heightNW = tileHeights[level][tileX][tileY + 1] - cameraZ;
    int temp = (y0 * cosYaw + x0 * sinYaw) >> 16;
    int rotYSW = (y0 * sinYaw - x0 * cosYaw) >> 16;
    int rotXSW = temp;
    int screenZSW = (heightSW * cosPitch - rotYSW * sinPitch) >> 16;
    int depthSW = (heightSW * sinPitch + rotYSW * cosPitch) >> 16;
    int savedZSW = screenZSW;
    if (depthSW < 50) {
        return;
    }
    temp = (ySW * cosYaw + x1 * sinYaw) >> 16;
    int rotYSE = (ySW * sinYaw - x1 * cosYaw) >> 16;
    x1 = temp;
    temp = (heightSE * cosPitch - rotYSE * sinPitch) >> 16;
    int depthSE = (heightSE * sinPitch + rotYSE * cosPitch) >> 16;
    heightSE = temp;
    if (depthSE < 50) {
        return;
    }
    temp = (y1 * cosYaw + xNE * sinYaw) >> 16;
    y1 = (y1 * sinYaw - xNE * cosYaw) >> 16;
    int rotXNE = temp;
    temp = (heightNE * cosPitch - y1 * sinPitch) >> 16;
    y1 = (heightNE * sinPitch + y1 * cosPitch) >> 16;
    heightNE = temp;
    if (y1 < 50) {
        return;
    }
    temp = (yNW * cosYaw + xSW * sinYaw) >> 16;
    int rotYNW = (yNW * sinYaw - xSW * cosYaw) >> 16;
    int rotXNW = temp;
    temp = (heightNW * cosPitch - rotYNW * sinPitch) >> 16;
    int depthNW = (heightNW * sinPitch + rotYNW * cosPitch) >> 16;
    if (depthNW < 50) {
        return;
    }
    int screenXSW = Rasteriser::centerX + divide(rotXSW << 9, depthSW);
    int screenYSW = Rasteriser::centerY + divide(savedZSW << 9, depthSW);
    int screenXSE = Rasteriser::centerX + divide(x1 << 9, depthSE);
    int screenYSE = Rasteriser::centerY + divide(heightSE << 9, depthSE);
    int screenXNE = Rasteriser::centerX + divide(rotXNE << 9, y1);
    int screenYNE = Rasteriser::centerY + divide(heightNE << 9, y1);
    int screenXNW = Rasteriser::centerX + divide(rotXNW << 9, depthNW);
    int screenYNW = Rasteriser::centerY + divide(temp << 9, depthNW);
    Rasteriser::alpha = 0;
    int avgColor = 0;
    if ((screenXNE - screenXNW) * (screenYSE - screenYNW) - (screenYNE - screenYNW) * (screenXSE - screenXNW) > 0) {
        if (MiniMenu::walkPending && SceneGraph::isRectVisible(MiniMenu::walkDestTileX + Rasteriser::centerX, MiniMenu::walkDestTileY + Rasteriser::centerY, screenYNE, screenYNW, screenYSE, screenXNE, screenXNW, screenXSE)) {
            MiniMenu::clickTileX = tileX;
            MiniMenu::clickTileY = tileY;
        }
        if (false && isRectVisible(0 + Rasteriser::centerX, 0 + Rasteriser::centerY, screenYNE, screenYNW, screenYSE, screenXNE, screenXNW, screenXSE)) {
        }
        if (!GlRenderer::enabled && !glEnabled) {
            if (tile->textureId == -1) {
                if (tile->colorNE != 12345678) {
                    Rasteriser::fillGouraudTriangle({screenXNE, screenYNE, tile->colorNE}, {screenXNW, screenYNW, tile->colorNW}, {screenXSE, screenYSE, tile->colorSE});
                }
            } else if (!Preferences::manyGroundTextures) {
                avgColor = Rasteriser::textures->info(tile->textureId).averageColor;
                Rasteriser::fillGouraudTriangle({screenXNE, screenYNE, colors::shade(avgColor, tile->colorNE)}, {screenXNW, screenYNW, colors::shade(avgColor, tile->colorNW)}, {screenXSE, screenYSE, colors::shade(avgColor, tile->colorSE)});
            } else if (tile->flat) {
                Rasteriser::fillGroundTexture({screenXNE, screenYNE, tile->colorNE}, {screenXNW, screenYNW, tile->colorNW}, {screenXSE, screenYSE, tile->colorSE}, {rotXSW, savedZSW, depthSW}, {x1, heightSE, depthSE}, {rotXNW, temp, depthNW}, tile->textureId);
            } else {
                Rasteriser::fillGroundTexture({screenXNE, screenYNE, tile->colorNE}, {screenXNW, screenYNW, tile->colorNW}, {screenXSE, screenYSE, tile->colorSE}, {rotXNE, heightNE, y1}, {rotXNW, temp, depthNW}, {x1, heightSE, depthSE}, tile->textureId);
            }
        }
    }
    if ((screenXSW - screenXSE) * (screenYNW - screenYSE) - (screenYSW - screenYSE) * (screenXNW - screenXSE) <= 0) {
        return;
    }
    if (MiniMenu::walkPending && SceneGraph::isRectVisible(MiniMenu::walkDestTileX + Rasteriser::centerX, MiniMenu::walkDestTileY + Rasteriser::centerY, screenYSW, screenYSE, screenYNW, screenXSW, screenXSE, screenXNW)) {
        MiniMenu::clickTileX = tileX;
        MiniMenu::clickTileY = tileY;
    }
    if (false && isRectVisible(0 + Rasteriser::centerX, 0 + Rasteriser::centerY, screenYSW, screenYSE, screenYNW, screenXSW, screenXSE, screenXNW)) {
    }
    if (GlRenderer::enabled || glEnabled) {
        return;
    }
    if (tile->textureId == -1) {
        if (tile->colorSW != 12345678) {
            Rasteriser::fillGouraudTriangle({screenXSW, screenYSW, tile->colorSW}, {screenXSE, screenYSE, tile->colorSE}, {screenXNW, screenYNW, tile->colorNW});
        }
    } else if (Preferences::manyGroundTextures) {
        Rasteriser::fillGroundTexture({screenXSW, screenYSW, tile->colorSW}, {screenXSE, screenYSE, tile->colorSE}, {screenXNW, screenYNW, tile->colorNW}, {rotXSW, savedZSW, depthSW}, {x1, heightSE, depthSE}, {rotXNW, temp, depthNW}, tile->textureId);
    } else {
        avgColor = Rasteriser::textures->info(tile->textureId).averageColor;
        Rasteriser::fillGouraudTriangle({screenXSW, screenYSW, colors::shade(avgColor, tile->colorSW)}, {screenXSE, screenYSE, colors::shade(avgColor, tile->colorSE)}, {screenXNW, screenYNW, colors::shade(avgColor, tile->colorNW)});
    }
}

bool SceneGraph::isTileOccluded(int level, int x, int y) {
    int cachedResult = occlusionCache[level][x][y];
    if (cachedResult == -drawCycle) {
        return false;
    } else if (cachedResult == drawCycle) {
        return true;
    } else {
        int xFine = x << 7;
        int yFine = y << 7;
        if (isOccluded(xFine + 1, tileHeights[level][x][y], yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, tileHeights[level][x + 1][y], yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, tileHeights[level][x + 1][y + 1], yFine + 128 - 1) && SceneGraph::isOccluded(xFine + 1, tileHeights[level][x][y + 1], yFine + 128 - 1)) {
            occlusionCache[level][x][y] = drawCycle;
            return true;
        } else {
            occlusionCache[level][x][y] = -drawCycle;
            return false;
        }
    }
}

bool SceneGraph::projectToScreen(int xOffset, int zNear, int zFar, int yOffset, int maxDepth) {
    int rotatedX = (yOffset * sinYaw + xOffset * cosYaw) >> 16;
    int rotatedY = (yOffset * cosYaw - xOffset * sinYaw) >> 16;
    int nearDepth = (zNear * sinPitch + rotatedY * cosPitch) >> 16;
    int nearScreenZ = (zNear * cosPitch - rotatedY * sinPitch) >> 16;
    if (nearDepth < 1) {
        nearDepth = 1;
    }
    int nearScreenX = divide(rotatedX << 9, nearDepth);
    int nearScreenY = divide(nearScreenZ << 9, nearDepth);
    int farDepth = (zFar * sinPitch + rotatedY * cosPitch) >> 16;
    int farScreenZ = (zFar * cosPitch - rotatedY * sinPitch) >> 16;
    if (farDepth < 1) {
        farDepth = 1;
    }
    int farScreenX = divide(rotatedX << 9, farDepth);
    int farScreenY = divide(farScreenZ << 9, farDepth);
    if (nearDepth < 50 && farDepth < 50) {
        return false;
    } else if (nearDepth > maxDepth && farDepth > maxDepth) {
        return false;
    } else if (nearScreenX < Rasteriser::screenLowerX && farScreenX < Rasteriser::screenLowerX) {
        return false;
    } else if (nearScreenX > Rasteriser::screenUpperX && farScreenX > Rasteriser::screenUpperX) {
        return false;
    } else if (nearScreenY < Rasteriser::screenLowerY && farScreenY < Rasteriser::screenLowerY) {
        return false;
    } else {
        return (nearScreenY <= Rasteriser::screenUpperY) || (farScreenY <= Rasteriser::screenUpperY);
    }
}

void SceneGraph::buildActiveOccluders() {
    activeOccluderCount = 0;
    for (int i = 0; i < occluderCount; i++) {
        {
            Ref<Occluder> occluder = occluders[i];
            int offset = 0;
            if (roofGroupMaxHeight != nullptr) {
                for (offset = 0; offset < roofGroupMaxHeight.length(); offset++) {
                    if (roofGroupMaxHeight[offset] != -1000000 && ((occluder->minZ <= roofGroupMaxHeight[offset]) || (occluder->maxZ <= roofGroupMaxHeight[offset])) && ((occluder->minX <= roofGroupMaxX[offset]) || (occluder->maxX <= roofGroupMaxX[offset])) && ((occluder->minX >= roofGroupMinX[offset]) || (occluder->maxX >= roofGroupMinX[offset])) && ((occluder->minY <= roofGroupMaxZ[offset]) || (occluder->maxY <= roofGroupMaxZ[offset])) && ((occluder->minY >= roofGroupMinZ[offset]) || (occluder->maxY >= roofGroupMinZ[offset]))) {
                        goto occluderLoop_continue1;
                    }
                }
            }
            int rangeMin = 0;
            int rangeMax = 0;
            int distance = 0;
            bool visible = false;
            if (occluder->type == 1) {
                offset = occluder->minTileX + visibility - cameraTileX;
                if (offset >= 0 && offset <= visibility + visibility) {
                    rangeMin = occluder->minTileY + visibility - cameraTileY;
                    if (rangeMin < 0) {
                        rangeMin = 0;
                    }
                    rangeMax = occluder->maxTileY + visibility - cameraTileY;
                    if (rangeMax > visibility + visibility) {
                        rangeMax = visibility + visibility;
                    }
                    visible = false;
                    while (rangeMin <= rangeMax) {
                        if (visibleTiles[offset][rangeMin++]) {
                            visible = true;
                            break;
                        }
                    }
                    if (visible) {
                        distance = cameraX - occluder->minX;
                        if (distance > 32) {
                            occluder->direction = 1;
                        } else {
                            if (distance >= -32) {
                                continue;
                            }
                            occluder->direction = 2;
                            distance = -distance;
                        }
                        occluder->nearYSlope = divide((occluder->minY - cameraY) << 8, distance);
                        occluder->farYSlope = divide((occluder->maxY - cameraY) << 8, distance);
                        occluder->nearZSlope = divide((occluder->minZ - cameraZ) << 8, distance);
                        occluder->farZSlope = divide((occluder->maxZ - cameraZ) << 8, distance);
                        activeOccluders[activeOccluderCount++] = occluder;
                    }
                }
            } else if (occluder->type == 2) {
                offset = occluder->minTileY + visibility - cameraTileY;
                if (offset >= 0 && offset <= visibility + visibility) {
                    rangeMin = occluder->minTileX + visibility - cameraTileX;
                    if (rangeMin < 0) {
                        rangeMin = 0;
                    }
                    rangeMax = occluder->maxTileX + visibility - cameraTileX;
                    if (rangeMax > visibility + visibility) {
                        rangeMax = visibility + visibility;
                    }
                    visible = false;
                    while (rangeMin <= rangeMax) {
                        if (visibleTiles[rangeMin++][offset]) {
                            visible = true;
                            break;
                        }
                    }
                    if (visible) {
                        distance = cameraY - occluder->minY;
                        if (distance > 32) {
                            occluder->direction = 3;
                        } else {
                            if (distance >= -32) {
                                continue;
                            }
                            occluder->direction = 4;
                            distance = -distance;
                        }
                        occluder->farXSlope = divide((occluder->minX - cameraX) << 8, distance);
                        occluder->nearXSlope = divide((occluder->maxX - cameraX) << 8, distance);
                        occluder->nearZSlope = divide((occluder->minZ - cameraZ) << 8, distance);
                        occluder->farZSlope = divide((occluder->maxZ - cameraZ) << 8, distance);
                        activeOccluders[activeOccluderCount++] = occluder;
                    }
                }
            } else if (occluder->type == 4) {
                offset = occluder->minZ - cameraZ;
                if (offset > 128) {
                    rangeMin = occluder->minTileY + visibility - cameraTileY;
                    if (rangeMin < 0) {
                        rangeMin = 0;
                    }
                    rangeMax = occluder->maxTileY + visibility - cameraTileY;
                    if (rangeMax > visibility + visibility) {
                        rangeMax = visibility + visibility;
                    }
                    if (rangeMin <= rangeMax) {
                        int colMin = occluder->minTileX + visibility - cameraTileX;
                        if (colMin < 0) {
                            colMin = 0;
                        }
                        distance = occluder->maxTileX + visibility - cameraTileX;
                        if (distance > visibility + visibility) {
                            distance = visibility + visibility;
                        }
                        bool found = false;
                        for (int col = colMin; col <= distance; col++) {
                            for (int row = rangeMin; row <= rangeMax; row++) {
                                if (visibleTiles[col][row]) {
                                    found = true;
                                    goto visibilitySearch_break2;
                                }
                            }
                        }
                        visibilitySearch_break2:;
                        if (found) {
                            occluder->direction = 5;
                            occluder->farXSlope = divide((occluder->minX - cameraX) << 8, offset);
                            occluder->nearXSlope = divide((occluder->maxX - cameraX) << 8, offset);
                            occluder->nearYSlope = divide((occluder->minY - cameraY) << 8, offset);
                            occluder->farYSlope = divide((occluder->maxY - cameraY) << 8, offset);
                            activeOccluders[activeOccluderCount++] = occluder;
                        }
                    }
                }
            }
        }
        occluderLoop_continue1:;
    }
}

bool SceneGraph::isRectVisible(int pointX, int pointY, int y0, int y1, int y2, int x0, int x1, int x2) {
    if (pointY < y0 && pointY < y1 && pointY < y2) {
        return false;
    } else if (pointY > y0 && pointY > y1 && pointY > y2) {
        return false;
    } else if (pointX < x0 && pointX < x1 && pointX < x2) {
        return false;
    } else if (pointX > x0 && pointX > x1 && pointX > x2) {
        return false;
    } else {
        int cross0 = (pointY - y0) * (x1 - x0) - (pointX - x0) * (y1 - y0);
        int cross1 = (pointY - y2) * (x0 - x2) - (pointX - x2) * (y0 - y2);
        int cross2 = (pointY - y1) * (x2 - x1) - (pointX - x1) * (y2 - y1);
        return cross0 * cross2 > 0 && cross2 * cross1 > 0;
    }
}

void SceneGraph::drawShapedTile(Ref<ShapedTile> tile, int sinPitch, int cosPitch, int cosYaw, int sinYaw, int tileX, int tileY, int level, bool glEnabled) {
    int vertexCount = tile->vertexX.length();
    int i = 0;
    int dx = 0;
    int dz = 0;
    int dy = 0;
    int rotX = 0;
    for (i = 0; i < vertexCount; i++) {
        dx = tile->vertexX[i] - cameraX;
        dz = tile->vertexY[i] - cameraZ;
        dy = tile->vertexZ[i] - cameraY;
        rotX = (dy * cosYaw + dx * sinYaw) >> 16;
        int rotY = (dy * sinYaw - dx * cosYaw) >> 16;
        int scrZ = (dz * cosPitch - rotY * sinPitch) >> 16;
        int depth = (dz * sinPitch + rotY * cosPitch) >> 16;
        if (depth < 50) {
            return;
        }
        if (tile->triangleTextureId != nullptr) {
            projectedX[i] = rotX;
            projectedY[i] = scrZ;
            projectedZ[i] = depth;
        }
        screenX[i] = Rasteriser::centerX + divide(rotX << 9, depth);
        screenY[i] = Rasteriser::centerY + divide(scrZ << 9, depth);
    }
    Rasteriser::alpha = 0;
    vertexCount = tile->triangleVertexA.length();
    for (i = 0; i < vertexCount; i++) {
        dx = tile->triangleVertexA[i];
        dz = tile->triangleVertexB[i];
        dy = tile->triangleVertexC[i];
        rotX = screenX[dx];
        int sx1 = screenX[dz];
        int sx2 = screenX[dy];
        int sy0 = screenY[dx];
        int sy1 = screenY[dz];
        int sy2 = screenY[dy];
        if ((rotX - sx1) * (sy2 - sy1) - (sy0 - sy1) * (sx2 - sx1) > 0) {
            if (MiniMenu::walkPending && SceneGraph::isRectVisible(MiniMenu::walkDestTileX + Rasteriser::centerX, MiniMenu::walkDestTileY + Rasteriser::centerY, sy0, sy1, sy2, rotX, sx1, sx2)) {
                MiniMenu::clickTileX = tileX;
                MiniMenu::clickTileY = tileY;
            }
            if (false && isRectVisible(0 + Rasteriser::centerX, 0 + Rasteriser::centerY, sy0, sy1, sy2, rotX, sx1, sx2)) {
            }
            if (!GlRenderer::enabled && !glEnabled) {
                if ((tile->triangleTextureId == nullptr) || (tile->triangleTextureId[i] == -1)) {
                    if (tile->triangleColorA[i] != 12345678) {
                        Rasteriser::fillGouraudTriangle({rotX, sy0, tile->triangleColorA[i]}, {sx1, sy1, tile->triangleColorB[i]}, {sx2, sy2, tile->triangleColorC[i]});
                    }
                } else if (!Preferences::manyGroundTextures) {
                    int avgColor = Rasteriser::textures->info(tile->triangleTextureId[i]).averageColor;
                    Rasteriser::fillGouraudTriangle({rotX, sy0, colors::shade(avgColor, tile->triangleColorA[i])}, {sx1, sy1, colors::shade(avgColor, tile->triangleColorB[i])}, {sx2, sy2, colors::shade(avgColor, tile->triangleColorC[i])});
                } else if (tile->flat) {
                    Rasteriser::fillGroundTexture({rotX, sy0, tile->triangleColorA[i]}, {sx1, sy1, tile->triangleColorB[i]}, {sx2, sy2, tile->triangleColorC[i]}, {projectedX[0], projectedY[0], projectedZ[0]}, {projectedX[1], projectedY[1], projectedZ[1]}, {projectedX[3], projectedY[3], projectedZ[3]}, tile->triangleTextureId[i]);
                } else {
                    Rasteriser::fillGroundTexture({rotX, sy0, tile->triangleColorA[i]}, {sx1, sy1, tile->triangleColorB[i]}, {sx2, sy2, tile->triangleColorC[i]}, {projectedX[dx], projectedY[dx], projectedZ[dx]}, {projectedX[dz], projectedY[dz], projectedZ[dz]}, {projectedX[dy], projectedY[dy], projectedZ[dy]}, tile->triangleTextureId[i]);
                }
            }
        }
    }
}

void SceneGraph::clinit() {
    lightnessJitter = truncToInt(randomDouble() * 17.0) - 8;
    hueJitter = truncToInt(randomDouble() * 33.0) - 16;
}

} // namespace rt4
