#include "rt4/SceneGraph.h"

#include <cmath>

#include "rt4/AreaSoundManager.h"
#include "rt4/ArrayUtils.h"
#include "rt4/Buffer.h"
#include "rt4/Camera.h"
#include "rt4/CollisionMap.h"
#include "rt4/ColorUtils.h"
#include "rt4/Entity.h"
#include "rt4/Environment.h"
#include "rt4/FloType.h"
#include "rt4/FloTypeList.h"
#include "rt4/FluType.h"
#include "rt4/FluTypeList.h"
#include "rt4/FogManager.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlTile.h"
#include "rt4/GlobalConfig.h"
#include "rt4/GroundDecor.h"
#include "rt4/HashTable.h"
#include "rt4/Light.h"
#include "rt4/LightMesh.h"
#include "rt4/LightType.h"
#include "rt4/LightTypeList.h"
#include "rt4/LightingManager.h"
#include "rt4/LinkedList.h"
#include "rt4/Loc.h"
#include "rt4/LocEntity.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/LoginManager.h"
#include "rt4/MaterialManager.h"
#include "rt4/MathUtils.h"
#include "rt4/MiniMap.h"
#include "rt4/MiniMenu.h"
#include "rt4/Model.h"
#include "rt4/Node.h"
#include "rt4/Npc.h"
#include "rt4/ObjStackEntity.h"
#include "rt4/Occluder.h"
#include "rt4/ParticleSystem.h"
#include "rt4/PathFinder.h"
#include "rt4/PathingEntity.h"
#include "rt4/PerlinNoise.h"
#include "rt4/PlainTile.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/Preferences.h"
#include "rt4/Rasteriser.h"
#include "rt4/Scenery.h"
#include "rt4/ScriptRunner.h"
#include "rt4/ShadowManager.h"
#include "rt4/ShapedTile.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/TextureProvider.h"
#include "rt4/Tile.h"
#include "rt4/UnderwaterMaterialRenderer.h"
#include "rt4/Wall.h"
#include "rt4/WallDecor.h"
#include "rt4/WaterMaterialRenderer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > SceneGraph::renderFlags;
jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<LinkedList> > > > SceneGraph::objStacks;
jvm::JArray<int> SceneGraph::WALL_DECO_ROT_SIZE_Y_DIR;
jvm::JArray<int> SceneGraph::WALL_OFFSET_Y;
jvm::JArray<int> SceneGraph::WALL_OFFSET_X;
jvm::JArray<int> SceneGraph::WALL_ROTATION_TYPE1;
jvm::JArray<int> SceneGraph::WALL_DRAW_FLAGS;
jvm::Ref<LinkedList> SceneGraph::projectiles;
jvm::Ref<LinkedList> SceneGraph::spotanims;
jvm::JArray<jvm::JArray<int> > SceneGraph::OVERLAY_SHAPE_VERTICES;
jvm::JArray<int> SceneGraph::WALL_DECO_ROT_SIZE_X_DIR;
jvm::JArray<int> SceneGraph::WALL_SCENERY_DIR_TYPE1;
jvm::JArray<int> SceneGraph::WALL_SCENERY_DIR_TYPE2;
jvm::JArray<int> SceneGraph::WALL_SCENERY_DIR_TYPE3;
jvm::JArray<int> SceneGraph::WALL_SCENERY_DIR_TYPE4;
jvm::JArray<int> SceneGraph::WALL_UNCULL_FLAGS;
jvm::JArray<int> SceneGraph::WALL_VISIBILITY_FLAGS;
jvm::JArray<jvm::JArray<bool> > SceneGraph::OVERLAY_TRIANGLE_FLAGS;
jvm::JArray<int> SceneGraph::projectedX;
jvm::JArray<int> SceneGraph::screenY;
jvm::JArray<int> SceneGraph::screenX;
jvm::JArray<int> SceneGraph::projectedZ;
jvm::JArray<int> SceneGraph::projectedY;
jvm::Ref<LinkedList> SceneGraph::tileQueue;
jvm::JArray<jvm::JArray<int> > SceneGraph::UNDERLAY_SHAPE_VERTICES;
jvm::JArray<int> SceneGraph::SHAPE_BLEND_VERTEX_COUNT;
jvm::JArray<int> SceneGraph::overlayEdgeLookup;
jvm::JArray<jvm::JArray<bool> > SceneGraph::tileEdgeMasks;
jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > SceneGraph::tiles;
jvm::JArray<jvm::JArray<jvm::JArray<int> > > SceneGraph::tileHeights;
jvm::JArray<jvm::JArray<jvm::JArray<int> > > SceneGraph::surfaceTileHeights;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > SceneGraph::tileOverlays;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > SceneGraph::tileShapes;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > SceneGraph::tileAngles;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > SceneGraph::tileUnderlays;
jvm::JArray<jvm::JArray<jvm::JArray<int> > > SceneGraph::occludeFlags;
jvm::JArray<int> SceneGraph::rowCount;
int SceneGraph::firstVisibleLevel = 99;
jvm::JArray<int> SceneGraph::rowChroma;
jvm::JArray<int> SceneGraph::rowSaturation;
jvm::JArray<int> SceneGraph::rowWeightedHue;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > SceneGraph::shadowmap;
jvm::JArray<int> SceneGraph::rowLightness;
jvm::JArray<jvm::Ref<Occluder> > SceneGraph::activeOccluders;
int SceneGraph::activeOccluderCount = 0;
int SceneGraph::sceneryLen = 0;
jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > SceneGraph::surfaceGroundTiles;
jvm::JArray<jvm::JArray<jvm::Ref<GlTile> > > SceneGraph::surfaceHdTiles;
jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > SceneGraph::underWaterGroundTiles;
jvm::JArray<jvm::JArray<jvm::Ref<GlTile> > > SceneGraph::underWaterHdTiles;
jvm::JArray<jvm::Ref<Occluder> > SceneGraph::occluders;
int SceneGraph::width;
int SceneGraph::length;
int SceneGraph::occluderCount;
jvm::JArray<jvm::Ref<Scenery> > SceneGraph::scenery;
jvm::JArray<jvm::Ref<Scenery> > SceneGraph::sceneryBuffer;
jvm::JArray<jvm::JArray<jvm::JArray<int> > > SceneGraph::underwaterTileHeights;
jvm::JArray<jvm::JArray<jvm::Ref<GlTile> > > SceneGraph::underwaterHdTiles;
int SceneGraph::levels;
jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > SceneGraph::occlusionHeights;
int SceneGraph::visibility;
jvm::JArray<jvm::JArray<int> > SceneGraph::tileWaterData;
jvm::JArray<jvm::JArray<jvm::JArray<int> > > SceneGraph::occlusionCache;
jvm::JArray<jvm::JArray<bool> > SceneGraph::visibleTiles;
jvm::JArray<jvm::JArray<bool> > SceneGraph::visibilityPoints;
int SceneGraph::currentChunkY;
int SceneGraph::currentChunkX;
int SceneGraph::lightnessJitter;
int SceneGraph::hueJitter;
int SceneGraph::cameraY;
int SceneGraph::cameraTileY;
int SceneGraph::sinYaw;
int SceneGraph::lastUnderwaterFogRange = -1;
jvm::JArray<int> SceneGraph::roofGroupMaxHeight;
int SceneGraph::cosPitch;
int SceneGraph::lastUnderwaterColor = -1;
int SceneGraph::sinPitch;
jvm::JArray<int> SceneGraph::roofGroupMinX;
jvm::JArray<int> SceneGraph::roofGroupMaxZ;
jvm::JArray<int> SceneGraph::roofGroupMinZ;
jvm::JArray<int> SceneGraph::roofGroupMaxX;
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

SceneGraph::SceneGraph() {
}

SceneGraph::~SceneGraph() {
}

bool SceneGraph::allLevelsAreVisible() {
    return GlRenderer::enabled || Preferences::allLevelsVisible;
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

jvm::Ref<Wall> SceneGraph::removeWall(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<Wall> wall = tile->wall;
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

jvm::Ref<Wall> SceneGraph::getWall(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    return tile == nullptr ? jvm::Ref<Wall>() : tile->wall;
}

jvm::Ref<WallDecor> SceneGraph::getWallDecor(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    return tile == nullptr ? jvm::Ref<WallDecor>() : tile->wallDecor;
}

jvm::Ref<Scenery> SceneGraph::getScenery(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    }
    for (int i = 0; i < tile->sceneryLen; i++) {
        jvm::Ref<Scenery> scenery = tile->scenery[i];
        if (((scenery->key >> 29) & INT64_C(3)) == INT64_C(2) && scenery->xMin == x && scenery->yMin == y) {
            return scenery;
        }
    }
    return nullptr;
}

jvm::Ref<GroundDecor> SceneGraph::getGroundDecor(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    return (tile == nullptr) || (tile->groundDecor == nullptr) ? jvm::Ref<GroundDecor>() : tile->groundDecor;
}

bool SceneGraph::isLocValid(int level, int x, int y, int64_t key) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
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

void SceneGraph::load(bool underwater) {
    rowWeightedHue = jvm::JArray<int>(104);
    rowSaturation = jvm::JArray<int>(104);
    firstVisibleLevel = 99;
    rowChroma = jvm::JArray<int>(104);
    int8_t plane = 0;
    if (underwater) {
        plane = (int8_t)1;
    } else {
        plane = (int8_t)4;
    }
    tileShapes = jvm::newArray3D<int8_t>(plane, 104, 104);
    rowCount = jvm::JArray<int>(104);
    occludeFlags = jvm::newArray3D<int>(plane, 105, 105);
    shadowmap = jvm::newArray3D<int8_t>(plane, 105, 105);
    tileOverlays = jvm::newArray3D<int8_t>(plane, 104, 104);
    rowLightness = jvm::JArray<int>(104);
    tileAngles = jvm::newArray3D<int8_t>(plane, 104, 104);
    tileUnderlays = jvm::newArray3D<int8_t>(plane, 104, 104);
}

void SceneGraph::unload() {
    rowChroma = nullptr;
    occludeFlags = nullptr;
    rowCount = nullptr;
    tileShapes = nullptr;
    tileAngles = nullptr;
    shadowmap = nullptr;
    tileOverlays = nullptr;
    tileUnderlays = nullptr;
    rowSaturation = nullptr;
    rowWeightedHue = nullptr;
    rowLightness = nullptr;
}

bool SceneGraph::isOccluded(int x, int z, int y) {
    for (int i = 0; i < activeOccluderCount; i++) {
        jvm::Borrowed<Occluder> occluder = activeOccluders[i];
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
    jvm::Ref<Tile> tile = tiles[level][x][y];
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

void SceneGraph::readTile(int baseX, int baseY, bool underwater, jvm::Ref<Buffer> buffer, int y, int x, int angle, int level) {
    int opcode = 0;
    if ((x < 0) || (x >= 104) || (y < 0) || (y >= 104)) {
        while (true) {
            opcode = buffer->g1();
            if (opcode == 0) {
                break;
            }
            if (opcode == 1) {
                buffer->g1();
                break;
            }
            if (opcode <= 49) {
                buffer->g1();
            }
        }
        return;
    }
    if (!underwater) {
        renderFlags[level][x][y] = (int8_t)0;
    }
    while (true) {
        opcode = buffer->g1();
        if (opcode == 0) {
            if (underwater) {
                tileHeights[0][x][y] = surfaceTileHeights[0][x][y];
            } else if (level == 0) {
                tileHeights[0][x][y] = -PerlinNoise::getTileHeight(y + baseY + 556238, baseX + x + 932731) * 8;
            } else {
                tileHeights[level][x][y] = tileHeights[level - 1][x][y] - 240;
            }
            break;
        }
        if (opcode == 1) {
            int height = buffer->g1();
            if (underwater) {
                tileHeights[0][x][y] = surfaceTileHeights[0][x][y] + height * 8;
            } else {
                if (height == 1) {
                    height = 0;
                }
                if (level == 0) {
                    tileHeights[0][x][y] = -height * 8;
                } else {
                    tileHeights[level][x][y] = tileHeights[level - 1][x][y] - height * 8;
                }
            }
            break;
        }
        if (opcode <= 49) {
            tileOverlays[level][x][y] = buffer->g1b();
            tileShapes[level][x][y] = (int8_t)((opcode - 2) / 4);
            tileAngles[level][x][y] = (int8_t)((opcode + angle - 2) & 0x3);
        } else if (opcode > 81) {
            tileUnderlays[level][x][y] = (int8_t)(opcode - 81);
        } else if (!underwater) {
            renderFlags[level][x][y] = (int8_t)(opcode - 49);
        }
    }
}

void SceneGraph::addLoc(int level, int orientation, int shape, int y, int layer, int x, int seqId) {
    if ((x < 0) || (y < 0) || (x >= 103) || (y >= 103)) {
        return;
    }
    int locId = 0;
    if (layer == 0) {
        jvm::Ref<Wall> wall = getWall(level, x, y);
        if (wall != nullptr) {
            locId = 2147483647 & (int)(jvm::lushr(wall->key, 32));
            if (shape == 2) {
                wall->primary = jvm::jnew<Loc>(locId, 2, orientation + 4, level, x, y, seqId, false, wall->primary);
                wall->secondary = jvm::jnew<Loc>(locId, 2, (orientation + 1) & 0x3, level, x, y, seqId, false, wall->secondary);
            } else {
                wall->primary = jvm::jnew<Loc>(locId, shape, orientation, level, x, y, seqId, false, wall->primary);
            }
        }
    }
    if (layer == 1) {
        jvm::Ref<WallDecor> wallDecor = getWallDecor(level, x, y);
        if (wallDecor != nullptr) {
            locId = (int)(jvm::lushr(wallDecor->key, 32)) & 2147483647;
            if ((shape == 4) || (shape == 5)) {
                wallDecor->primary = jvm::jnew<Loc>(locId, 4, orientation, level, x, y, seqId, false, wallDecor->primary);
            } else if (shape == 6) {
                wallDecor->primary = jvm::jnew<Loc>(locId, 4, orientation + 4, level, x, y, seqId, false, wallDecor->primary);
            } else if (shape == 7) {
                wallDecor->primary = jvm::jnew<Loc>(locId, 4, ((orientation + 2) & 0x3) + 4, level, x, y, seqId, false, wallDecor->primary);
            } else if (shape == 8) {
                wallDecor->primary = jvm::jnew<Loc>(locId, 4, orientation + 4, level, x, y, seqId, false, wallDecor->primary);
                wallDecor->secondary = jvm::jnew<Loc>(locId, 4, ((orientation + 2) & 0x3) + 4, level, x, y, seqId, false, wallDecor->secondary);
            }
        }
    }
    if (layer == 2) {
        if (shape == 11) {
            shape = 10;
        }
        jvm::Ref<Scenery> scenery = getScenery(level, x, y);
        if (scenery != nullptr) {
            scenery->entity = jvm::jnew<Loc>((int)(jvm::lushr(scenery->key, 32)) & 2147483647, shape, orientation, level, x, y, seqId, false, scenery->entity);
        }
    }
    if (layer == 3) {
        jvm::Ref<GroundDecor> groundDecor = getGroundDecor(level, x, y);
        if (groundDecor != nullptr) {
            groundDecor->entity = jvm::jnew<Loc>(2147483647 & (int)(jvm::lushr(groundDecor->key, 32)), 22, orientation, level, x, y, seqId, false, groundDecor->entity);
        }
    }
}

void SceneGraph::setGroundDecor(int level, int x, int y, int zFine, jvm::Ref<Entity> entity, int64_t key, bool flat) {
    if (entity == nullptr) {
        return;
    }
    jvm::Ref<GroundDecor> groundDecor = jvm::jnew<GroundDecor>();
    groundDecor->entity = entity;
    groundDecor->xFine = x * 128 + 64;
    groundDecor->yFine = y * 128 + 64;
    groundDecor->zFine = zFine;
    groundDecor->key = key;
    groundDecor->flat = flat;
    if (tiles[level][x][y] == nullptr) {
        tiles[level][x][y] = jvm::jnew<Tile>(level, x, y);
    }
    tiles[level][x][y]->groundDecor = groundDecor;
}

int SceneGraph::getLocCollisionMask(int shapeRotation) {
    int shape = shapeRotation & 0x3F;
    int rotation = (shapeRotation >> 6) & 0x3;
    if (shape == 18) {
        if (rotation == 0) {
            return 1;
        }
        if (rotation == 1) {
            return 2;
        }
        if (rotation == 2) {
            return 4;
        }
        if (rotation == 3) {
            return 8;
        }
    } else if ((shape == 19) || (shape == 21)) {
        if (rotation == 0) {
            return 16;
        }
        if (rotation == 1) {
            return 32;
        }
        if (rotation == 2) {
            return 64;
        }
        if (rotation == 3) {
            return 128;
        }
    }
    return 0;
}

void SceneGraph::setWall(int level, int x, int y, int zFine, jvm::Ref<Entity> primary, jvm::Ref<Entity> secondary, int primaryFlags, int secondaryFlags, int64_t key) {
    if (primary == nullptr && secondary == nullptr) {
        return;
    }
    jvm::Ref<Wall> wall = jvm::jnew<Wall>();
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
            tiles[level0][x][y] = jvm::jnew<Tile>(level0, x, y);
        }
    }
    tiles[level][x][y]->wall = wall;
}

void SceneGraph::init(int tileVisibility, bool hasUnderWaterMap) {
    width = 104;
    length = 104;
    visibility = tileVisibility;
    surfaceGroundTiles = jvm::newArray3D<jvm::Ref<Tile>>(4, width, length);
    surfaceTileHeights = jvm::newArray3D<int>(4, width + 1, length + 1);
    if (GlRenderer::enabled) {
        surfaceHdTiles = jvm::JArray<jvm::JArray<jvm::Ref<GlTile> > >(4);
    }
    if (hasUnderWaterMap) {
        underWaterGroundTiles = jvm::newArray3D<jvm::Ref<Tile>>(1, width, length);
        tileWaterData = jvm::newArray2D<int>(width, length);
        underwaterTileHeights = jvm::newArray3D<int>(1, width + 1, length + 1);
        if (GlRenderer::enabled) {
            underWaterHdTiles = jvm::JArray<jvm::JArray<jvm::Ref<GlTile> > >(1);
        }
    } else {
        underWaterGroundTiles = nullptr;
        tileWaterData = nullptr;
        underwaterTileHeights = nullptr;
        underWaterHdTiles = nullptr;
    }
    setUnderwater(false);
    occluders = jvm::JArray<jvm::Ref<Occluder> >(500);
    occluderCount = 0;
    activeOccluders = jvm::JArray<jvm::Ref<Occluder> >(500);
    activeOccluderCount = 0;
    occlusionCache = jvm::newArray3D<int>(4, width + 1, length + 1);
    scenery = jvm::JArray<jvm::Ref<Scenery> >(5000);
    sceneryLen = 0;
    sceneryBuffer = jvm::JArray<jvm::Ref<Scenery> >(100);
    visibleTiles = jvm::newArray2D<bool>(visibility + visibility + 1, visibility + visibility + 1);
    visibilityPoints = jvm::newArray2D<bool>(visibility + visibility + 2, visibility + visibility + 2);
    occlusionHeights = jvm::newArray3D<int8_t>(4, width, length);
}

int64_t SceneGraph::getWallKey(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    return (tile == nullptr) || (tile->wall == nullptr) ? INT64_C(0) : tile->wall->key;
}

int64_t SceneGraph::getWallDecorKey(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    return (tile == nullptr) || (tile->wallDecor == nullptr) ? INT64_C(0) : tile->wallDecor->key;
}

int64_t SceneGraph::getSceneryKey(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return INT64_C(0);
    }
    for (int i = 0; i < tile->sceneryLen; i++) {
        jvm::Ref<Scenery> scenery = tile->scenery[i];
        if (((scenery->key >> 29) & INT64_C(3)) == INT64_C(2) && scenery->xMin == x && scenery->yMin == y) {
            return scenery->key;
        }
    }
    return INT64_C(0);
}

jvm::Ref<WallDecor> SceneGraph::removeWallDecor(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<WallDecor> wallDecor = tile->wallDecor;
        tile->wallDecor = nullptr;
        return wallDecor;
    }
}

jvm::Ref<Scenery> SceneGraph::removeScenery(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    }
    for (int i = 0; i < tile->sceneryLen; i++) {
        jvm::Ref<Scenery> scenery = tile->scenery[i];
        if (((scenery->key >> 29) & INT64_C(3)) == INT64_C(2) && scenery->xMin == x && scenery->yMin == y) {
            removeScenery(scenery);
            return scenery;
        }
    }
    return nullptr;
}

jvm::Ref<GroundDecor> SceneGraph::removeGroundDecor(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<GroundDecor> groundDecor = tile->groundDecor;
        tile->groundDecor = nullptr;
        return groundDecor;
    }
}

void SceneGraph::removeScenery(jvm::Ref<Scenery> scenery) {
    for (int x = scenery->xMin; x <= scenery->xMax; x++) {
        for (int y = scenery->yMin; y <= scenery->yMax; y++) {
            jvm::Ref<Tile> tile = tiles[scenery->level][x][y];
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

void SceneGraph::buildScene(jvm::JArray<jvm::Ref<CollisionMap> > collisionMaps, bool underwater) {
    int level = 0;
    int x = 0;
    if (!underwater) {
        for (level = 0; level < 4; level++) {
            for (x = 0; x < 104; x++) {
                for (int y = 0; y < 104; y++) {
                    if ((renderFlags[level][x][y] & 0x1) == 1) {
                        int transformedLevel = level;
                        if ((renderFlags[1][x][y] & 0x2) == 2) {
                            transformedLevel = level - 1;
                        }
                        if (transformedLevel >= 0) {
                            collisionMaps[transformedLevel]->flagTile(y, x);
                        }
                    }
                }
            }
        }
        hueJitter += jvm::d2i((jvm::mathRandom() * 5.0)) - 2;
        if (hueJitter < -16) {
            hueJitter = -16;
        }
        if (hueJitter > 16) {
            hueJitter = 16;
        }
        lightnessJitter += jvm::d2i((jvm::mathRandom() * 5.0)) - 2;
        if (lightnessJitter < -8) {
            lightnessJitter = -8;
        }
        if (lightnessJitter > 8) {
            lightnessJitter = 8;
        }
    }
    int8_t levels = 0;
    if (underwater) {
        levels = (int8_t)1;
    } else {
        levels = (int8_t)4;
    }
    level = (lightnessJitter >> 2) << 10;
    jvm::JArray<jvm::JArray<int> > underlayColors = jvm::newArray2D<int>(104, 104);
    jvm::JArray<jvm::JArray<int> > tileLightness = jvm::newArray2D<int>(104, 104);
    x = hueJitter >> 1;
    int currentLevel = 0;
    int i = 0;
    int j = 0;
    int k = 0;
    int overlay = 0;
    int m = 0;
    int n = 0;
    int p = 0;
    int z = 0;
    int q = 0;
    int r = 0;
    int s = 0;
    for (currentLevel = 0; currentLevel < levels; currentLevel++) {
        jvm::JArray<jvm::JArray<int8_t> > shadowData = shadowmap[currentLevel];
        int t = 0;
        int v = 0;
        int w = 0;
        int u = 0;
        if (!GlRenderer::enabled) {
            i = jvm::d2i(std::sqrt(5100.0));
            j = (i * 768) >> 8;
            for (k = 1; k < 103; k++) {
                for (overlay = 1; overlay < 103; overlay++) {
                    p = tileHeights[currentLevel][overlay][k + 1] - tileHeights[currentLevel][overlay][k - 1];
                    n = tileHeights[currentLevel][overlay + 1][k] - tileHeights[currentLevel][overlay - 1][k];
                    z = jvm::d2i(std::sqrt((double)(n * n + p * p + 65536)));
                    s = jvm::idiv((p << 8), z);
                    r = jvm::idiv(-65536, z);
                    q = jvm::idiv((n << 8), z);
                    t = (shadowData[overlay][k] >> 1) + (shadowData[overlay][k - 1] >> 2) + (shadowData[overlay - -1][k] >> 3) + (shadowData[overlay - 1][k] >> 2) + (shadowData[overlay][k + 1] >> 3);
                    m = jvm::idiv((s * -50 + q * -50 + r * -10), j) + 74;
                    tileLightness[overlay][k] = m - t;
                }
            }
        } else if (Preferences::highDetailLighting) {
            for (i = 1; i < 103; i++) {
                for (j = 1; j < 103; j++) {
                    overlay = (shadowData[j + 1][i] >> 3) + (shadowData[j - 1][i] >> 2) + (shadowData[j][i + -1] >> 2) + (shadowData[j][i + 1] >> 3) + (shadowData[j][i] >> 1);
                    tileLightness[j][i] = 74 - overlay;
                }
            }
        } else {
            i = jvm::f2i(FogManager::light0Position[0]);
            j = jvm::f2i(FogManager::light0Position[1]);
            k = jvm::f2i(FogManager::light0Position[2]);
            overlay = jvm::d2i(std::sqrt((double)(j * j + i * i + k * k)));
            m = (overlay * 1024) >> 8;
            for (n = 1; n < 103; n++) {
                for (p = 1; p < 103; p++) {
                    q = tileHeights[currentLevel][p + 1][n] - tileHeights[currentLevel][p - 1][n];
                    r = tileHeights[currentLevel][p][n + 1] - tileHeights[currentLevel][p][n - 1];
                    s = jvm::d2i(std::sqrt((double)(q * q + r * r + 65536)));
                    t = jvm::idiv((q << 8), s);
                    u = (shadowData[p][n + 1] >> 3) + (shadowData[p][n - 1] >> 2) + (shadowData[p - 1][n] >> 2) + (shadowData[p + 1][n] >> 3) + (shadowData[p][n] >> 1);
                    v = jvm::idiv(-65536, s);
                    w = jvm::idiv((r << 8), s);
                    z = jvm::idiv((k * w + i * t + v * j), m) + 96;
                    tileLightness[p][n] = z - jvm::f2i(((float)u * 1.7f));
                }
            }
        }
        for (i = 0; i < 104; i++) {
            rowWeightedHue[i] = 0;
            rowSaturation[i] = 0;
            rowLightness[i] = 0;
            rowChroma[i] = 0;
            rowCount[i] = 0;
        }
        for (i = -5; i < 104; i++) {
            for (j = 0; j < 104; j++) {
                k = i + 5;
                int unused = 0;
                if (k < 104) {
                    overlay = tileUnderlays[currentLevel][k][j] & 0xFF;
                    if (overlay > 0) {
                        jvm::Ref<FluType> type = FluTypeList::get(overlay - 1);
                        rowWeightedHue[j] += type->weightedHue;
                        rowSaturation[j] += type->saturation;
                        rowLightness[j] += type->lightness;
                        rowChroma[j] += type->chroma;
                        unused = rowCount[j]++;
                    }
                }
                overlay = i - 5;
                if (overlay >= 0) {
                    m = tileUnderlays[currentLevel][overlay][j] & 0xFF;
                    if (m > 0) {
                        jvm::Ref<FluType> fluType2 = FluTypeList::get(m - 1);
                        rowWeightedHue[j] -= fluType2->weightedHue;
                        rowSaturation[j] -= fluType2->saturation;
                        rowLightness[j] -= fluType2->lightness;
                        rowChroma[j] -= fluType2->chroma;
                        unused = rowCount[j]--;
                    }
                }
            }
            if (i >= 0) {
                j = 0;
                overlay = 0;
                k = 0;
                m = 0;
                n = 0;
                for (p = -5; p < 104; p++) {
                    z = p + 5;
                    if (z < 104) {
                        k += rowSaturation[z];
                        n += rowCount[z];
                        j += rowWeightedHue[z];
                        m += rowChroma[z];
                        overlay += rowLightness[z];
                    }
                    q = p - 5;
                    if (q >= 0) {
                        k -= rowSaturation[q];
                        m -= rowChroma[q];
                        j -= rowWeightedHue[q];
                        n -= rowCount[q];
                        overlay -= rowLightness[q];
                    }
                    if (p >= 0 && n > 0) {
                        underlayColors[i][p] = ColorUtils::packHsl(jvm::idiv(overlay, n), jvm::idiv(k, n), jvm::idiv(j * 256, m));
                    }
                }
            }
        }
        for (i = 1; i < 103; i++) {
            for (j = 1; j < 103; j++) {
                {
                    if (underwater || allLevelsAreVisible() || ((renderFlags[0][i][j] & 0x2) != 0) || ((renderFlags[currentLevel][i][j] & 0x10) == 0 && SceneGraph::getRenderLevel(j, i, currentLevel) == centralPlane)) {
                        if (firstVisibleLevel > currentLevel) {
                            firstVisibleLevel = currentLevel;
                        }
                        k = tileUnderlays[currentLevel][i][j] & 0xFF;
                        overlay = tileOverlays[currentLevel][i][j] & 0xFF;
                        if ((k > 0) || (overlay > 0)) {
                            n = tileHeights[currentLevel][i + 1][j];
                            m = tileHeights[currentLevel][i][j];
                            z = tileHeights[currentLevel][i][j + 1];
                            p = tileHeights[currentLevel][i + 1][j + 1];
                            if (currentLevel > 0) {
                                bool occludesUnder = (k != 0) || (tileShapes[currentLevel][i][j] == 0);
                                if (overlay > 0 && !FloTypeList::get(overlay - 1)->occludeUnderlay) {
                                    occludesUnder = false;
                                }
                                if (occludesUnder && m == n && m == p && z == m) {
                                    occludeFlags[currentLevel][i][j] |= 0x4;
                                }
                            }
                            if (k <= 0) {
                                q = -1;
                                r = 0;
                            } else {
                                q = underlayColors[i][j];
                                s = (q & 0x7F) + x;
                                if (s < 0) {
                                    s = 0;
                                } else if (s > 127) {
                                    s = 127;
                                }
                                t = (q & 0x380) + ((q + level) & 0xFC00) + s;
                                r = Rasteriser::palette[ColorUtils::multiplyLightnessSafe(96, t)];
                            }
                            s = tileLightness[i][j];
                            w = tileLightness[i][j + 1];
                            t = tileLightness[i + 1][j];
                            v = tileLightness[i + 1][j + 1];
                            if (overlay == 0) {
                                setTile(currentLevel, i, j, 0, 0, -1, m, n, p, z, ColorUtils::multiplyLightnessSafe(s, q), ColorUtils::multiplyLightnessSafe(t, q), ColorUtils::multiplyLightnessSafe(v, q), ColorUtils::multiplyLightnessSafe(w, q), 0, 0, 0, 0, r, 0);
                                if (GlRenderer::enabled && currentLevel > 0 && q != -1 && FluTypeList::get(k - 1)->blockShadow) {
                                    ShadowManager::addFloorShadow(0, 0, true, false, i, j, m - tileHeights[0][i][j], -tileHeights[0][i + 1][j] + n, p - tileHeights[0][i + 1][j + 1], z - tileHeights[0][i][j + 1]);
                                }
                                if (GlRenderer::enabled && !underwater && SceneGraph::tileWaterData != nullptr && currentLevel == 0) {
                                    for (u = i - 1; u <= i + 1; u++) {
                                        for (int ny = j - 1; ny <= j + 1; ny++) {
                                            if (((u != i) || (j != ny)) && u >= 0 && u < 104 && ny >= 0 && ny < 104) {
                                                int adjOverlay = tileOverlays[currentLevel][u][ny] & 0xFF;
                                                if (adjOverlay != 0) {
                                                    jvm::Ref<FloType> adjFloType = FloTypeList::get(adjOverlay - 1);
                                                    if (adjFloType->texture != -1 && Rasteriser::textureProvider->getMaterialType(adjFloType->texture) == MaterialManager::WATER) {
                                                        tileWaterData[i][j] = adjFloType->waterColor + (adjFloType->waterOpacity << 24);
                                                        goto tileLoop_continue1;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            } else {
                                u = tileShapes[currentLevel][i][j] + 1;
                                int8_t overlayAngle = tileAngles[currentLevel][i][j];
                                jvm::Ref<FloType> overlayType = FloTypeList::get(overlay - 1);
                                int overlayBaseColor = 0;
                                int overlayRgb = 0;
                                int texture = 0;
                                if (GlRenderer::enabled && !underwater && SceneGraph::tileWaterData != nullptr && currentLevel == 0) {
                                    if (overlayType->texture != -1 && Rasteriser::textureProvider->getMaterialType(overlayType->texture) == MaterialManager::WATER) {
                                        tileWaterData[i][j] = (overlayType->waterOpacity << 24) + overlayType->waterColor;
                                    } else {
                                        for (texture = i - 1; texture <= i + 1; texture++) {
                                            for (overlayBaseColor = j - 1; overlayBaseColor <= j + 1; overlayBaseColor++) {
                                                if (((i != texture) || (overlayBaseColor != j)) && texture >= 0 && texture < 104 && overlayBaseColor >= 0 && overlayBaseColor < 104) {
                                                    overlayRgb = tileOverlays[currentLevel][texture][overlayBaseColor] & 0xFF;
                                                    if (overlayRgb != 0) {
                                                        jvm::Ref<FloType> adjFloType2 = FloTypeList::get(overlayRgb - 1);
                                                        if (adjFloType2->texture != -1 && Rasteriser::textureProvider->getMaterialType(adjFloType2->texture) == MaterialManager::WATER) {
                                                            tileWaterData[i][j] = adjFloType2->waterColor + (adjFloType2->waterOpacity << 24);
                                                            goto adjacentWaterSearch_break2;
                                                        }
                                                    }
                                                }
                                            }
                                        }
                                        adjacentWaterSearch_break2:;
                                    }
                                }
                                texture = overlayType->texture;
                                if (texture >= 0 && !Rasteriser::textureProvider->isTextureRepeating(texture)) {
                                    texture = -1;
                                }
                                int adjustedHsl = 0;
                                int adjustedHue = 0;
                                if (texture >= 0) {
                                    overlayBaseColor = -1;
                                    overlayRgb = Rasteriser::palette[ColorUtils::multiplyLightnessGrayscale(Rasteriser::textureProvider->getAverageColor(texture), 96)];
                                } else if (overlayType->baseColor == -1) {
                                    overlayBaseColor = -2;
                                    overlayRgb = 0;
                                } else {
                                    overlayBaseColor = overlayType->baseColor;
                                    adjustedHue = x + (overlayBaseColor & 0x7F);
                                    if (adjustedHue < 0) {
                                        adjustedHue = 0;
                                    } else if (adjustedHue > 127) {
                                        adjustedHue = 127;
                                    }
                                    adjustedHsl = (overlayBaseColor & 0x380) + (((overlayBaseColor + level) & 0xFC00) + adjustedHue);
                                    overlayRgb = Rasteriser::palette[ColorUtils::multiplyLightnessGrayscale(adjustedHsl, 96)];
                                }
                                if (overlayType->secondaryColor >= 0) {
                                    adjustedHue = overlayType->secondaryColor;
                                    adjustedHsl = x + (adjustedHue & 0x7F);
                                    if (adjustedHsl < 0) {
                                        adjustedHsl = 0;
                                    } else if (adjustedHsl > 127) {
                                        adjustedHsl = 127;
                                    }
                                    int secondaryHsl = (adjustedHue & 0x380) + (((adjustedHue + level) & 0xFC00) + adjustedHsl);
                                    overlayRgb = Rasteriser::palette[ColorUtils::multiplyLightnessGrayscale(secondaryHsl, 96)];
                                }
                                setTile(currentLevel, i, j, u, (int)overlayAngle, texture, m, n, p, z, ColorUtils::multiplyLightnessSafe(s, q), ColorUtils::multiplyLightnessSafe(t, q), ColorUtils::multiplyLightnessSafe(v, q), ColorUtils::multiplyLightnessSafe(w, q), ColorUtils::multiplyLightnessGrayscale(overlayBaseColor, s), ColorUtils::multiplyLightnessGrayscale(overlayBaseColor, t), ColorUtils::multiplyLightnessGrayscale(overlayBaseColor, v), ColorUtils::multiplyLightnessGrayscale(overlayBaseColor, w), r, overlayRgb);
                                if (GlRenderer::enabled && currentLevel > 0) {
                                    ShadowManager::addFloorShadow(u, (int)overlayAngle, (overlayBaseColor == -2) || !overlayType->castsShadow, (q == -1) || !FluTypeList::get(k - 1)->blockShadow, i, j, m - tileHeights[0][i][j], n - tileHeights[0][i + 1][j], p - tileHeights[0][i + 1][j + 1], -tileHeights[0][i][j + 1] + z);
                                }
                            }
                        }
                    }
                }
                tileLoop_continue1:;
            }
        }
        if (GlRenderer::enabled) {
            jvm::JArray<jvm::JArray<float> > normalsY = jvm::newArray2D<float>(105, 105);
            jvm::JArray<jvm::JArray<int> > levelHeights = tileHeights[currentLevel];
            jvm::JArray<jvm::JArray<float> > normalsX = jvm::newArray2D<float>(105, 105);
            jvm::JArray<jvm::JArray<float> > normalsZ = jvm::newArray2D<float>(105, 105);
            m = 1;
            while (true) {
                if (m > 103) {
                    jvm::JArray<jvm::Ref<GlTile> > plainTiles;
                    if (underwater) {
                        plainTiles = buildGlPlainTiles(renderFlags, tileShapes[currentLevel], tileUnderlays[currentLevel], tileLightness, normalsX, tileWaterData, tileOverlays[currentLevel], tileAngles[currentLevel], normalsY, currentLevel, normalsZ, underlayColors, tileHeights[currentLevel], surfaceTileHeights[0]);
                        setUnderwaterHdTiles(currentLevel, plainTiles);
                        break;
                    }
                    plainTiles = buildGlPlainTiles(renderFlags, tileShapes[currentLevel], tileUnderlays[currentLevel], tileLightness, normalsX, nullptr, tileOverlays[currentLevel], tileAngles[currentLevel], normalsY, currentLevel, normalsZ, underlayColors, tileHeights[currentLevel], nullptr);
                    jvm::JArray<jvm::Ref<GlTile> > shapedTiles = buildGlShapedTiles(normalsX, normalsY, tileHeights[currentLevel], currentLevel, normalsZ, tileAngles[currentLevel], tileLightness, tileShapes[currentLevel], tileUnderlays[currentLevel], tileOverlays[currentLevel], renderFlags);
                    jvm::JArray<jvm::Ref<GlTile> > allTiles = jvm::JArray<jvm::Ref<GlTile> >(plainTiles.length() + shapedTiles.length());
                    for (z = 0; z < plainTiles.length(); z++) {
                        allTiles[z] = plainTiles[z];
                    }
                    for (z = 0; z < shapedTiles.length(); z++) {
                        allTiles[plainTiles.length() + z] = shapedTiles[z];
                    }
                    setUnderwaterHdTiles(currentLevel, allTiles);
                    buildGlLighting(normalsZ, tileUnderlays[currentLevel], tileAngles[currentLevel], LightingManager::lights, currentLevel, LightingManager::lightCount, normalsX, tileShapes[currentLevel], tileOverlays[currentLevel], tileHeights[currentLevel], normalsY);
                    break;
                }
                for (n = 1; n <= 103; n++) {
                    z = levelHeights[n][m + 1] - levelHeights[n][m - 1];
                    p = levelHeights[n + 1][m] - levelHeights[n - 1][m];
                    float normalLen = (float)std::sqrt((double)(p * p + z * z + 65536));
                    normalsY[n][m] = (float)p / normalLen;
                    normalsX[n][m] = -256.0f / normalLen;
                    normalsZ[n][m] = (float)z / normalLen;
                }
                m++;
            }
        }
        tileUnderlays[currentLevel] = nullptr;
        tileOverlays[currentLevel] = nullptr;
        tileShapes[currentLevel] = nullptr;
        tileAngles[currentLevel] = nullptr;
        shadowmap[currentLevel] = nullptr;
    }
    mergeSceneNormals();
    if (underwater) {
        return;
    }
    int col = 0;
    for (currentLevel = 0; currentLevel < 104; currentLevel++) {
        for (col = 0; col < 104; col++) {
            if ((renderFlags[1][currentLevel][col] & 0x2) == 2) {
                bridgeTile(currentLevel, col);
            }
        }
    }
    for (currentLevel = 0; currentLevel < 4; currentLevel++) {
        for (col = 0; col <= 104; col++) {
            for (i = 0; i <= 104; i++) {
                if ((occludeFlags[currentLevel][i][col] & 0x1) != 0) {
                    m = currentLevel;
                    for (j = col; j > 0 && (occludeFlags[currentLevel][i][j - 1] & 0x1) != 0; j--) {
                    }
                    overlay = currentLevel;
                    for (k = col; k < 104 && (occludeFlags[currentLevel][i][k + 1] & 0x1) != 0; k++) {
                    }
                    while (overlay > 0) {
                        for (n = j; n <= k; n++) {
                            if ((occludeFlags[overlay - 1][i][n] & 0x1) == 0) {
                                goto expandLevelDown_break3;
                            }
                        }
                        overlay--;
                    }
                    expandLevelDown_break3:;
                    while (m < 3) {
                        for (n = j; n <= k; n++) {
                            if ((occludeFlags[m + 1][i][n] & 0x1) == 0) {
                                goto expandLevelUp_break4;
                            }
                        }
                        m++;
                    }
                    expandLevelUp_break4:;
                    n = (m + 1 - overlay) * (-j + (k - -1));
                    if (n >= 8) {
                        z = tileHeights[m][i][j] - 240;
                        q = tileHeights[overlay][i][j];
                        Occluder::add(1, i * 128, i * 128, j * 128, k * 128 + 128, z, q);
                        for (r = overlay; r <= m; r++) {
                            for (s = j; s <= k; s++) {
                                occludeFlags[r][i][s] &= -2;
                            }
                        }
                    }
                }
                if ((occludeFlags[currentLevel][i][col] & 0x2) != 0) {
                    for (j = i; j > 0 && (occludeFlags[currentLevel][j - 1][col] & 0x2) != 0; j--) {
                    }
                    m = currentLevel;
                    overlay = currentLevel;
                    for (k = i; k < 104 && (occludeFlags[currentLevel][k + 1][col] & 0x2) != 0; k++) {
                    }
                    while (overlay > 0) {
                        for (n = j; n <= k; n++) {
                            if ((occludeFlags[overlay - 1][n][col] & 0x2) == 0) {
                                goto expandLevelDown_break5;
                            }
                        }
                        overlay--;
                    }
                    expandLevelDown_break5:;
                    while (m < 3) {
                        for (n = j; n <= k; n++) {
                            if ((occludeFlags[m + 1][n][col] & 0x2) == 0) {
                                goto expandLevelUp_break6;
                            }
                        }
                        m++;
                    }
                    expandLevelUp_break6:;
                    n = (k + 1 - j) * (-overlay + m - -1);
                    if (n >= 8) {
                        z = tileHeights[m][j][col] - 240;
                        q = tileHeights[overlay][j][col];
                        Occluder::add(2, j * 128, k * 128 + 128, col * 128, col * 128, z, q);
                        for (r = overlay; r <= m; r++) {
                            for (s = j; s <= k; s++) {
                                occludeFlags[r][s][col] &= -3;
                            }
                        }
                    }
                }
                if ((occludeFlags[currentLevel][i][col] & 0x4) != 0) {
                    j = i;
                    k = i;
                    for (overlay = col; overlay > 0 && (occludeFlags[currentLevel][i][overlay - 1] & 0x4) != 0; overlay--) {
                    }
                    for (m = col; m < 104 && (occludeFlags[currentLevel][i][m + 1] & 0x4) != 0; m++) {
                    }
                    while (j > 0) {
                        for (n = overlay; n <= m; n++) {
                            if ((occludeFlags[currentLevel][j - 1][n] & 0x4) == 0) {
                                goto expandMinX_break7;
                            }
                        }
                        j--;
                    }
                    expandMinX_break7:;
                    while (k < 104) {
                        for (n = overlay; n <= m; n++) {
                            if ((occludeFlags[currentLevel][k + 1][n] & 0x4) == 0) {
                                goto expandMaxX_break8;
                            }
                        }
                        k++;
                    }
                    expandMaxX_break8:;
                    if ((k + 1 - j) * (m - (overlay - 1)) >= 4) {
                        n = tileHeights[currentLevel][j][overlay];
                        Occluder::add(4, j * 128, k * 128 + 128, overlay * 128, m * 128 + 128, n, n);
                        for (p = j; p <= k; p++) {
                            for (z = overlay; z <= m; z++) {
                                occludeFlags[currentLevel][p][z] &= -5;
                            }
                        }
                    }
                }
            }
        }
    }
}

void SceneGraph::setUnderwaterHdTiles(int level, jvm::JArray<jvm::Ref<GlTile> > hdTiles) {
    underwaterHdTiles[level] = hdTiles;
}

void SceneGraph::setTile(int level, int x, int y, int shape, int angle, int texture, int heightSW, int heightSE, int heightNE, int heightNW, int underlayColorSW, int underlayColorSE, int underlayColorNE, int underlayColorNW, int overlayColorSW, int overlayColorSE, int overlayColorNE, int overlayColorNW, int underlayRgb, int overlayRgb) {
    jvm::Ref<PlainTile> tile;
    int level0 = 0;
    if (shape == 0) {
        tile = jvm::jnew<PlainTile>(underlayColorSW, underlayColorSE, underlayColorNE, underlayColorNW, -1, underlayRgb, false);
        for (level0 = level; level0 >= 0; level0--) {
            if (tiles[level0][x][y] == nullptr) {
                tiles[level0][x][y] = jvm::jnew<Tile>(level0, x, y);
            }
        }
        tiles[level][x][y]->plainTile = tile;
    } else if (shape == 1) {
        tile = jvm::jnew<PlainTile>(overlayColorSW, overlayColorSE, overlayColorNE, overlayColorNW, texture, overlayRgb, heightSW == heightSE && heightSW == heightNE && heightSW == heightNW);
        for (level0 = level; level0 >= 0; level0--) {
            if (tiles[level0][x][y] == nullptr) {
                tiles[level0][x][y] = jvm::jnew<Tile>(level0, x, y);
            }
        }
        tiles[level][x][y]->plainTile = tile;
    } else {
        jvm::Ref<ShapedTile> shapedTile = jvm::jnew<ShapedTile>(shape, angle, texture, x, y, heightSW, heightSE, heightNE, heightNW, underlayColorSW, underlayColorSE, underlayColorNE, underlayColorNW, overlayColorSW, overlayColorSE, overlayColorNE, overlayColorNW, underlayRgb, overlayRgb);
        for (level0 = level; level0 >= 0; level0--) {
            if (tiles[level0][x][y] == nullptr) {
                tiles[level0][x][y] = jvm::jnew<Tile>(level0, x, y);
            }
        }
        tiles[level][x][y]->shapedTile = shapedTile;
    }
}

void SceneGraph::mergeSceneNormals() {
    for (int level = 0; level < levels; level++) {
        for (int x = 0; x < width; x++) {
            for (int y = 0; y < length; y++) {
                jvm::Ref<Tile> tile = tiles[level][x][y];
                if (tile != nullptr) {
                    jvm::Ref<Wall> wall = tile->wall;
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
                        jvm::Ref<Scenery> s = tile->scenery[i];
                        if (s != nullptr && s->entity->canMerge()) {
                            mergeEntityNormals(s->entity, level, x, y, s->xMax + 1 - s->xMin, s->yMax - s->yMin + 1);
                            s->entity = s->entity->createModel();
                        }
                    }
                    jvm::Ref<GroundDecor> groundDecor = tile->groundDecor;
                    if (groundDecor != nullptr && groundDecor->entity->canMerge()) {
                        mergeGroundDecorNormals(groundDecor->entity, level, x, y);
                        groundDecor->entity = groundDecor->entity->createModel();
                    }
                }
            }
        }
    }
}

bool SceneGraph::addSceneryEntity(int level, int xMin, int yMin, int xSize, int ySize, int xFine, int yFine, int zFine, jvm::Ref<Entity> entity, int orientation, bool temporary, int64_t key) {
    bool isUnderwater = tileHeights == underwaterTileHeights;
    int waterData = 0;
    int x = 0;
    for (int tx = xMin; tx < xMin + xSize; tx++) {
        for (x = yMin; x < yMin + ySize; x++) {
            if ((tx < 0) || (x < 0) || (tx >= width) || (x >= length)) {
                return false;
            }
            jvm::Ref<Tile> tile = tiles[level][tx][x];
            if (tile != nullptr && tile->sceneryLen >= 5) {
                return false;
            }
        }
    }
    jvm::Ref<Scenery> s = jvm::jnew<Scenery>();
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
                    tiles[lvl][x][y] = jvm::jnew<Tile>(lvl, x, y);
                }
            }
            jvm::Ref<Tile> tile = tiles[level][x][y];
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

bool SceneGraph::add(int level, int xFine, int yFine, int zFine, int radius, jvm::Ref<Entity> entity, int orientation, int64_t key, bool extendWithOrientation) {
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

void SceneGraph::addGroundDecorEntity(int y, int x, int level, int layer, int transformedLevel, jvm::Ref<CollisionMap> collision) {
    int64_t key = INT64_C(0);
    if (layer == 0) {
        key = getWallKey(level, x, y);
    } else if (layer == 1) {
        key = getWallDecorKey(level, x, y);
    } else if (layer == 2) {
        key = getSceneryKey(level, x, y);
    } else if (layer == 3) {
        key = getGroundDecorKey(level, x, y);
    }
    int shape = ((int)key >> 14) & 0x1F;
    int id = (int)(jvm::lushr(key, 32)) & 2147483647;
    jvm::Ref<LocType> type = LocTypeList::get(id);
    if (type->hasAreaSound()) {
        AreaSoundManager::remove(x, type, y, level);
    }
    int angle = ((int)key >> 20) & 0x3;
    if (key == INT64_C(0)) {
        return;
    }
    jvm::Ref<Entity> primaryEntity = nullptr;
    jvm::Ref<Entity> secondaryEntity = nullptr;
    if (layer == 0) {
        jvm::Ref<Wall> wall = removeWall(level, x, y);
        if (wall != nullptr) {
            primaryEntity = wall->primary;
            secondaryEntity = wall->secondary;
        }
        if (type->blockwalk != 0) {
            collision->unflagWall(angle, type->blockrange, y, shape, x);
        }
    } else if (layer == 1) {
        jvm::Ref<WallDecor> wallDecor = removeWallDecor(level, x, y);
        if (wallDecor != nullptr) {
            primaryEntity = wallDecor->primary;
            secondaryEntity = wallDecor->secondary;
        }
    } else if (layer == 2) {
        jvm::Ref<Scenery> scenery = removeScenery(level, x, y);
        if (scenery != nullptr) {
            primaryEntity = scenery->entity;
        }
        if (type->blockwalk != 0 && type->width + x < 104 && type->width + y < 104 && x + type->length < 104 && y + type->length < 104) {
            collision->unflagScenery(x, type->width, type->blockrange, angle, type->length, y);
        }
    } else if (layer == 3) {
        jvm::Ref<GroundDecor> groundDecor = removeGroundDecor(level, x, y);
        if (groundDecor != nullptr) {
            primaryEntity = groundDecor->entity;
        }
        if (type->blockwalk == 1) {
            collision->unflagGroundDecor(y, x);
        }
    }
    if (!GlRenderer::enabled || !type->castshadow) {
        return;
    }
    if (shape == 2) {
        if (jvm::instanceOf<Loc>(primaryEntity)) {
            (jvm::jcast<Loc>(primaryEntity))->resetShadow();
        } else {
            Loc::buildStaticShadow(type, 0, angle + 4, 0, shape, x, y, transformedLevel);
        }
        if (jvm::instanceOf<Loc>(secondaryEntity)) {
            (jvm::jcast<Loc>(secondaryEntity))->resetShadow();
        } else {
            Loc::buildStaticShadow(type, 0, (angle + 1) & 0x3, 0, shape, x, y, transformedLevel);
        }
    } else if (shape == 5) {
        if (jvm::instanceOf<Loc>(primaryEntity)) {
            (jvm::jcast<Loc>(primaryEntity))->resetShadow();
        } else {
            Loc::buildStaticShadow(type, WALL_DECO_ROT_SIZE_Y_DIR[angle] * 8, angle, WALL_DECO_ROT_SIZE_X_DIR[angle] * 8, 4, x, y, transformedLevel);
        }
    } else if (shape == 6) {
        if (jvm::instanceOf<Loc>(primaryEntity)) {
            (jvm::jcast<Loc>(primaryEntity))->resetShadow();
        } else {
            Loc::buildStaticShadow(type, WALL_OFFSET_Y[angle] * 8, angle + 4, WALL_OFFSET_X[angle] * 8, 4, x, y, transformedLevel);
        }
    } else if (shape == 7) {
        if (jvm::instanceOf<Loc>(primaryEntity)) {
            (jvm::jcast<Loc>(primaryEntity))->resetShadow();
        } else {
            Loc::buildStaticShadow(type, 0, ((angle + 2) & 0x3) + 4, 0, 4, x, y, transformedLevel);
        }
    } else if (shape == 8) {
        if (jvm::instanceOf<Loc>(primaryEntity)) {
            (jvm::jcast<Loc>(primaryEntity))->resetShadow();
        } else {
            Loc::buildStaticShadow(type, WALL_OFFSET_Y[angle] * 8, angle + 4, WALL_OFFSET_X[angle] * 8, 4, x, y, transformedLevel);
        }
        if (jvm::instanceOf<Loc>(secondaryEntity)) {
            (jvm::jcast<Loc>(secondaryEntity))->resetShadow();
        } else {
            Loc::buildStaticShadow(type, WALL_OFFSET_Y[angle] * 8, ((angle + 2) & 0x3) + 4, WALL_OFFSET_X[angle] * 8, 4, x, y, transformedLevel);
        }
    } else if (shape == 11) {
        if (jvm::instanceOf<Loc>(primaryEntity)) {
            (jvm::jcast<Loc>(primaryEntity))->resetShadow();
        } else {
            Loc::buildStaticShadow(type, 0, angle + 4, 0, 10, x, y, transformedLevel);
        }
    } else if (jvm::instanceOf<Loc>(primaryEntity)) {
        (jvm::jcast<Loc>(primaryEntity))->resetShadow();
    } else {
        Loc::buildStaticShadow(type, 0, angle, 0, shape, x, y, transformedLevel);
    }
}

void SceneGraph::bridgeTile(int x, int y) {
    jvm::Ref<Tile> groundTile = tiles[0][x][y];
    for (int level = 0; level < 3; level++) {
        jvm::Ref<Tile> tile = tiles[level][x][y] = tiles[level + 1][x][y];
        if (tile != nullptr) {
            tile->drawLevel--;
            for (int i = 0; i < tile->sceneryLen; i++) {
                jvm::Ref<Scenery> s = tile->scenery[i];
                if (((s->key >> 29) & INT64_C(3)) == INT64_C(2) && s->xMin == x && s->yMin == y) {
                    s->level--;
                }
            }
        }
    }
    if (tiles[0][x][y] == nullptr) {
        tiles[0][x][y] = jvm::jnew<Tile>(0, x, y);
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

void SceneGraph::setWallDecor(int level, int x, int y, int orientation, jvm::Ref<Entity> primary, jvm::Ref<Entity> secondary, int flags, int zFine, int xOffset, int yOffset, int64_t key) {
    if (primary == nullptr) {
        return;
    }
    jvm::Ref<WallDecor> wallDecor = jvm::jnew<WallDecor>();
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
            tiles[level0][x][y] = jvm::jnew<Tile>(level0, x, y);
        }
    }
    tiles[level][x][y]->wallDecor = wallDecor;
}

jvm::Ref<ObjStackEntity> SceneGraph::removeObjStack(int level, int x, int y) {
    jvm::Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<ObjStackEntity> entity = tile->objStack;
        tile->objStack = nullptr;
        return entity;
    }
}

// The water of the last underwater tile, if renderTile did not set it up (not in Java)
static bool skippedWater = false;
static int skippedWaterData = 0;

// Whether renderTile has anything to draw on a tile besides the ground (not in Java)
bool SceneGraph::hasEntities(jvm::Borrowed<Tile> tile) {
    return tile->sceneryLen > 0 || tile->wall != nullptr || tile->wallDecor != nullptr || tile->groundDecor != nullptr || tile->objStack != nullptr || tile->linkedTile != nullptr;
}

void SceneGraph::renderTile(jvm::Ref<Tile> startTile, bool checkInterior) {
    tileQueue->addTail(startTile);
    // SceneGraph::tiles owns every tile below, and nothing changes it while the scene is drawn
    jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > levelTiles;
    while (true) {
        jvm::Ref<Node> queued;
        jvm::Borrowed<Tile> tile;
        int tileX = 0;
        int tileY = 0;
        int drawLevel = 0;
        int level = 0;
        int i = 0;
        int bestIndex = 0;
        int flags = 0;
        int distY = 0;
        int distMax = 0;
        jvm::Borrowed<Tile> adjacentTile;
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
                                    jvm::Ref<Wall> var22;
                                    bool var24 = false;
                                    jvm::Ref<Scenery> var25;
                                    jvm::Borrowed<Tile> var32;
                                    while (true) {
                                        do {
                                            queued = tileQueue->removeHead();
                                            tile = jvm::Borrowed<Tile>(static_cast<Tile*>(queued.get()));  // the queue only holds tiles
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
                                                        WaterMaterialRenderer::setUnderwaterColor(var10);
                                                        FogManager::setFogColor(WaterMaterialRenderer::getWaterFogColor());
                                                    }
                                                    i = (jvm::iushr(var9, 24)) << 3;
                                                    if (i != lastUnderwaterFogRange) {
                                                        lastUnderwaterFogRange = i;
                                                        MaterialManager::setUnderwaterFogRange(i);
                                                    }
                                                    bestIndex = (surfaceTileHeights[0][tileX][tileY] + surfaceTileHeights[0][tileX + 1][tileY] + surfaceTileHeights[0][tileX][tileY + 1] + surfaceTileHeights[0][tileX + 1][tileY + 1]) >> 2;
                                                    MaterialManager::setMaterial(-bestIndex, 3);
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
                                            jvm::Ref<GroundDecor> groundDecor = tile->groundDecor;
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
                                        jvm::Ref<Wall> wall = tile->wall;
                                        jvm::Ref<WallDecor> wallDecor = tile->wallDecor;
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
                                            jvm::Ref<GroundDecor> groundDecor2 = tile->groundDecor;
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
                                            jvm::Ref<ObjStackEntity> objStack = tile->objStack;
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
                                                jvm::Borrowed<Scenery> candidate = sceneryBuffer[k];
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
                                            jvm::Ref<Scenery> selected = sceneryBuffer[bestIndex];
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
                                                    jvm::Borrowed<Tile> neighborTile = levelTiles[flags][distY];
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
        jvm::Ref<ObjStackEntity> objStack2 = tile->objStack;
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
            jvm::Ref<WallDecor> wallDecor2 = tile->wallDecor;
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
            jvm::Ref<Wall> wall2 = tile->wall;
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
        jvm::Borrowed<Tile> nextTile;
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

void SceneGraph::addLoc(int currentPlane, bool lowmem, int plane, bool highmem, jvm::Ref<CollisionMap> map, int locIndex, int locType, int x, int y, int orientation) {
    if (lowmem && !allLevelsAreVisible() && (renderFlags[0][x][y] & 0x2) == 0) {
        if (((renderFlags[plane][x][y] & 0x10) != 0) || (getRenderLevel(y, x, plane) != centralPlane)) {
            return;
        }
    }
    if (plane < firstVisibleLevel) {
        firstVisibleLevel = plane;
    }
    jvm::Ref<LocType> loc = LocTypeList::get(locIndex);
    if (GlRenderer::enabled && loc->render) {
        return;
    }
    int width = 0;
    int length = 0;
    if ((orientation == 1) || (orientation == 3)) {
        length = loc->width;
        width = loc->length;
    } else {
        width = loc->width;
        length = loc->length;
    }
    int west = 0;
    int east = 0;
    if (x + width <= 104) {
        west = x + (width >> 1);
        east = x + ((width + 1) >> 1);
    } else {
        east = x + 1;
        west = x;
    }
    int south = 0;
    int north = 0;
    if (length + y > 104) {
        south = y;
        north = y + 1;
    } else {
        south = (length >> 1) + y;
        north = y + ((length + 1) >> 1);
    }
    jvm::JArray<jvm::JArray<int> > currentHeightmap = tileHeights[currentPlane];
    int xFine = (width << 6) + (x << 7);
    int yFine = (length << 6) + (y << 7);
    int averageY = (currentHeightmap[west][north] + currentHeightmap[east][south] + currentHeightmap[west][south] + currentHeightmap[east][north]) >> 2;
    int diffAverageY = 0;
    jvm::JArray<jvm::JArray<int> > heightmap;
    if (GlRenderer::enabled && currentPlane != 0) {
        heightmap = tileHeights[0];
        diffAverageY = averageY - ((heightmap[east][north] + heightmap[east][south] + heightmap[west][south] + heightmap[west][north]) >> 2);
    }
    heightmap = nullptr;
    int64_t bitset = x | 0x40000000 | ((int64_t)y << 7) | ((int64_t)locType << 14) | ((int64_t)orientation << 20);
    if (highmem) {
        heightmap = surfaceTileHeights[0];
    } else if (currentPlane < 3) {
        heightmap = tileHeights[currentPlane + 1];
    }
    if ((loc->interactable == 0) || highmem) {
        bitset |= INT64_MIN;
    }
    if (loc->supportitems == 1) {
        bitset |= INT64_C(4194304);
    }
    if (loc->hasanimation) {
        bitset |= INT32_MIN;
    }
    if (loc->hasAreaSound()) {
        AreaSoundManager::add(y, loc, orientation, nullptr, x, plane, nullptr);
    }
    bool castsShadow = loc->castshadow & !highmem;
    bitset |= (int64_t)locIndex << 32;
    jvm::Ref<Entity> entity;
    jvm::Ref<LocEntity> locEntity;
    int walloff = 0;
    int64_t wallKey = 0;
    jvm::Ref<Entity> decorEntity;
    jvm::Ref<LocEntity> decorLocEntity;
    if (locType == LocType::GROUNDDECOR) {
        if (Preferences::showGroundDecorations || (loc->interactable != 0) || (loc->blockwalk == 1) || loc->forcedecor) {
            if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
                locEntity = loc->getStaticEntity(orientation, xFine, currentHeightmap, LocType::GROUNDDECOR, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
                if (GlRenderer::enabled && castsShadow) {
                    ShadowManager::addObjectShadow(locEntity->sprite, xFine, diffAverageY, yFine);
                }
                entity = locEntity->model;
            } else {
                entity = jvm::jnew<Loc>(locIndex, LocType::GROUNDDECOR, orientation, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
            }
            setGroundDecor(plane, x, y, averageY, entity, bitset, loc->clipped);
            if (loc->blockwalk == 1 && map != nullptr) {
                map->flagGroundDecor(x, y);
            }
        }
    } else if ((locType == LocType::CENTREPIECE_STRAIGHT) || (locType == LocType::CENTREPIECE_DIAGONAL)) {
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            locEntity = loc->getStaticEntity(locType == LocType::CENTREPIECE_DIAGONAL ? orientation + 4 : orientation, xFine, currentHeightmap, LocType::CENTREPIECE_STRAIGHT, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(locEntity->sprite, xFine, diffAverageY, yFine);
            }
            entity = locEntity->model;
        } else {
            entity = jvm::jnew<Loc>(locIndex, LocType::CENTREPIECE_STRAIGHT, locType == LocType::CENTREPIECE_DIAGONAL ? orientation + 4 : orientation, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        if (entity != nullptr) {
            bool added = addEntity(plane, x, y, averageY, width, length, entity, bitset);
            if (loc->active && added && lowmem) {
                int shadowSize = 15;
                if (jvm::instanceOf<Model>(entity)) {
                    shadowSize = (jvm::jcast<Model>(entity))->getLengthXZ() / 4;
                    if (shadowSize > 30) {
                        shadowSize = 30;
                    }
                }
                for (int sx = 0; sx <= width; sx++) {
                    for (int sy = 0; sy <= length; sy++) {
                        if (shadowmap[plane][x + sx][sy + y] < shadowSize) {
                            shadowmap[plane][x + sx][y + sy] = (int8_t)shadowSize;
                        }
                    }
                }
            }
        }
        if (loc->blockwalk != 0 && map != nullptr) {
            map->flagScenery(x, loc->blockrange, y, width, length);
        }
    } else if (locType >= LocType::ROOF_STRAIGHT) {
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            locEntity = loc->getStaticEntity(orientation, xFine, currentHeightmap, locType, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(locEntity->sprite, xFine, diffAverageY, yFine);
            }
            entity = locEntity->model;
        } else {
            entity = jvm::jnew<Loc>(locIndex, locType, orientation, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        addEntity(plane, x, y, averageY, 1, 1, entity, bitset);
        if (lowmem && locType <= LocType::ROOF_FLAT && locType != LocType::ROOF_DIAGONAL_WITH_ROOFEDGE && plane > 0) {
            occludeFlags[plane][x][y] |= 0x4;
        }
        if (loc->blockwalk != 0 && map != nullptr) {
            map->flagScenery(x, loc->blockrange, y, width, length);
        }
    } else if (locType == LocType::WALL_STRAIGHT) {
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            locEntity = loc->getStaticEntity(orientation, xFine, currentHeightmap, LocType::WALL_STRAIGHT, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(locEntity->sprite, xFine, diffAverageY, yFine);
            }
            entity = locEntity->model;
        } else {
            entity = jvm::jnew<Loc>(locIndex, LocType::WALL_STRAIGHT, orientation, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        setWall(plane, x, y, averageY, entity, nullptr, WALL_ROTATION_TYPE1[orientation], 0, bitset);
        if (lowmem) {
            if (orientation == 0) {
                if (loc->active) {
                    shadowmap[plane][x][y] = (int8_t)50;
                    shadowmap[plane][x][y + 1] = (int8_t)50;
                }
                if (loc->occlude) {
                    occludeFlags[plane][x][y] |= 0x1;
                }
            } else if (orientation == 1) {
                if (loc->active) {
                    shadowmap[plane][x][y + 1] = (int8_t)50;
                    shadowmap[plane][x + 1][y + 1] = (int8_t)50;
                }
                if (loc->occlude) {
                    occludeFlags[plane][x][y + 1] |= 0x2;
                }
            } else if (orientation == 2) {
                if (loc->active) {
                    shadowmap[plane][x + 1][y] = (int8_t)50;
                    shadowmap[plane][x + 1][y + 1] = (int8_t)50;
                }
                if (loc->occlude) {
                    occludeFlags[plane][x + 1][y] |= 0x1;
                }
            } else if (orientation == 3) {
                if (loc->active) {
                    shadowmap[plane][x][y] = (int8_t)50;
                    shadowmap[plane][x + 1][y] = (int8_t)50;
                }
                if (loc->occlude) {
                    occludeFlags[plane][x][y] |= 0x2;
                }
            }
        }
        if (loc->blockwalk != 0 && map != nullptr) {
            map->flagWall(orientation, locType, loc->blockrange, y, x);
        }
        if (loc->walloff != 16) {
            setWallDecoration(plane, x, y, loc->walloff);
        }
    } else if (locType == LocType::WALL_DIAGONALCORNER) {
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            locEntity = loc->getStaticEntity(orientation, xFine, currentHeightmap, LocType::WALL_DIAGONALCORNER, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(locEntity->sprite, xFine, diffAverageY, yFine);
            }
            entity = locEntity->model;
        } else {
            entity = jvm::jnew<Loc>(locIndex, LocType::WALL_DIAGONALCORNER, orientation, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        setWall(plane, x, y, averageY, entity, nullptr, LoginManager::WALL_ROTATION_FLAGS[orientation], 0, bitset);
        if (loc->active && lowmem) {
            if (orientation == 0) {
                shadowmap[plane][x][y + 1] = (int8_t)50;
            } else if (orientation == 1) {
                shadowmap[plane][x + 1][y + 1] = (int8_t)50;
            } else if (orientation == 2) {
                shadowmap[plane][x + 1][y] = (int8_t)50;
            } else if (orientation == 3) {
                shadowmap[plane][x][y] = (int8_t)50;
            }
        }
        if (loc->blockwalk != 0 && map != nullptr) {
            map->flagWall(orientation, locType, loc->blockrange, y, x);
        }
    } else if (locType == LocType::WALL_L) {
        walloff = (orientation + 1) & 0x3;
        jvm::Ref<Entity> secondaryWallEntity;
        jvm::Ref<Entity> primaryWallEntity;
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            jvm::Ref<LocEntity> wallLocEntity = loc->getStaticEntity(orientation + 4, xFine, currentHeightmap, LocType::WALL_L, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(wallLocEntity->sprite, xFine, diffAverageY, yFine);
            }
            primaryWallEntity = wallLocEntity->model;
            wallLocEntity = loc->getStaticEntity(walloff, xFine, currentHeightmap, LocType::WALL_L, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(wallLocEntity->sprite, xFine, diffAverageY, yFine);
            }
            secondaryWallEntity = wallLocEntity->model;
        } else {
            primaryWallEntity = jvm::jnew<Loc>(locIndex, LocType::WALL_L, orientation + 4, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
            secondaryWallEntity = jvm::jnew<Loc>(locIndex, LocType::WALL_L, walloff, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        setWall(plane, x, y, averageY, primaryWallEntity, secondaryWallEntity, WALL_ROTATION_TYPE1[orientation], WALL_ROTATION_TYPE1[walloff], bitset);
        if (loc->occlude && lowmem) {
            if (orientation == 0) {
                occludeFlags[plane][x][y] |= 0x1;
                occludeFlags[plane][x][y + 1] |= 0x2;
            } else if (orientation == 1) {
                occludeFlags[plane][x][y + 1] |= 0x2;
                occludeFlags[plane][x + 1][y] |= 0x1;
            } else if (orientation == 2) {
                occludeFlags[plane][x + 1][y] |= 0x1;
                occludeFlags[plane][x][y] |= 0x2;
            } else if (orientation == 3) {
                occludeFlags[plane][x][y] |= 0x2;
                occludeFlags[plane][x][y] |= 0x1;
            }
        }
        if (loc->blockwalk != 0 && map != nullptr) {
            map->flagWall(orientation, locType, loc->blockrange, y, x);
        }
        if (loc->walloff != 16) {
            setWallDecoration(plane, x, y, loc->walloff);
        }
    } else if (locType == LocType::WALL_SQUARECORNER) {
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            locEntity = loc->getStaticEntity(orientation, xFine, currentHeightmap, LocType::WALL_SQUARECORNER, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(locEntity->sprite, xFine, diffAverageY, yFine);
            }
            entity = locEntity->model;
        } else {
            entity = jvm::jnew<Loc>(locIndex, LocType::WALL_SQUARECORNER, orientation, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        setWall(plane, x, y, averageY, entity, nullptr, LoginManager::WALL_ROTATION_FLAGS[orientation], 0, bitset);
        if (loc->active && lowmem) {
            if (orientation == 0) {
                shadowmap[plane][x][y + 1] = (int8_t)50;
            } else if (orientation == 1) {
                shadowmap[plane][x + 1][y + 1] = (int8_t)50;
            } else if (orientation == 2) {
                shadowmap[plane][x + 1][y] = (int8_t)50;
            } else if (orientation == 3) {
                shadowmap[plane][x][y] = (int8_t)50;
            }
        }
        if (loc->blockwalk != 0 && map != nullptr) {
            map->flagWall(orientation, locType, loc->blockrange, y, x);
        }
    } else if (locType == LocType::WALL_DIAGONAL) {
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            locEntity = loc->getStaticEntity(orientation, xFine, currentHeightmap, locType, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(locEntity->sprite, xFine, diffAverageY, yFine);
            }
            entity = locEntity->model;
        } else {
            entity = jvm::jnew<Loc>(locIndex, locType, orientation, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        addEntity(plane, x, y, averageY, 1, 1, entity, bitset);
        if (loc->blockwalk != 0 && map != nullptr) {
            map->flagScenery(x, loc->blockrange, y, width, length);
        }
        if (loc->walloff != 16) {
            setWallDecoration(plane, x, y, loc->walloff);
        }
    } else if (locType == LocType::WALLDECOR_STRAIGHT_XOFFSET) {
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            locEntity = loc->getStaticEntity(orientation, xFine, currentHeightmap, 4, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(locEntity->sprite, xFine, diffAverageY, yFine);
            }
            entity = locEntity->model;
        } else {
            entity = jvm::jnew<Loc>(locIndex, 4, orientation, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        setWallDecor(plane, x, y, averageY, entity, nullptr, WALL_ROTATION_TYPE1[orientation], 0, 0, 0, bitset);
    } else if (locType == LocType::WALLDECOR_STRAIGHT_YOFFSET) {
        walloff = 16;
        wallKey = getWallKey(plane, x, y);
        if (wallKey != INT64_C(0)) {
            walloff = LocTypeList::get(2147483647 & (int)(jvm::lushr(wallKey, 32)))->walloff;
        }
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            decorLocEntity = loc->getStaticEntity(orientation, xFine, currentHeightmap, 4, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(decorLocEntity->sprite, xFine - WALL_DECO_ROT_SIZE_X_DIR[orientation] * 8, diffAverageY, yFine - WALL_DECO_ROT_SIZE_Y_DIR[orientation] * 8);
            }
            decorEntity = decorLocEntity->model;
        } else {
            decorEntity = jvm::jnew<Loc>(locIndex, 4, orientation, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        setWallDecor(plane, x, y, averageY, decorEntity, nullptr, WALL_ROTATION_TYPE1[orientation], 0, walloff * WALL_DECO_ROT_SIZE_X_DIR[orientation], WALL_DECO_ROT_SIZE_Y_DIR[orientation] * walloff, bitset);
    } else if (locType == LocType::WALLDECOR_DIAGONAL_XOFFSET) {
        walloff = 8;
        wallKey = getWallKey(plane, x, y);
        if (wallKey != INT64_C(0)) {
            walloff = LocTypeList::get(2147483647 & (int)(jvm::lushr(wallKey, 32)))->walloff / 2;
        }
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            decorLocEntity = loc->getStaticEntity(orientation + 4, xFine, currentHeightmap, 4, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(decorLocEntity->sprite, xFine - WALL_OFFSET_X[orientation] * 8, diffAverageY, yFine - WALL_OFFSET_Y[orientation] * 8);
            }
            decorEntity = decorLocEntity->model;
        } else {
            decorEntity = jvm::jnew<Loc>(locIndex, 4, orientation + 4, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        setWallDecor(plane, x, y, averageY, decorEntity, nullptr, 256, orientation, walloff * WALL_OFFSET_X[orientation], walloff * WALL_OFFSET_Y[orientation], bitset);
    } else if (locType == LocType::WALLDECOR_DIAGONAL_YOFFSET) {
        int oppositeOrientation = (orientation + 2) & 0x3;
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            jvm::Ref<LocEntity> oppositeLocEntity = loc->getStaticEntity(oppositeOrientation + 4, xFine, currentHeightmap, 4, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(oppositeLocEntity->sprite, xFine, diffAverageY, yFine);
            }
            entity = oppositeLocEntity->model;
        } else {
            entity = jvm::jnew<Loc>(locIndex, 4, oppositeOrientation + 4, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        setWallDecor(plane, x, y, averageY, entity, nullptr, 256, oppositeOrientation, 0, 0, bitset);
    } else if (locType == LocType::WALLDECOR_DIAGONAL_BOTH) {
        walloff = 8;
        wallKey = getWallKey(plane, x, y);
        if (wallKey != INT64_C(0)) {
            walloff = LocTypeList::get(2147483647 & (int)(jvm::lushr(wallKey, 32)))->walloff / 2;
        }
        int oppositeOrientation2 = (orientation + 2) & 0x3;
        jvm::Ref<Entity> secondaryDecorEntity;
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            int yOff = WALL_OFFSET_Y[orientation] * 8;
            int xOff = WALL_OFFSET_X[orientation] * 8;
            jvm::Ref<LocEntity> bothLocEntity = loc->getStaticEntity(orientation + 4, xFine, currentHeightmap, 4, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(bothLocEntity->sprite, xFine - xOff, diffAverageY, yFine - yOff);
            }
            decorEntity = bothLocEntity->model;
            bothLocEntity = loc->getStaticEntity(oppositeOrientation2 + 4, xFine, currentHeightmap, 4, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(bothLocEntity->sprite, xFine - xOff, diffAverageY, yFine - yOff);
            }
            secondaryDecorEntity = bothLocEntity->model;
        } else {
            decorEntity = jvm::jnew<Loc>(locIndex, 4, orientation + 4, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
            secondaryDecorEntity = jvm::jnew<Loc>(locIndex, 4, oppositeOrientation2 + 4, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        setWallDecor(plane, x, y, averageY, decorEntity, secondaryDecorEntity, 256, orientation, walloff * WALL_OFFSET_X[orientation], WALL_OFFSET_Y[orientation] * walloff, bitset);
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

void SceneGraph::readLocs(int baseX, bool highmem, jvm::JArray<int8_t> src, int baseY, jvm::JArray<jvm::Ref<CollisionMap> > maps) {
    jvm::Ref<Buffer> b = jvm::jnew<Buffer>(src);
    int locIndex = -1;
    while (true) {
        int locOffset = b->gVarSmart();
        if (locOffset == 0) {
            return;
        }
        locIndex += locOffset;
        int position = 0;
        while (true) {
            int posOffset = b->gsmarts();
            if (posOffset == 0) {
                break;
            }
            position += posOffset - 1;
            int y = position & 0x3F;
            int x = (position >> 6) & 0x3F;
            int plane = position >> 12;
            int flags = b->g1();
            int type = flags >> 2;
            int orientation = flags & 0x3;
            int tileX = x + baseX;
            int tileY = y + baseY;
            if (tileX > 0 && tileY > 0 && tileX < 103 && tileY < 103) {
                jvm::Ref<CollisionMap> map = nullptr;
                if (!highmem) {
                    int markingPlane = plane;
                    if ((renderFlags[1][tileX][tileY] & 0x2) == 2) {
                        markingPlane--;
                    }
                    if (markingPlane >= 0) {
                        map = maps[markingPlane];
                    }
                }
                addLoc(plane, !highmem, plane, highmem, map, locIndex, type, tileX, tileY, orientation);
            }
        }
    }
}

void SceneGraph::mergeGroundDecorNormals(jvm::Ref<Entity> entity, int level, int x, int y) {
    jvm::Ref<Tile> neighbor;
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

void SceneGraph::setPlainTile(int camX, int camZ, int camY, int pitch, int yaw, jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > occlusionData, jvm::JArray<int> roofMaxHeight, jvm::JArray<int> roofMinX, jvm::JArray<int> roofMaxX, jvm::JArray<int> roofMaxZ, jvm::JArray<int> roofMinZ, int occlusionLevel, int8_t occlusionFlag, int entityMinX, int entityMinY) {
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
            MaterialManager::renderingUnderwater = false;
            MaterialManager::setMaterial(0, 0);
            FogManager::setFogColor(nullptr);
            if (skippedWater) {  // leave the colour and range Java would, for water drawn above
                WaterMaterialRenderer::setUnderwaterColor(skippedWaterData & 0xFFFFFF);
                MaterialManager::setUnderwaterFogRange((jvm::iushr(skippedWaterData, 24)) << 3);
                skippedWater = false;
            }
            LightingManager::resetActiveLights();
        }
        setUnderwater(false);
    }
    setShapedTile(camX, camZ, camY, occlusionData, occlusionLevel, occlusionFlag, entityMinX, entityMinY);
}

void SceneGraph::setShapedTile(int camX, int camZ, int camY, jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > occlusionData, int occlusionLevel, int8_t occlusionFlag, int entityMinX, int entityMinY) {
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
        jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > levelTiles = tiles[lvl];
        for (x = LightingManager::visibleMinX; x < LightingManager::visibleMaxX; x++) {
            const jvm::JArray<jvm::Ref<Tile> >& column = levelTiles[x];
            for (y = LightingManager::visibleMinY; y < LightingManager::visibleMaxY; y++) {
                jvm::Borrowed<Tile> tile = column[y];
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
                                jvm::Ref<Wall> wall = tile->wall;
                                wall->primary->updateModel(0, lvl, wall->zFine, wall->xFine, wall->yFine);
                                if (wall->secondary != nullptr) {
                                    wall->secondary->updateModel(0, lvl, wall->zFine, wall->xFine, wall->yFine);
                                }
                            }
                            if (tile->wallDecor != nullptr) {
                                jvm::Ref<WallDecor> wallDecor = tile->wallDecor;
                                wallDecor->primary->updateModel(wallDecor->zFine, lvl, wallDecor->orientation, wallDecor->xFine, wallDecor->yFine);
                                if (wallDecor->secondary != nullptr) {
                                    wallDecor->secondary->updateModel(wallDecor->zFine, lvl, wallDecor->orientation, wallDecor->xFine, wallDecor->yFine);
                                }
                            }
                            if (tile->groundDecor != nullptr) {
                                jvm::Ref<GroundDecor> groundDecor = tile->groundDecor;
                                groundDecor->entity->updateModel(0, lvl, groundDecor->zFine, groundDecor->xFine, groundDecor->yFine);
                            }
                            if (tile->scenery != nullptr) {
                                for (farX = 0; farX < tile->sceneryLen; farX++) {
                                    jvm::Ref<Scenery> s = tile->scenery[farX];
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
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glPushMatrix();
        gl->glTranslatef((float)(-camX), (float)(-camZ), (float)(-camY));
        if (isUnderwater) {
            UnderwaterMaterialRenderer::applyFogFade();
            MaterialManager::setMaterial(-1, 3);
            MaterialManager::renderingUnderwater = true;
            UnderwaterMaterialRenderer::enableSecondaryTexCoordArray();
            lastUnderwaterColor = -1;
            lastUnderwaterFogRange = -1;
            for (x = 0; x < underwaterHdTiles[0].length(); x++) {
                jvm::Ref<GlTile> hdTile = underwaterHdTiles[0][x];
                float depth = 251.5f - (hdTile->blend ? 1.0f : 0.5f);
                if (hdTile->underwaterColor != lastUnderwaterColor) {
                    lastUnderwaterColor = hdTile->underwaterColor;
                    WaterMaterialRenderer::setUnderwaterColor(hdTile->underwaterColor);
                    FogManager::setFogColor(WaterMaterialRenderer::getWaterFogColor());
                }
                hdTile->renderTiles(tiles, depth, false);
            }
            UnderwaterMaterialRenderer::disableSecondaryTexCoordArray();
        } else {
            x = startLevel;
            while (true) {
                if (x >= levels) {
                    LightingManager::renderLightMeshes(cameraTileX, cameraTileY, tiles);
                    break;
                }
                for (y = 0; y < underwaterHdTiles[x].length(); y++) {
                    jvm::Ref<GlTile> hdTile = underwaterHdTiles[x][y];
                    float depth = 201.5f - (float)x * 50.0f - (hdTile->blend ? 1.0f : 0.5f);
                    if (hdTile->texture != -1 && Rasteriser::textureProvider->getMaterialType(hdTile->texture) == MaterialManager::WATER && Preferences::highWaterDetail) {
                        WaterMaterialRenderer::setUnderwaterColor(hdTile->underwaterColor);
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
        gl->glPopMatrix();
    }
    int nearY = 0;
    int farY = 0;
    jvm::Borrowed<Tile> tile;
    int lvl = 0;
    jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > levelTiles;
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
                tiles[level][x][y] = jvm::jnew<Tile>(level, x, y);
            }
        }
    }
}

void SceneGraph::setObjStack(int level, int x, int y, int zFine, jvm::Ref<Entity> primary, int64_t key, jvm::Ref<Entity> secondary, jvm::Ref<Entity> tertiary) {
    jvm::Ref<ObjStackEntity> entity = jvm::jnew<ObjStackEntity>();
    entity->primary = primary;
    entity->xFine = x * 128 + 64;
    entity->yFine = y * 128 + 64;
    entity->zFine = zFine;
    entity->key = key;
    entity->secondary = secondary;
    entity->tertiary = tertiary;
    int maxSupportHeight = 0;
    jvm::Ref<Tile> tile = tiles[level][x][y];
    if (tile != nullptr) {
        for (int i = 0; i < tile->sceneryLen; i++) {
            jvm::Ref<Scenery> scenery = tile->scenery[i];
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
        tiles[level][x][y] = jvm::jnew<Tile>(level, x, y);
    }
    tiles[level][x][y]->objStack = entity;
}

void SceneGraph::mergeEntityNormals(jvm::Ref<Entity> entity, int level, int x, int y, int xSize, int ySize) {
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
                            jvm::Ref<Tile> tile = tiles[lvl][tx][ty];
                            if (tile != nullptr) {
                                int heightDelta = (tileHeights[lvl][tx][ty] + tileHeights[lvl][tx + 1][ty] + tileHeights[lvl][tx][ty + 1] + tileHeights[lvl][tx + 1][ty + 1]) / 4 - (tileHeights[level][x][y] + tileHeights[level][x + 1][y] + tileHeights[level][x][y + 1] + tileHeights[level][x + 1][y + 1]) / 4;
                                jvm::Ref<Wall> wall = tile->wall;
                                if (wall != nullptr) {
                                    if (wall->primary->canMerge()) {
                                        entity->mergeNormals(wall->primary, (tx - x) * 128 + (1 - xSize) * 64, heightDelta, (ty - y) * 128 + (1 - ySize) * 64, sameLevel);
                                    }
                                    if (wall->secondary != nullptr && wall->secondary->canMerge()) {
                                        entity->mergeNormals(wall->secondary, (tx - x) * 128 + (1 - xSize) * 64, heightDelta, (ty - y) * 128 + (1 - ySize) * 64, sameLevel);
                                    }
                                }
                                for (int i = 0; i < tile->sceneryLen; i++) {
                                    jvm::Ref<Scenery> s = tile->scenery[i];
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
    jvm::Ref<Tile> tile = tiles[level][x][y];
    if (tile == nullptr) {
        return;
    }
    jvm::Ref<WallDecor> wallDecor = tile->wallDecor;
    if (wallDecor != nullptr) {
        wallDecor->xOffset = wallDecor->xOffset * walloff / 16;
        wallDecor->yOffset = wallDecor->yOffset * walloff / 16;
    }
}

void SceneGraph::buildGlLighting(jvm::JArray<jvm::JArray<float> > normalsX, jvm::JArray<jvm::JArray<int8_t> > overlays, jvm::JArray<jvm::JArray<int8_t> > rotations, jvm::JArray<jvm::Ref<Light> > lights, int level, int lightCount, jvm::JArray<jvm::JArray<float> > normalsZ, jvm::JArray<jvm::JArray<int8_t> > shapes, jvm::JArray<jvm::JArray<int8_t> > underlays, jvm::JArray<jvm::JArray<int> > heights, jvm::JArray<jvm::JArray<float> > normalsY) {
    for (int i = 0; i < lightCount; i++) {
        jvm::Ref<Light> light = lights[i];
        if (light->level == level) {
            int spanOffset = 0;
            jvm::Ref<LightMesh> lightMesh = jvm::jnew<LightMesh>();
            int minX = (light->x >> 7) - light->radius;
            int minY = (light->y >> 7) - light->radius;
            if (minY < 0) {
                spanOffset = -minY;
                minY = 0;
            }
            int maxY = light->radius + (light->y >> 7);
            if (maxY > 103) {
                maxY = 103;
            }
            int y = 0;
            int16_t span = 0;
            int startX = 0;
            int endX = 0;
            int x = 0;
            int overlayId = 0;
            bool rightOpen = false;
            int adjEnd = 0;
            for (y = minY; y <= maxY; y++) {
                span = light->spanProfile[spanOffset];
                startX = minX + (span >> 8);
                endX = startX + (span & 0xFF) - 1;
                if (endX > 103) {
                    endX = 103;
                }
                if (startX < 0) {
                    startX = 0;
                }
                for (x = startX; x <= endX; x++) {
                    int underlayId = overlays[x][y] & 0xFF;
                    overlayId = underlays[x][y] & 0xFF;
                    bool hasOverlay = false;
                    jvm::Ref<FloType> floType;
                    jvm::JArray<int> underlayVerts;
                    jvm::JArray<int> overlayVerts;
                    if (underlayId == 0) {
                        if (overlayId == 0) {
                            continue;
                        }
                        floType = FloTypeList::get(overlayId - 1);
                        if (floType->baseColor == -1) {
                            continue;
                        }
                        if (shapes[x][y] != 0) {
                            underlayVerts = UNDERLAY_SHAPE_VERTICES[shapes[x][y]];
                            lightMesh->indexCapacity += ((underlayVerts.length() >> 1) - 2) * 3;
                            lightMesh->vertexCapacity += underlayVerts.length() >> 1;
                            continue;
                        }
                    } else if (overlayId != 0) {
                        floType = FloTypeList::get(overlayId - 1);
                        int8_t shape = 0;
                        if (floType->baseColor == -1) {
                            shape = shapes[x][y];
                            if (shape != 0) {
                                overlayVerts = OVERLAY_SHAPE_VERTICES[shape];
                                lightMesh->indexCapacity += ((overlayVerts.length() >> 1) - 2) * 3;
                                lightMesh->vertexCapacity += overlayVerts.length() >> 1;
                            }
                            continue;
                        }
                        shape = shapes[x][y];
                        if (shape != 0) {
                            hasOverlay = true;
                        }
                    }
                    jvm::Ref<Scenery> scenery = getScenery(level, x, y);
                    if (scenery != nullptr) {
                        int locShape = (int)(scenery->key >> 14) & 0x3F;
                        if (locShape == 9) {
                            overlayVerts = nullptr;
                            int orientation = (int)(scenery->key >> 20) & 0x3;
                            bool leftOpen = false;
                            int16_t adjSpan = 0;
                            int adjStart = 0;
                            if ((orientation & 0x1) == 0) {
                                rightOpen = endX >= x + 1;
                                leftOpen = x - 1 >= startX;
                                if (!leftOpen && y + 1 <= maxY) {
                                    adjSpan = light->spanProfile[spanOffset + 1];
                                    adjStart = minX + (adjSpan >> 8);
                                    adjEnd = adjStart + (adjSpan & 0xFF);
                                    leftOpen = adjStart < x && x < adjEnd;
                                }
                                if (!rightOpen && y - 1 >= minY) {
                                    adjSpan = light->spanProfile[spanOffset - 1];
                                    adjStart = minX + (adjSpan >> 8);
                                    adjEnd = adjStart + (adjSpan & 0xFF);
                                    rightOpen = x > adjStart && x < adjEnd;
                                }
                                if (leftOpen && rightOpen) {
                                    overlayVerts = UNDERLAY_SHAPE_VERTICES[0];
                                } else if (leftOpen) {
                                    overlayVerts = UNDERLAY_SHAPE_VERTICES[1];
                                } else if (rightOpen) {
                                    overlayVerts = UNDERLAY_SHAPE_VERTICES[1];
                                }
                            } else {
                                leftOpen = startX <= x - 1;
                                rightOpen = x + 1 <= endX;
                                if (!leftOpen && y - 1 >= minY) {
                                    adjSpan = light->spanProfile[spanOffset - 1];
                                    adjStart = (adjSpan >> 8) + minX;
                                    adjEnd = adjStart + (adjSpan & 0xFF);
                                    leftOpen = adjStart < x && x < adjEnd;
                                }
                                if (!rightOpen && y + 1 <= maxY) {
                                    adjSpan = light->spanProfile[spanOffset + 1];
                                    adjStart = (adjSpan >> 8) + minX;
                                    adjEnd = adjStart + (adjSpan & 0xFF);
                                    rightOpen = adjStart < x && adjEnd > x;
                                }
                                if (leftOpen && rightOpen) {
                                    overlayVerts = UNDERLAY_SHAPE_VERTICES[0];
                                } else if (leftOpen) {
                                    overlayVerts = UNDERLAY_SHAPE_VERTICES[1];
                                } else if (rightOpen) {
                                    overlayVerts = UNDERLAY_SHAPE_VERTICES[1];
                                }
                            }
                            if (overlayVerts != nullptr) {
                                lightMesh->indexCapacity += (overlayVerts.length() >> 1) * 3 - 6;
                                lightMesh->vertexCapacity += overlayVerts.length() >> 1;
                            }
                            continue;
                        }
                    }
                    if (hasOverlay) {
                        overlayVerts = OVERLAY_SHAPE_VERTICES[shapes[x][y]];
                        underlayVerts = UNDERLAY_SHAPE_VERTICES[shapes[x][y]];
                        lightMesh->indexCapacity += ((underlayVerts.length() >> 1) - 2) * 3;
                        lightMesh->indexCapacity += ((overlayVerts.length() >> 1) - 2) * 3;
                        lightMesh->vertexCapacity += underlayVerts.length() >> 1;
                        lightMesh->vertexCapacity += overlayVerts.length() >> 1;
                    } else {
                        underlayVerts = UNDERLAY_SHAPE_VERTICES[0];
                        lightMesh->indexCapacity += ((underlayVerts.length() >> 1) - 2) * 3;
                        lightMesh->vertexCapacity += underlayVerts.length() >> 1;
                    }
                }
                spanOffset++;
            }
            spanOffset = 0;
            lightMesh->allocate();
            if ((light->y >> 7) - light->radius < 0) {
                spanOffset = light->radius - (light->y >> 7);
            }
            for (y = minY; y <= maxY; y++) {
                span = light->spanProfile[spanOffset];
                startX = (span >> 8) + minX;
                endX = (span & 0xFF) + startX - 1;
                if (endX > 103) {
                    endX = 103;
                }
                if (startX < 0) {
                    startX = 0;
                }
                for (x = startX; x <= endX; x++) {
                    int underlayId2 = underlays[x][y] & 0xFF;
                    overlayId = overlays[x][y] & 0xFF;
                    int8_t rotation = rotations[x][y];
                    bool hasOverlay2 = false;
                    jvm::Ref<FloType> floType2;
                    if (overlayId == 0) {
                        if (underlayId2 == 0) {
                            continue;
                        }
                        floType2 = FloTypeList::get(underlayId2 - 1);
                        if (floType2->baseColor == -1) {
                            continue;
                        }
                        if (shapes[x][y] != 0) {
                            applyLightToTile(normalsX, heights, x, normalsZ, y, UNDERLAY_SHAPE_VERTICES[shapes[x][y]], lightMesh, light, normalsY, (int)rotations[x][y]);
                            continue;
                        }
                    } else if (underlayId2 != 0) {
                        floType2 = FloTypeList::get(underlayId2 - 1);
                        if (floType2->baseColor == -1) {
                            applyLightToTile(normalsX, heights, x, normalsZ, y, OVERLAY_SHAPE_VERTICES[shapes[x][y]], lightMesh, light, normalsY, (int)rotations[x][y]);
                            continue;
                        }
                        int8_t shape2 = shapes[x][y];
                        if (shape2 != 0) {
                            hasOverlay2 = true;
                        }
                    }
                    jvm::Ref<Scenery> scenery2 = getScenery(level, x, y);
                    if (scenery2 != nullptr) {
                        int locShape2 = (int)(scenery2->key >> 14) & 0x3F;
                        if (locShape2 == 9) {
                            jvm::JArray<int> shapeVerts = nullptr;
                            int orientation2 = (int)(scenery2->key >> 20) & 0x3;
                            int adjEnd2 = 0;
                            bool rightOpen2 = false;
                            int16_t adjSpan2 = 0;
                            if ((orientation2 & 0x1) == 0) {
                                rightOpen = x - 1 >= startX;
                                rightOpen2 = endX >= x + 1;
                                if (!rightOpen && maxY >= y + 1) {
                                    adjSpan2 = light->spanProfile[spanOffset + 1];
                                    adjEnd = (adjSpan2 >> 8) + minX;
                                    adjEnd2 = (adjSpan2 & 0xFF) + adjEnd;
                                    rightOpen = x > adjEnd && adjEnd2 > x;
                                }
                                if (!rightOpen2 && y - 1 >= minY) {
                                    adjSpan2 = light->spanProfile[spanOffset - 1];
                                    adjEnd = minX + (adjSpan2 >> 8);
                                    adjEnd2 = (adjSpan2 & 0xFF) + adjEnd;
                                    rightOpen2 = adjEnd < x && adjEnd2 > x;
                                }
                                if (rightOpen && rightOpen2) {
                                    shapeVerts = UNDERLAY_SHAPE_VERTICES[0];
                                } else if (rightOpen) {
                                    shapeVerts = UNDERLAY_SHAPE_VERTICES[1];
                                    rotation = (int8_t)1;
                                } else if (rightOpen2) {
                                    shapeVerts = UNDERLAY_SHAPE_VERTICES[1];
                                    rotation = (int8_t)3;
                                }
                            } else {
                                rightOpen = x - 1 >= startX;
                                rightOpen2 = endX >= x + 1;
                                if (!rightOpen && minY <= y - 1) {
                                    adjSpan2 = light->spanProfile[spanOffset - 1];
                                    adjEnd = minX + (adjSpan2 >> 8);
                                    adjEnd2 = (adjSpan2 & 0xFF) + adjEnd;
                                    rightOpen = x > adjEnd && adjEnd2 > x;
                                }
                                if (!rightOpen2 && maxY >= y + 1) {
                                    adjSpan2 = light->spanProfile[spanOffset + 1];
                                    adjEnd = minX + (adjSpan2 >> 8);
                                    adjEnd2 = (adjSpan2 & 0xFF) + adjEnd;
                                    rightOpen2 = x > adjEnd && adjEnd2 > x;
                                }
                                if (rightOpen && rightOpen2) {
                                    shapeVerts = UNDERLAY_SHAPE_VERTICES[0];
                                } else if (rightOpen) {
                                    rotation = (int8_t)0;
                                    shapeVerts = UNDERLAY_SHAPE_VERTICES[1];
                                } else if (rightOpen2) {
                                    shapeVerts = UNDERLAY_SHAPE_VERTICES[1];
                                    rotation = (int8_t)2;
                                }
                            }
                            if (shapeVerts != nullptr) {
                                applyLightToTile(normalsX, heights, x, normalsZ, y, shapeVerts, lightMesh, light, normalsY, (int)rotation);
                            }
                            continue;
                        }
                    }
                    if (hasOverlay2) {
                        applyLightToTile(normalsX, heights, x, normalsZ, y, OVERLAY_SHAPE_VERTICES[shapes[x][y]], lightMesh, light, normalsY, (int)rotations[x][y]);
                        applyLightToTile(normalsX, heights, x, normalsZ, y, UNDERLAY_SHAPE_VERTICES[shapes[x][y]], lightMesh, light, normalsY, (int)rotations[x][y]);
                    } else {
                        applyLightToTile(normalsX, heights, x, normalsZ, y, UNDERLAY_SHAPE_VERTICES[0], lightMesh, light, normalsY, (int)rotation);
                    }
                }
                spanOffset++;
            }
            if (lightMesh->vertexCount > 0 && lightMesh->indexCount > 0) {
                lightMesh->upload();
                light->mesh = lightMesh;
            }
        }
    }
}

jvm::JArray<jvm::Ref<GlTile> > SceneGraph::buildGlPlainTiles(jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > renderFlags3D, jvm::JArray<jvm::JArray<int8_t> > overlayShapes, jvm::JArray<jvm::JArray<int8_t> > underlays, jvm::JArray<jvm::JArray<int> > tileColors, jvm::JArray<jvm::JArray<float> > normalsX, jvm::JArray<jvm::JArray<int> > waterColors, jvm::JArray<jvm::JArray<int8_t> > overlays, jvm::JArray<jvm::JArray<int8_t> > shapes, jvm::JArray<jvm::JArray<float> > normalsY, int level, jvm::JArray<jvm::JArray<float> > normalsZ, jvm::JArray<jvm::JArray<int> > colorsNE, jvm::JArray<jvm::JArray<int> > colorsSE, jvm::JArray<jvm::JArray<int> > waterTileColors) {
    jvm::JArray<jvm::JArray<int> > textureKeys = jvm::newArray2D<int>(105, 105);
    int tx = 0;
    for (int x = 1; x <= 103; x++) {
        for (tx = 1; tx <= 103; tx++) {
            int8_t underlayId = underlays[x][tx];
            if (underlayId == 0) {
                underlayId = underlays[x - 1][tx];
            }
            if (underlayId == 0) {
                underlayId = underlays[x][tx - 1];
            }
            if (underlayId == 0) {
                underlayId = underlays[x - 1][tx - 1];
            }
            if (underlayId != 0) {
                jvm::Ref<FluType> fluType = FluTypeList::get((underlayId & 0xFF) - 1);
                textureKeys[x][tx] = ((fluType->texture + 1) << 16) + fluType->textureScale;
            }
        }
    }
    jvm::Ref<HashTable> tileTable = jvm::jnew<HashTable>(128);
    int renderLevel = 0;
    int waterColor = 0;
    int texKeyNE = 0;
    int ty = 0;
    for (tx = 1; tx <= 102; tx++) {
        for (ty = 1; ty <= 102; ty++) {
            if (underlays[tx][ty] != 0) {
                jvm::JArray<int> shapeVerts;
                if (overlays[tx][ty] == 0) {
                    shapeVerts = UNDERLAY_SHAPE_VERTICES[0];
                } else {
                    shapeVerts = OVERLAY_SHAPE_VERTICES[overlayShapes[tx][ty]];
                    if (shapeVerts.length() == 0) {
                        continue;
                    }
                }
                renderLevel = 0;
                waterColor = textureKeys[tx][ty];
                texKeyNE = textureKeys[tx + 1][ty];
                if (waterColors != nullptr) {
                    renderLevel = waterColors[tx][ty] & 0xFFFFFF;
                }
                int64_t hashNE = (int64_t)renderLevel | ((int64_t)texKeyNE << 32);
                int texKeyNW = textureKeys[tx][ty + 1];
                int texKeySE = textureKeys[tx + 1][ty + 1];
                int64_t hashNW = ((int64_t)texKeyNW << 32) | (int64_t)renderLevel;
                int vertCount = shapeVerts.length() / 2;
                int64_t hashSW = (int64_t)renderLevel | ((int64_t)waterColor << 32);
                jvm::Ref<GlTile> glTile = jvm::jcast<GlTile>(tileTable->get(hashSW));
                if (glTile == nullptr) {
                    glTile = jvm::jnew<GlTile>((waterColor >> 16) - 1, (float)(waterColor & 0xFFFF), false, waterTileColors != nullptr, renderLevel);
                    tileTable->put(glTile, hashSW);
                }
                glTile->faceCapacity++;
                glTile->vertexCapacity += vertCount;
                if (hashNE != hashSW) {
                    glTile = jvm::jcast<GlTile>(tileTable->get(hashNE));
                    if (glTile == nullptr) {
                        glTile = jvm::jnew<GlTile>((texKeyNE >> 16) - 1, (float)(texKeyNE & 0xFFFF), false, waterTileColors != nullptr, renderLevel);
                        tileTable->put(glTile, hashNE);
                    }
                    glTile->faceCapacity++;
                    glTile->vertexCapacity += vertCount;
                }
                int64_t hashSE = ((int64_t)texKeySE << 32) | (int64_t)renderLevel;
                if (hashSE != hashSW && hashSE != hashNE) {
                    glTile = jvm::jcast<GlTile>(tileTable->get(hashSE));
                    if (glTile == nullptr) {
                        glTile = jvm::jnew<GlTile>((texKeySE >> 16) - 1, (float)(texKeySE & 0xFFFF), false, waterTileColors != nullptr, renderLevel);
                        tileTable->put(glTile, hashSE);
                    }
                    glTile->vertexCapacity += vertCount;
                    glTile->faceCapacity++;
                }
                if (hashNW != hashSW && hashNE != hashNW && hashNW != hashSE) {
                    glTile = jvm::jcast<GlTile>(tileTable->get(hashNW));
                    if (glTile == nullptr) {
                        glTile = jvm::jnew<GlTile>((texKeyNW >> 16) - 1, (float)(texKeyNW & 0xFFFF), false, waterTileColors != nullptr, renderLevel);
                        tileTable->put(glTile, hashNW);
                    }
                    glTile->faceCapacity++;
                    glTile->vertexCapacity += vertCount;
                }
            }
        }
    }
    jvm::Ref<GlTile> iter;
    for (iter = jvm::jcast<GlTile>(tileTable->head()); iter != nullptr; iter = jvm::jcast<GlTile>(tileTable->next())) {
        iter->allocateBuffers();
    }
    for (tx = 1; tx <= 102; tx++) {
        for (ty = 1; ty <= 102; ty++) {
            int8_t underlay = underlays[tx][ty];
            if (underlay != 0) {
                if ((renderFlags3D[level][tx][ty] & 0x8) != 0) {
                    renderLevel = 0;
                } else if ((renderFlags3D[1][tx][ty] & 0x2) == 2 && level > 0) {
                    renderLevel = level - 1;
                } else {
                    renderLevel = level;
                }
                waterColor = 0;
                jvm::JArray<bool> triFlags = nullptr;
                texKeyNE = 128;
                if (waterColors != nullptr) {
                    texKeyNE = (jvm::iushr(waterColors[tx][ty], 24)) << 3;
                    waterColor = waterColors[tx][ty] & 0xFFFFFF;
                }
                int keySW = 0;
                int keySE = 0;
                jvm::JArray<int> verts;
                int8_t rotation = 0;
                int keyNE = 0;
                int keyNW = 0;
                if (overlays[tx][ty] == 0) {
                    keySW = underlay == underlays[tx - 1][ty - 1] ? 1 : -1;
                    verts = UNDERLAY_SHAPE_VERTICES[0];
                    keyNE = underlay == underlays[tx + 1][ty - 1] ? 1 : -1;
                    if (underlays[tx][ty - 1] == underlay) {
                        keyNE++;
                        keySW++;
                    } else {
                        keySW--;
                        keyNE--;
                    }
                    keySE = underlay == underlays[tx + 1][ty + 1] ? 1 : -1;
                    if (underlay == underlays[tx + 1][ty]) {
                        keySE++;
                        keyNE++;
                    } else {
                        keyNE--;
                        keySE--;
                    }
                    keyNW = underlay == underlays[tx - 1][ty + 1] ? 1 : -1;
                    if (underlays[tx][ty + 1] == underlay) {
                        keyNW++;
                        keySE++;
                    } else {
                        keySE--;
                        keyNW--;
                    }
                    if (underlays[tx - 1][ty] == underlay) {
                        keyNW++;
                        keySW++;
                    } else {
                        keyNW--;
                        keySW--;
                    }
                    int diffSWNE = keySW - keySE;
                    int diffNESW = keyNE - keyNW;
                    if (diffNESW < 0) {
                        diffNESW = -diffNESW;
                    }
                    if (diffSWNE < 0) {
                        diffSWNE = -diffSWNE;
                    }
                    rotation = (int8_t)(diffNESW <= diffSWNE ? 0 : 1);
                    shapes[tx][ty] = rotation;
                } else {
                    verts = OVERLAY_SHAPE_VERTICES[overlayShapes[tx][ty]];
                    triFlags = OVERLAY_TRIANGLE_FLAGS[overlayShapes[tx][ty]];
                    rotation = shapes[tx][ty];
                    if (verts.length() == 0) {
                        continue;
                    }
                }
                keySW = textureKeys[tx][ty];
                keyNE = textureKeys[tx + 1][ty];
                keySE = textureKeys[tx + 1][ty + 1];
                int64_t tilHashSW = ((int64_t)keySW << 32) | (int64_t)waterColor;
                int64_t tilHashNE = ((int64_t)keyNE << 32) | (int64_t)waterColor;
                int64_t tilHashSE = ((int64_t)keySE << 32) | (int64_t)waterColor;
                int colorSW = colorsNE[tx][ty];
                keyNW = textureKeys[tx][ty + 1];
                int colorNE = colorsNE[tx + 1][ty + 1];
                int colorSE = colorsNE[tx + 1][ty];
                int64_t tilHashNW = (int64_t)waterColor | ((int64_t)keyNW << 32);
                int colorNW = colorsNE[tx][ty + 1];
                int lightSW = tileColors[tx][ty];
                int lightSE = tileColors[tx + 1][ty];
                int lightNE = tileColors[tx + 1][ty + 1];
                int lightNW = tileColors[tx][ty + 1];
                int texNE = (keyNE >> 16) - 1;
                int texSW = (keySW >> 16) - 1;
                int texSE = (keySE >> 16) - 1;
                jvm::Ref<GlTile> target = jvm::jcast<GlTile>(tileTable->get(tilHashSW));
                [&]() { bool seq1 = keySW <= keySW; int seq2 = getTexturedColor(texSW, colorSW, lightSW); bool seq3 = keySW <= keySE; bool seq4 = keyNW >= keySW; int seq5 = getTexturedColor(texSW, colorNW, lightNW); int seq6 = getTexturedColor(texSW, colorNE, lightNE); addGlTileVertices(waterTileColors, seq1, seq2, target, verts, ty, renderLevel, tx, seq3, normalsY, seq4, normalsX, texKeyNE, seq5, seq6, keySW <= keyNE, colorsSE, normalsZ, rotation, getTexturedColor(texSW, colorSE, lightSE), triFlags); }();
                int texNW = (keyNW >> 16) - 1;
                if (tilHashNE != tilHashSW) {
                    target = jvm::jcast<GlTile>(tileTable->get(tilHashNE));
                    [&]() { bool seq7 = keyNE <= keySW; int seq8 = getTexturedColor(texNE, colorSW, lightSW); bool seq9 = keySE >= keyNE; bool seq10 = keyNE <= keyNW; int seq11 = getTexturedColor(texNE, colorNW, lightNW); int seq12 = getTexturedColor(texNE, colorNE, lightNE); addGlTileVertices(waterTileColors, seq7, seq8, target, verts, ty, renderLevel, tx, seq9, normalsY, seq10, normalsX, texKeyNE, seq11, seq12, keyNE <= keyNE, colorsSE, normalsZ, rotation, getTexturedColor(texNE, colorSE, lightSE), triFlags); }();
                }
                if (tilHashSE != tilHashSW && tilHashSE != tilHashNE) {
                    target = jvm::jcast<GlTile>(tileTable->get(tilHashSE));
                    [&]() { bool seq13 = keySW >= keySE; int seq14 = getTexturedColor(texSE, colorSW, lightSW); bool seq15 = keySE <= keySE; bool seq16 = keySE <= keyNW; int seq17 = getTexturedColor(texSE, colorNW, lightNW); int seq18 = getTexturedColor(texSE, colorNE, lightNE); addGlTileVertices(waterTileColors, seq13, seq14, target, verts, ty, renderLevel, tx, seq15, normalsY, seq16, normalsX, texKeyNE, seq17, seq18, keyNE >= keySE, colorsSE, normalsZ, rotation, getTexturedColor(texSE, colorSE, lightSE), triFlags); }();
                }
                if (tilHashNW != tilHashSW && tilHashNW != tilHashNE && tilHashNW != tilHashSE) {
                    target = jvm::jcast<GlTile>(tileTable->get(tilHashNW));
                    [&]() { bool seq19 = keyNW <= keySW; int seq20 = getTexturedColor(texNW, colorSW, lightSW); bool seq21 = keyNW <= keySE; bool seq22 = keyNW >= keyNW; int seq23 = getTexturedColor(texNW, colorNW, lightNW); int seq24 = getTexturedColor(texNW, colorNE, lightNE); addGlTileVertices(waterTileColors, seq19, seq20, target, verts, ty, renderLevel, tx, seq21, normalsY, seq22, normalsX, texKeyNE, seq23, seq24, keyNE >= keyNW, colorsSE, normalsZ, rotation, getTexturedColor(texNW, colorSE, lightSE), triFlags); }();
                }
            }
        }
    }
    for (iter = jvm::jcast<GlTile>(tileTable->head()); iter != nullptr; iter = jvm::jcast<GlTile>(tileTable->next())) {
        if (iter->vertexCount == 0) {
            iter->unlink();
        } else {
            iter->uploadVertexData();
        }
    }
    tx = tileTable->size();
    jvm::JArray<jvm::Ref<GlTile> > result = jvm::JArray<jvm::Ref<GlTile> >(tx);
    tileTable->toArray(jvm::CovariantArray<GlTile, Node>(result));
    jvm::JArray<int64_t> keys = jvm::JArray<int64_t>(tx);
    for (renderLevel = 0; renderLevel < tx; renderLevel++) {
        keys[renderLevel] = result[renderLevel]->key;
    }
    ArrayUtils::sort(keys, jvm::CovariantArray<GlTile>(result));
    return result;
}

void SceneGraph::addGlTileVertices(jvm::JArray<jvm::JArray<int> > waterTileColors, bool swInRange, int colorSW, jvm::Ref<GlTile> glTile, jvm::JArray<int> vertices, int y, int renderLevel, int x, bool neInRange, jvm::JArray<jvm::JArray<float> > normalsY, bool nwInRange, jvm::JArray<jvm::JArray<float> > normalsX, int texScale, int colorNW, int colorNE, bool seInRange, jvm::JArray<jvm::JArray<int> > heights, jvm::JArray<jvm::JArray<float> > normalsZ, int8_t rotation, int colorSE, jvm::JArray<bool> triFlags) {
    int packedSW = (colorSW << 8) + (swInRange ? 255 : 0);
    int packedNE = (neInRange ? 255 : 0) + (colorNE << 8);
    jvm::JArray<int> vertIndices = jvm::JArray<int>(vertices.length() / 2);
    int packedNW = (nwInRange ? 255 : 0) + (colorNW << 8);
    int packedSE = (colorSE << 8) + (seInRange ? 255 : 0);
    for (int i = 0; i < vertIndices.length(); i++) {
        int vx = vertices[i + i];
        jvm::JArray<jvm::JArray<int> > heightsToUse = (waterTileColors == nullptr) || (triFlags == nullptr) || !triFlags[i] ? heights : waterTileColors;
        int vy = vertices[i + i + 1];
        vertIndices[i] = computeGlTileVertex(packedNW, (float)texScale, packedSW, packedSE, waterTileColors, heightsToUse, x, normalsZ, packedNE, (int)rotation, false, glTile, normalsY, y, vx, normalsX, vy);
    }
    glTile->addFace(renderLevel, x, y, vertIndices, nullptr, false);
}

void SceneGraph::addLocModel(int locIndex, int x, int plane, int orientation, int y, int locType, int layer) {
    if ((x < 1) || (y < 1) || (x > 102) || (y > 102)) {
        return;
    }
    int transformedPlane = 0;
    if (!allLevelsAreVisible() && (renderFlags[0][x][y] & 0x2) == 0) {
        transformedPlane = plane;
        if ((renderFlags[plane][x][y] & 0x8) != 0) {
            transformedPlane = 0;
        }
        if (transformedPlane != centralPlane) {
            return;
        }
    }
    transformedPlane = plane;
    if (plane < 3 && (renderFlags[1][x][y] & 0x2) == 2) {
        transformedPlane = plane + 1;
    }
    addGroundDecorEntity(y, x, plane, layer, transformedPlane, PathFinder::collisionMaps[plane]);
    if (locIndex >= 0) {
        bool savedShowGroundDecor = Preferences::showGroundDecorations;
        Preferences::showGroundDecorations = true;
        addLoc(transformedPlane, false, plane, false, PathFinder::collisionMaps[plane], locIndex, locType, x, y, orientation);
        Preferences::showGroundDecorations = savedShowGroundDecor;
    }
}

bool SceneGraph::addEntity(int level, int x, int y, int zFine, int xSize, int ySize, jvm::Ref<Entity> entity, int64_t key) {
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

void SceneGraph::drawPlainTile(jvm::Ref<PlainTile> tile, int level, int sinPitch, int cosPitch, int cosYaw, int sinYaw, int tileX, int tileY, bool glEnabled) {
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
    int screenXSW = Rasteriser::centerX + jvm::idiv((rotXSW << 9), depthSW);
    int screenYSW = Rasteriser::centerY + jvm::idiv((savedZSW << 9), depthSW);
    int screenXSE = Rasteriser::centerX + jvm::idiv((x1 << 9), depthSE);
    int screenYSE = Rasteriser::centerY + jvm::idiv((heightSE << 9), depthSE);
    int screenXNE = Rasteriser::centerX + jvm::idiv((rotXNE << 9), y1);
    int screenYNE = Rasteriser::centerY + jvm::idiv((heightNE << 9), y1);
    int screenXNW = Rasteriser::centerX + jvm::idiv((rotXNW << 9), depthNW);
    int screenYNW = Rasteriser::centerY + jvm::idiv((temp << 9), depthNW);
    Rasteriser::alpha = 0;
    int avgColor = 0;
    if ((screenXNE - screenXNW) * (screenYSE - screenYNW) - (screenYNE - screenYNW) * (screenXSE - screenXNW) > 0) {
        if (MiniMenu::walkPending && SceneGraph::isRectVisible(MiniMenu::walkDestTileX + Rasteriser::centerX, MiniMenu::walkDestTileY + Rasteriser::centerY, screenYNE, screenYNW, screenYSE, screenXNE, screenXNW, screenXSE)) {
            MiniMenu::clickTileX = tileX;
            MiniMenu::clickTileY = tileY;
        }
        if (false && [&]() -> bool { int seq1 = 0 + Rasteriser::centerX; return isRectVisible(seq1, 0 + Rasteriser::centerY, screenYNE, screenYNW, screenYSE, screenXNE, screenXNW, screenXSE); }()) {
            (void)0;
        }
        if (!GlRenderer::enabled && !glEnabled) {
            Rasteriser::testX = (screenXNE < 0) || (screenXNW < 0) || (screenXSE < 0) || (screenXNE > Rasteriser::width) || (screenXNW > Rasteriser::width) || (screenXSE > Rasteriser::width);
            if (tile->textureId == -1) {
                if (tile->colorNE != 12345678) {
                    Rasteriser::fillGouraudTriangle(screenYNE, screenYNW, screenYSE, screenXNE, screenXNW, screenXSE, tile->colorNE, tile->colorNW, tile->colorSE);
                }
            } else if (!Preferences::manyGroundTextures) {
                avgColor = Rasteriser::textureProvider->getAverageColor(tile->textureId);
                Rasteriser::fillGouraudTriangle(screenYNE, screenYNW, screenYSE, screenXNE, screenXNW, screenXSE, ColorUtils::multiplyLightness3(avgColor, tile->colorNE), ColorUtils::multiplyLightness3(avgColor, tile->colorNW), ColorUtils::multiplyLightness3(avgColor, tile->colorSE));
            } else if (tile->flat) {
                Rasteriser::fillTexturedTriangle(screenYNE, screenYNW, screenYSE, screenXNE, screenXNW, screenXSE, tile->colorNE, tile->colorNW, tile->colorSE, rotXSW, x1, rotXNW, savedZSW, heightSE, temp, depthSW, depthSE, depthNW, tile->textureId);
            } else {
                Rasteriser::fillTexturedTriangle(screenYNE, screenYNW, screenYSE, screenXNE, screenXNW, screenXSE, tile->colorNE, tile->colorNW, tile->colorSE, rotXNE, rotXNW, x1, heightNE, temp, heightSE, y1, depthNW, depthSE, tile->textureId);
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
    if (false && [&]() -> bool { int seq2 = 0 + Rasteriser::centerX; return isRectVisible(seq2, 0 + Rasteriser::centerY, screenYSW, screenYSE, screenYNW, screenXSW, screenXSE, screenXNW); }()) {
        (void)0;
    }
    if (GlRenderer::enabled || glEnabled) {
        return;
    }
    Rasteriser::testX = (screenXSW < 0) || (screenXSE < 0) || (screenXNW < 0) || (screenXSW > Rasteriser::width) || (screenXSE > Rasteriser::width) || (screenXNW > Rasteriser::width);
    if (tile->textureId == -1) {
        if (tile->colorSW != 12345678) {
            Rasteriser::fillGouraudTriangle(screenYSW, screenYSE, screenYNW, screenXSW, screenXSE, screenXNW, tile->colorSW, tile->colorSE, tile->colorNW);
        }
    } else if (Preferences::manyGroundTextures) {
        Rasteriser::fillTexturedTriangle(screenYSW, screenYSE, screenYNW, screenXSW, screenXSE, screenXNW, tile->colorSW, tile->colorSE, tile->colorNW, rotXSW, x1, rotXNW, savedZSW, heightSE, temp, depthSW, depthSE, depthNW, tile->textureId);
    } else {
        avgColor = Rasteriser::textureProvider->getAverageColor(tile->textureId);
        Rasteriser::fillGouraudTriangle(screenYSW, screenYSE, screenYNW, screenXSW, screenXSE, screenXNW, ColorUtils::multiplyLightness3(avgColor, tile->colorSW), ColorUtils::multiplyLightness3(avgColor, tile->colorSE), ColorUtils::multiplyLightness3(avgColor, tile->colorNW));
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
    int nearScreenX = jvm::idiv((rotatedX << 9), nearDepth);
    int nearScreenY = jvm::idiv((nearScreenZ << 9), nearDepth);
    int farDepth = (zFar * sinPitch + rotatedY * cosPitch) >> 16;
    int farScreenZ = (zFar * cosPitch - rotatedY * sinPitch) >> 16;
    if (farDepth < 1) {
        farDepth = 1;
    }
    int farScreenX = jvm::idiv((rotatedX << 9), farDepth);
    int farScreenY = jvm::idiv((farScreenZ << 9), farDepth);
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

void SceneGraph::applyLightToTile(jvm::JArray<jvm::JArray<float> > normalsX, jvm::JArray<jvm::JArray<int> > heights, int x, jvm::JArray<jvm::JArray<float> > normalsZ, int y, jvm::JArray<int> vertices, jvm::Ref<LightMesh> lightMesh, jvm::Ref<Light> light, jvm::JArray<jvm::JArray<float> > normalsY, int rotation) {
    jvm::JArray<int> indices = jvm::JArray<int>(vertices.length() / 2);
    for (int i = 0; i < indices.length(); i++) {
        int vx = vertices[i + i];
        int vy = vertices[i + i + 1];
        int tmp = 0;
        if (rotation == 1) {
            tmp = vx;
            vx = vy;
            vy = 128 - tmp;
        } else if (rotation == 2) {
            vy = 128 - vy;
            vx = 128 - vx;
        } else if (rotation == 3) {
            tmp = vx;
            vx = 128 - vy;
            vy = tmp;
        }
        float normalZ = 0;
        float normalX = 0;
        float normalY = 0;
        if (vx == 0 && vy == 0) {
            normalZ = normalsZ[x][y];
            normalY = normalsY[x][y];
            normalX = normalsX[x][y];
        } else if (vx == 128 && vy == 0) {
            normalX = normalsX[x + 1][y];
            normalY = normalsY[x + 1][y];
            normalZ = normalsZ[x + 1][y];
        } else if (vx == 128 && vy == 128) {
            normalZ = normalsZ[x + 1][y + 1];
            normalY = normalsY[x + 1][y + 1];
            normalX = normalsX[x + 1][y + 1];
        } else if (vx == 0 && vy == 128) {
            normalX = normalsX[x][y + 1];
            normalZ = normalsZ[x][y + 1];
            normalY = normalsY[x][y + 1];
        } else {
            normalY = normalsY[x][y];
            normalX = normalsX[x][y];
            float xFrac = (float)vx / 128.0f;
            normalZ = normalsZ[x][y];
            float lerpNZ = normalZ + (normalsZ[x + 1][y] - normalZ) * xFrac;
            float lerpNX = normalX + xFrac * (normalsX[x + 1][y] - normalX);
            float lerpNY = normalY + (normalsY[x + 1][y] - normalY) * xFrac;
            float ny01 = normalsY[x][y + 1];
            float lerpNYNext = ny01 + (normalsY[x + 1][y + 1] - ny01) * xFrac;
            float nz01 = normalsZ[x][y + 1];
            float yFrac = (float)vy / 128.0f;
            normalY = lerpNY + (lerpNYNext - lerpNY) * yFrac;
            float nx01 = normalsX[x][y + 1];
            float lerpNXNext = nx01 + (normalsX[x + 1][y + 1] - nx01) * xFrac;
            float lerpNZNext = nz01 + (normalsZ[x + 1][y + 1] - nz01) * xFrac;
            normalZ = lerpNZ + (lerpNZNext - lerpNZ) * yFrac;
            normalX = lerpNX + (lerpNXNext - lerpNX) * yFrac;
        }
        int xFine = (x << 7) + vx;
        int yFine = (y << 7) + vy;
        int height = interpolateHeight(vx, y, heights, x, vy);
        indices[i] = lightMesh->addVertex(light, xFine, height, yFine, normalY, normalZ, normalX);
    }
    lightMesh->addFan(indices);
}

void SceneGraph::buildActiveOccluders() {
    activeOccluderCount = 0;
    for (int i = 0; i < occluderCount; i++) {
        {
            jvm::Ref<Occluder> occluder = occluders[i];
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
                        occluder->nearYSlope = jvm::idiv(((occluder->minY - cameraY) << 8), distance);
                        occluder->farYSlope = jvm::idiv(((occluder->maxY - cameraY) << 8), distance);
                        occluder->nearZSlope = jvm::idiv(((occluder->minZ - cameraZ) << 8), distance);
                        occluder->farZSlope = jvm::idiv(((occluder->maxZ - cameraZ) << 8), distance);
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
                        occluder->farXSlope = jvm::idiv(((occluder->minX - cameraX) << 8), distance);
                        occluder->nearXSlope = jvm::idiv(((occluder->maxX - cameraX) << 8), distance);
                        occluder->nearZSlope = jvm::idiv(((occluder->minZ - cameraZ) << 8), distance);
                        occluder->farZSlope = jvm::idiv(((occluder->maxZ - cameraZ) << 8), distance);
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
                            occluder->farXSlope = jvm::idiv(((occluder->minX - cameraX) << 8), offset);
                            occluder->nearXSlope = jvm::idiv(((occluder->maxX - cameraX) << 8), offset);
                            occluder->nearYSlope = jvm::idiv(((occluder->minY - cameraY) << 8), offset);
                            occluder->farYSlope = jvm::idiv(((occluder->maxY - cameraY) << 8), offset);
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

void SceneGraph::drawShapedTile(jvm::Ref<ShapedTile> tile, int sinPitch, int cosPitch, int cosYaw, int sinYaw, int tileX, int tileY, int level, bool glEnabled) {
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
        screenX[i] = Rasteriser::centerX + jvm::idiv((rotX << 9), depth);
        screenY[i] = Rasteriser::centerY + jvm::idiv((scrZ << 9), depth);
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
            if (false && [&]() -> bool { int seq1 = 0 + Rasteriser::centerX; return isRectVisible(seq1, 0 + Rasteriser::centerY, sy0, sy1, sy2, rotX, sx1, sx2); }()) {
                (void)0;
            }
            if (!GlRenderer::enabled && !glEnabled) {
                Rasteriser::testX = (rotX < 0) || (sx1 < 0) || (sx2 < 0) || (rotX > Rasteriser::width) || (sx1 > Rasteriser::width) || (sx2 > Rasteriser::width);
                if ((tile->triangleTextureId == nullptr) || (tile->triangleTextureId[i] == -1)) {
                    if (tile->triangleColorA[i] != 12345678) {
                        Rasteriser::fillGouraudTriangle(sy0, sy1, sy2, rotX, sx1, sx2, tile->triangleColorA[i], tile->triangleColorB[i], tile->triangleColorC[i]);
                    }
                } else if (!Preferences::manyGroundTextures) {
                    int avgColor = Rasteriser::textureProvider->getAverageColor(tile->triangleTextureId[i]);
                    Rasteriser::fillGouraudTriangle(sy0, sy1, sy2, rotX, sx1, sx2, ColorUtils::multiplyLightness3(avgColor, tile->triangleColorA[i]), ColorUtils::multiplyLightness3(avgColor, tile->triangleColorB[i]), ColorUtils::multiplyLightness3(avgColor, tile->triangleColorC[i]));
                } else if (tile->flat) {
                    Rasteriser::fillTexturedTriangle(sy0, sy1, sy2, rotX, sx1, sx2, tile->triangleColorA[i], tile->triangleColorB[i], tile->triangleColorC[i], projectedX[0], projectedX[1], projectedX[3], projectedY[0], projectedY[1], projectedY[3], projectedZ[0], projectedZ[1], projectedZ[3], tile->triangleTextureId[i]);
                } else {
                    Rasteriser::fillTexturedTriangle(sy0, sy1, sy2, rotX, sx1, sx2, tile->triangleColorA[i], tile->triangleColorB[i], tile->triangleColorC[i], projectedX[dx], projectedX[dz], projectedX[dy], projectedY[dx], projectedY[dz], projectedY[dy], projectedZ[dx], projectedZ[dz], projectedZ[dy], tile->triangleTextureId[i]);
                }
            }
        }
    }
}

jvm::JArray<jvm::Ref<GlTile> > SceneGraph::buildGlShapedTiles(jvm::JArray<jvm::JArray<float> > normalsX, jvm::JArray<jvm::JArray<float> > normalsZ, jvm::JArray<jvm::JArray<int> > heights, int level, jvm::JArray<jvm::JArray<float> > normalsY, jvm::JArray<jvm::JArray<int8_t> > rotations, jvm::JArray<jvm::JArray<int> > tileColors, jvm::JArray<jvm::JArray<int8_t> > shapes, jvm::JArray<jvm::JArray<int8_t> > underlays, jvm::JArray<jvm::JArray<int8_t> > overlays, jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > renderFlags3D) {
    jvm::Ref<HashTable> tileTable = jvm::jnew<HashTable>(128);
    int x = 0;
    int y = 0;
    int underlayId = 0;
    int overlayId = 0;
    int edgeS = 0;
    int idx = 0;
    int overlayN = 0;
    int overlayW = 0;
    int overlayS = 0;
    int overlayE = 0;
    int overlayNW = 0;
    int overlaySW = 0;
    int overlaySE = 0;
    int overlayNE = 0;
    int8_t neighborShape = 0;
    int edgeLookup2 = 0;
    int k = 0;
    int neighborCount = 0;
    int edgeW = 0;
    int j = 0;
    int n = 0;
    jvm::JArray<bool> blendMaskN;
    jvm::JArray<bool> blendMaskS;
    jvm::JArray<bool> blendMaskW;
    for (x = 1; x <= 102; x++) {
        for (y = 1; y <= 102; y++) {
            underlayId = underlays[x][y] & 0xFF;
            overlayId = overlays[x][y] & 0xFF;
            if (overlayId != 0) {
                jvm::Ref<FloType> floType = FloTypeList::get(overlayId - 1);
                if (floType->baseColor == -1) {
                    continue;
                }
                jvm::Ref<GlTile> glTile = getOrCreateGlTile(tileTable, floType);
                int8_t shape = shapes[x][y];
                jvm::JArray<int> shapeVerts = UNDERLAY_SHAPE_VERTICES[shape];
                glTile->vertexCapacity += shapeVerts.length() / 2;
                glTile->faceCapacity++;
                if (floType->blendTexture && underlayId != 0) {
                    glTile->vertexCapacity += SHAPE_BLEND_VERTEX_COUNT[shape];
                }
            }
            if (((underlays[x][y] & 0xFF) != 0) || (overlayId != 0 && shapes[x][y] == 0)) {
                neighborCount = 0;
                int edgeN = 0;
                edgeS = 0;
                edgeW = 0;
                overlayN = overlays[x][y + 1] & 0xFF;
                overlayS = overlays[x][y - 1] & 0xFF;
                overlayW = overlays[x - 1][y] & 0xFF;
                jvm::JArray<int> neighborIds = jvm::JArray<int>(8);
                idx = 0;
                overlayNW = overlays[x - 1][y + 1] & 0xFF;
                overlayE = overlays[x + 1][y] & 0xFF;
                overlaySE = overlays[x + 1][y - 1] & 0xFF;
                overlaySW = overlays[x - 1][y - 1] & 0xFF;
                overlayNE = overlays[x + 1][y + 1] & 0xFF;
                jvm::Ref<FloType> neighborFlo;
                int8_t neighborRot = 0;
                int edgeLookup1 = 0;
                if (overlayNW != 0 && overlayId != overlayNW) {
                    neighborFlo = FloTypeList::get(overlayNW - 1);
                    if (neighborFlo->blendTexture && neighborFlo->baseColor != -1) {
                        neighborRot = rotations[x - 1][y + 1];
                        neighborShape = shapes[x - 1][y + 1];
                        edgeLookup1 = overlayEdgeLookup[neighborShape * 4 + ((neighborRot + 2) & 0x3)];
                        edgeLookup2 = overlayEdgeLookup[((neighborRot + 3) & 0x3) + neighborShape * 4];
                        if (!tileEdgeMasks[edgeLookup2][1] || !tileEdgeMasks[edgeLookup1][0]) {
                            for (k = 0; k < 8; k++) {
                                if (k == 0) {
                                    neighborCount++;
                                    neighborIds[0] = overlayNW;
                                    break;
                                }
                                if (overlayNW == neighborIds[k]) {
                                    break;
                                }
                            }
                        }
                    }
                }
                if (overlaySW != 0 && overlaySW != overlayId) {
                    neighborFlo = FloTypeList::get(overlaySW - 1);
                    if (neighborFlo->blendTexture && neighborFlo->baseColor != -1) {
                        neighborRot = rotations[x - 1][y - 1];
                        neighborShape = shapes[x - 1][y - 1];
                        edgeLookup1 = overlayEdgeLookup[neighborShape * 4 + (neighborRot & 0x3)];
                        edgeLookup2 = overlayEdgeLookup[((neighborRot + 3) & 0x3) + neighborShape * 4];
                        if (!tileEdgeMasks[edgeLookup1][1] || !tileEdgeMasks[edgeLookup2][0]) {
                            for (k = 0; k < 8; k++) {
                                if (neighborCount == k) {
                                    neighborIds[neighborCount++] = overlaySW;
                                    break;
                                }
                                if (neighborIds[k] == overlaySW) {
                                    break;
                                }
                            }
                        }
                    }
                }
                if (overlaySE != 0 && overlayId != overlaySE) {
                    neighborFlo = FloTypeList::get(overlaySE - 1);
                    if (neighborFlo->blendTexture && neighborFlo->baseColor != -1) {
                        neighborRot = rotations[x + 1][y - 1];
                        neighborShape = shapes[x + 1][y - 1];
                        edgeLookup2 = overlayEdgeLookup[neighborShape * 4 + ((neighborRot + 1) & 0x3)];
                        edgeLookup1 = overlayEdgeLookup[neighborShape * 4 + (neighborRot & 0x3)];
                        if (!tileEdgeMasks[edgeLookup2][1] || !tileEdgeMasks[edgeLookup1][0]) {
                            for (k = 0; k < 8; k++) {
                                if (neighborCount == k) {
                                    neighborIds[neighborCount++] = overlaySE;
                                    break;
                                }
                                if (overlaySE == neighborIds[k]) {
                                    break;
                                }
                            }
                        }
                    }
                }
                if (overlayNE != 0 && overlayNE != overlayId) {
                    neighborFlo = FloTypeList::get(overlayNE - 1);
                    if (neighborFlo->blendTexture && neighborFlo->baseColor != -1) {
                        neighborRot = rotations[x + 1][y + 1];
                        neighborShape = shapes[x + 1][y + 1];
                        edgeLookup2 = overlayEdgeLookup[neighborShape * 4 + ((neighborRot + 1) & 0x3)];
                        edgeLookup1 = overlayEdgeLookup[neighborShape * 4 + ((neighborRot + 2) & 0x3)];
                        if (!tileEdgeMasks[edgeLookup1][1] || !tileEdgeMasks[edgeLookup2][0]) {
                            for (k = 0; k < 8; k++) {
                                if (neighborCount == k) {
                                    neighborIds[neighborCount++] = overlayNE;
                                    break;
                                }
                                if (overlayNE == neighborIds[k]) {
                                    break;
                                }
                            }
                        }
                    }
                }
                if (overlayN != 0 && overlayId != overlayN) {
                    neighborFlo = FloTypeList::get(overlayN - 1);
                    if (neighborFlo->blendTexture && neighborFlo->baseColor != -1) {
                        edgeN = overlayEdgeLookup[shapes[x][y + 1] * 4 + ((rotations[x][y + 1] + 2) & 0x3)];
                        for (j = 0; j < 8; j++) {
                            if (neighborCount == j) {
                                neighborIds[neighborCount++] = overlayN;
                                break;
                            }
                            if (neighborIds[j] == overlayN) {
                                break;
                            }
                        }
                    }
                }
                if (overlayW != 0 && overlayId != overlayW) {
                    neighborFlo = FloTypeList::get(overlayW - 1);
                    if (neighborFlo->blendTexture && neighborFlo->baseColor != -1) {
                        edgeW = overlayEdgeLookup[((rotations[x - 1][y] + 3) & 0x3) + shapes[x - 1][y] * 4];
                        for (j = 0; j < 8; j++) {
                            if (neighborCount == j) {
                                neighborIds[neighborCount++] = overlayW;
                                break;
                            }
                            if (overlayW == neighborIds[j]) {
                                break;
                            }
                        }
                    }
                }
                if (overlayS != 0 && overlayId != overlayS) {
                    neighborFlo = FloTypeList::get(overlayS - 1);
                    if (neighborFlo->blendTexture && neighborFlo->baseColor != -1) {
                        edgeS = overlayEdgeLookup[(rotations[x][y - 1] & 0x3) + shapes[x][y - 1] * 4];
                        for (j = 0; j < 8; j++) {
                            if (j == neighborCount) {
                                neighborIds[neighborCount++] = overlayS;
                                break;
                            }
                            if (overlayS == neighborIds[j]) {
                                break;
                            }
                        }
                    }
                }
                if (overlayE != 0 && overlayId != overlayE) {
                    neighborFlo = FloTypeList::get(overlayE - 1);
                    if (neighborFlo->blendTexture && neighborFlo->baseColor != -1) {
                        idx = overlayEdgeLookup[((rotations[x + 1][y] + 1) & 0x3) + shapes[x + 1][y] * 4];
                        for (j = 0; j < 8; j++) {
                            if (neighborCount == j) {
                                neighborIds[neighborCount++] = overlayE;
                                break;
                            }
                            if (neighborIds[j] == overlayE) {
                                break;
                            }
                        }
                    }
                }
                for (n = 0; n < neighborCount; n++) {
                    j = neighborIds[n];
                    blendMaskN = tileEdgeMasks[overlayW == j ? edgeW : 0];
                    blendMaskS = tileEdgeMasks[j == overlayS ? edgeS : 0];
                    jvm::JArray<bool> edgeMask = tileEdgeMasks[overlayN == j ? edgeN : 0];
                    blendMaskW = tileEdgeMasks[overlayE == j ? idx : 0];
                    jvm::Ref<FloType> neighborFlo2 = FloTypeList::get(j - 1);
                    jvm::Ref<GlTile> neighborTile = getOrCreateGlTile(tileTable, neighborFlo2);
                    neighborTile->vertexCapacity += 5;
                    neighborTile->vertexCapacity += edgeMask.length() - 2;
                    neighborTile->vertexCapacity += blendMaskN.length() - 2;
                    neighborTile->vertexCapacity += blendMaskS.length() - 2;
                    neighborTile->vertexCapacity += blendMaskW.length() - 2;
                    neighborTile->faceCapacity++;
                }
            }
        }
    }
    jvm::Ref<GlTile> iter;
    for (iter = jvm::jcast<GlTile>(tileTable->head()); iter != nullptr; iter = jvm::jcast<GlTile>(tileTable->next())) {
        iter->allocateBuffers();
    }
    for (x = 1; x <= 102; x++) {
        for (y = 1; y <= 102; y++) {
            overlayId = underlays[x][y] & 0xFF;
            neighborCount = overlays[x][y] & 0xFF;
            if ((renderFlags3D[level][x][y] & 0x8) != 0) {
                underlayId = 0;
            } else if ((renderFlags3D[1][x][y] & 0x2) == 2 && level > 0) {
                underlayId = level - 1;
            } else {
                underlayId = level;
            }
            if (neighborCount != 0) {
                jvm::Ref<FloType> floType2 = FloTypeList::get(neighborCount - 1);
                if (floType2->baseColor == -1) {
                    continue;
                }
                jvm::Ref<GlTile> glTile2 = getOrCreateGlTile(tileTable, floType2);
                int8_t shape2 = shapes[x][y];
                int8_t rotation2 = rotations[x][y];
                idx = getTexturedColor(floType2->texture, floType2->baseColor, tileColors[x][y]);
                overlayN = getTexturedColor(floType2->texture, floType2->baseColor, tileColors[x + 1][y]);
                overlayW = getTexturedColor(floType2->texture, floType2->baseColor, tileColors[x + 1][y + 1]);
                overlayS = getTexturedColor(floType2->texture, floType2->baseColor, tileColors[x][y + 1]);
                addGlPlainTile(idx, heights, normalsZ, x, normalsX, overlayN, rotation2, underlayId, overlayW, overlayId != 0 && floType2->blendTexture, shape2, y, normalsY, overlayS, glTile2);
            }
            if (((underlays[x][y] & 0xFF) != 0) || (neighborCount != 0 && shapes[x][y] == 0)) {
                jvm::JArray<int> blendIds = jvm::JArray<int>(8);
                edgeW = 0;
                int blendCount = 0;
                edgeS = 0;
                idx = 0;
                overlayW = overlays[x][y + 1] & 0xFF;
                overlayN = 0;
                overlayS = overlays[x - 1][y] & 0xFF;
                overlayNW = overlays[x + 1][y] & 0xFF;
                overlayE = overlays[x][y - 1] & 0xFF;
                overlaySW = overlays[x - 1][y + 1] & 0xFF;
                overlaySE = overlays[x - 1][y - 1] & 0xFF;
                overlayNE = overlays[x + 1][y - 1] & 0xFF;
                n = overlays[x + 1][y + 1] & 0xFF;
                int8_t blendShape = 0;
                jvm::Ref<FloType> blendFlo;
                int blendEdge = 0;
                if ((overlaySW == 0) || (overlaySW == neighborCount)) {
                    overlaySW = 0;
                } else {
                    blendFlo = FloTypeList::get(overlaySW - 1);
                    if (blendFlo->blendTexture && blendFlo->baseColor != -1) {
                        neighborShape = rotations[x - 1][y + 1];
                        blendShape = shapes[x - 1][y + 1];
                        edgeLookup2 = overlayEdgeLookup[blendShape * 4 + ((neighborShape + 2) & 0x3)];
                        k = overlayEdgeLookup[blendShape * 4 + ((neighborShape + 3) & 0x3)];
                        if (tileEdgeMasks[k][1] && SceneGraph::tileEdgeMasks[edgeLookup2][0]) {
                            overlaySW = 0;
                        } else {
                            for (blendEdge = 0; blendEdge < 8; blendEdge++) {
                                if (blendEdge == 0) {
                                    blendCount++;
                                    blendIds[0] = overlaySW;
                                    break;
                                }
                                if (blendIds[blendEdge] == overlaySW) {
                                    break;
                                }
                            }
                        }
                    } else {
                        overlaySW = 0;
                    }
                }
                if ((overlaySE == 0) || (neighborCount == overlaySE)) {
                    overlaySE = 0;
                } else {
                    blendFlo = FloTypeList::get(overlaySE - 1);
                    if (blendFlo->blendTexture && blendFlo->baseColor != -1) {
                        neighborShape = rotations[x - 1][y - 1];
                        blendShape = shapes[x - 1][y - 1];
                        edgeLookup2 = overlayEdgeLookup[(neighborShape & 0x3) + blendShape * 4];
                        k = overlayEdgeLookup[((neighborShape + 3) & 0x3) + blendShape * 4];
                        if (tileEdgeMasks[edgeLookup2][1] && SceneGraph::tileEdgeMasks[k][0]) {
                            overlaySE = 0;
                        } else {
                            for (blendEdge = 0; blendEdge < 8; blendEdge++) {
                                if (blendEdge == blendCount) {
                                    blendIds[blendCount++] = overlaySE;
                                    break;
                                }
                                if (overlaySE == blendIds[blendEdge]) {
                                    break;
                                }
                            }
                        }
                    } else {
                        overlaySE = 0;
                    }
                }
                if ((overlayNE == 0) || (overlayNE == neighborCount)) {
                    overlayNE = 0;
                } else {
                    blendFlo = FloTypeList::get(overlayNE - 1);
                    if (blendFlo->blendTexture && blendFlo->baseColor != -1) {
                        neighborShape = rotations[x + 1][y - 1];
                        blendShape = shapes[x + 1][y - 1];
                        k = overlayEdgeLookup[((neighborShape + 1) & 0x3) + blendShape * 4];
                        edgeLookup2 = overlayEdgeLookup[blendShape * 4 + (neighborShape & 0x3)];
                        if (tileEdgeMasks[k][1] && SceneGraph::tileEdgeMasks[edgeLookup2][0]) {
                            overlayNE = 0;
                        } else {
                            for (blendEdge = 0; blendEdge < 8; blendEdge++) {
                                if (blendEdge == blendCount) {
                                    blendIds[blendCount++] = overlayNE;
                                    break;
                                }
                                if (blendIds[blendEdge] == overlayNE) {
                                    break;
                                }
                            }
                        }
                    } else {
                        overlayNE = 0;
                    }
                }
                if ((n == 0) || (neighborCount == n)) {
                    n = 0;
                } else {
                    blendFlo = FloTypeList::get(n - 1);
                    if (blendFlo->blendTexture && blendFlo->baseColor != -1) {
                        blendShape = shapes[x + 1][y + 1];
                        neighborShape = rotations[x + 1][y + 1];
                        edgeLookup2 = overlayEdgeLookup[((neighborShape + 2) & 0x3) + blendShape * 4];
                        k = overlayEdgeLookup[((neighborShape + 1) & 0x3) + blendShape * 4];
                        if (tileEdgeMasks[edgeLookup2][1] && SceneGraph::tileEdgeMasks[k][0]) {
                            n = 0;
                        } else {
                            for (blendEdge = 0; blendEdge < 8; blendEdge++) {
                                if (blendEdge == blendCount) {
                                    blendIds[blendCount++] = n;
                                    break;
                                }
                                if (blendIds[blendEdge] == n) {
                                    break;
                                }
                            }
                        }
                    } else {
                        n = 0;
                    }
                }
                int m = 0;
                if (overlayW != 0 && overlayW != neighborCount) {
                    blendFlo = FloTypeList::get(overlayW - 1);
                    if (blendFlo->blendTexture && blendFlo->baseColor != -1) {
                        edgeW = overlayEdgeLookup[shapes[x][y + 1] * 4 + ((rotations[x][y + 1] + 2) & 0x3)];
                        for (m = 0; m < 8; m++) {
                            if (m == blendCount) {
                                blendIds[blendCount++] = overlayW;
                                break;
                            }
                            if (blendIds[m] == overlayW) {
                                break;
                            }
                        }
                    }
                }
                if (overlayS != 0 && neighborCount != overlayS) {
                    blendFlo = FloTypeList::get(overlayS - 1);
                    if (blendFlo->blendTexture && blendFlo->baseColor != -1) {
                        edgeS = overlayEdgeLookup[((rotations[x - 1][y] + 3) & 0x3) + shapes[x - 1][y] * 4];
                        for (m = 0; m < 8; m++) {
                            if (blendCount == m) {
                                blendIds[blendCount++] = overlayS;
                                break;
                            }
                            if (overlayS == blendIds[m]) {
                                break;
                            }
                        }
                    }
                }
                if (overlayE != 0 && overlayE != neighborCount) {
                    blendFlo = FloTypeList::get(overlayE - 1);
                    if (blendFlo->blendTexture && blendFlo->baseColor != -1) {
                        idx = overlayEdgeLookup[(rotations[x][y - 1] & 0x3) + shapes[x][y - 1] * 4];
                        for (m = 0; m < 8; m++) {
                            if (blendCount == m) {
                                blendIds[blendCount++] = overlayE;
                                break;
                            }
                            if (overlayE == blendIds[m]) {
                                break;
                            }
                        }
                    }
                }
                if (overlayNW != 0 && overlayNW != neighborCount) {
                    blendFlo = FloTypeList::get(overlayNW - 1);
                    if (blendFlo->blendTexture && blendFlo->baseColor != -1) {
                        overlayN = overlayEdgeLookup[shapes[x + 1][y] * 4 + ((rotations[x + 1][y] + 1) & 0x3)];
                        for (m = 0; m < 8; m++) {
                            if (m == blendCount) {
                                blendIds[blendCount++] = overlayNW;
                                break;
                            }
                            if (blendIds[m] == overlayNW) {
                                break;
                            }
                        }
                    }
                }
                for (j = 0; j < blendCount; j++) {
                    m = blendIds[j];
                    blendMaskN = tileEdgeMasks[m == overlayW ? edgeW : 0];
                    blendMaskS = tileEdgeMasks[overlayS == m ? edgeS : 0];
                    blendMaskW = tileEdgeMasks[m == overlayE ? idx : 0];
                    jvm::JArray<bool> blendMaskE = tileEdgeMasks[m == overlayNW ? overlayN : 0];
                    jvm::Ref<FloType> blendFloType = FloTypeList::get(m - 1);
                    jvm::Ref<GlTile> blendTile = getOrCreateGlTile(tileTable, blendFloType);
                    int blendColorSW = (getTexturedColor(blendFloType->texture, blendFloType->baseColor, tileColors[x][y]) << 8) | 0xFF;
                    int blendColorSE = (getTexturedColor(blendFloType->texture, blendFloType->baseColor, tileColors[x + 1][y]) << 8) | 0xFF;
                    int blendColorNE = (getTexturedColor(blendFloType->texture, blendFloType->baseColor, tileColors[x + 1][y + 1]) << 8) | 0xFF;
                    int blendColorNW = (getTexturedColor(blendFloType->texture, blendFloType->baseColor, tileColors[x][y + 1]) << 8) | 0xFF;
                    bool excludeSW = m != overlaySE && blendMaskW[0] && blendMaskS[1];
                    bool excludeNE = m != n && blendMaskN[0] && blendMaskE[1];
                    bool excludeNW = overlaySW != m && blendMaskS[0] && blendMaskN[1];
                    int totalVerts1 = blendMaskN.length() + 6 - 2;
                    bool excludeSE = m != overlayNE && blendMaskE[0] && blendMaskW[1];
                    int totalVerts2 = totalVerts1 + blendMaskS.length() - 2;
                    int totalVerts3 = totalVerts2 + blendMaskW.length() - 2;
                    int totalVerts = totalVerts3 + blendMaskE.length() - 2;
                    int centerVtx = computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, true, blendTile, normalsZ, y, 64, normalsX, 64);
                    jvm::JArray<int> fanIndices = jvm::JArray<int>(totalVerts);
                    int8_t pos = (int8_t)0;
                    int vtxNW = computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, excludeNW, blendTile, normalsZ, y, 0, normalsX, 128);
                    int vtxNE = computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, excludeNE, blendTile, normalsZ, y, 128, normalsX, 128);
                    int vtxSW = computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, excludeSW, blendTile, normalsZ, y, 0, normalsX, 0);
                    int vtxSE = computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, excludeSE, blendTile, normalsZ, y, 128, normalsX, 0);
                    int fanIdx = pos + 1;
                    fanIndices[0] = centerVtx;
                    int fanPos = fanIdx + 1;
                    fanIndices[1] = vtxNE;
                    if (blendMaskN.length() > 2) {
                        fanPos++;
                        fanIndices[2] = computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, blendMaskN[2], blendTile, normalsZ, y, 64, normalsX, 128);
                    }
                    fanIndices[fanPos++] = vtxNW;
                    if (blendMaskS.length() > 2) {
                        [&]() -> int { int seq1 = fanPos++; return fanIndices[seq1] = computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, blendMaskS[2], blendTile, normalsZ, y, 0, normalsX, 64); }();
                    }
                    fanIndices[fanPos++] = vtxSW;
                    if (blendMaskW.length() > 2) {
                        [&]() -> int { int seq2 = fanPos++; return fanIndices[seq2] = computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, blendMaskW[2], blendTile, normalsZ, y, 64, normalsX, 0); }();
                    }
                    fanIndices[fanPos++] = vtxSE;
                    if (blendMaskE.length() > 2) {
                        [&]() -> int { int seq3 = fanPos++; return fanIndices[seq3] = computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, blendMaskE[2], blendTile, normalsZ, y, 128, normalsX, 64); }();
                    }
                    fanIndices[fanPos++] = vtxNE;
                    blendTile->addFace(underlayId, x, y, fanIndices, nullptr, true);
                }
            }
        }
    }
    for (iter = jvm::jcast<GlTile>(tileTable->head()); iter != nullptr; iter = jvm::jcast<GlTile>(tileTable->next())) {
        if (iter->vertexCount == 0) {
            iter->unlink();
        } else {
            iter->uploadVertexData();
        }
    }
    x = tileTable->size();
    jvm::JArray<jvm::Ref<GlTile> > result = jvm::JArray<jvm::Ref<GlTile> >(x);
    jvm::JArray<int64_t> keys = jvm::JArray<int64_t>(x);
    tileTable->toArray(jvm::CovariantArray<GlTile, Node>(result));
    for (overlayId = 0; overlayId < x; overlayId++) {
        keys[overlayId] = result[overlayId]->key;
    }
    ArrayUtils::sort(keys, jvm::CovariantArray<GlTile>(result));
    return result;
}

jvm::Ref<GlTile> SceneGraph::getOrCreateGlTile(jvm::Ref<HashTable> table, jvm::Ref<FloType> floType) {
    int64_t hashKey = (((int64_t)floType->texture + 1) << 16) + floType->textureScale + ((int64_t)floType->textureBrightness << 56) + ((int64_t)floType->waterColor << 32);
    jvm::Ref<GlTile> tile = jvm::jcast<GlTile>(table->get(hashKey));
    if (tile == nullptr) {
        tile = jvm::jnew<GlTile>(floType->texture, (float)floType->textureScale, true, false, floType->waterColor);
        table->put(tile, hashKey);
    }
    return tile;
}

int SceneGraph::getTexturedColor(int texture, int color, int lightness) {
    int rgb = Rasteriser::palette[ColorUtils::multiplyLightness2(color, lightness)];
    if (texture > 0) {
        int brightness = Rasteriser::textureProvider->getTextureBrightness(texture & 0xFFFF);
        int grayscale = 0;
        int green = 0;
        if (brightness != 0) {
            if (lightness < 0) {
                grayscale = 0;
            } else if (lightness > 127) {
                grayscale = 16777215;
            } else {
                grayscale = lightness * 131586;
            }
            if (brightness == 256) {
                rgb = grayscale;
            } else {
                green = 256 - brightness;
                rgb = ((((grayscale & 0xFF00) * brightness + green * (rgb & 0xFF00)) & 0xFF0000) + ((brightness * (grayscale & 0xFF00FF) + ((rgb & 0xFF00FF) * green)) & -16711936)) >> 8;
            }
        }
        grayscale = Rasteriser::textureProvider->getTextureSpeed(texture & 0xFFFF);
        if (grayscale != 0) {
            grayscale += 256;
            int red = ((rgb >> 16) & 0xFF) * grayscale;
            if (red > 65535) {
                red = 65535;
            }
            green = ((rgb >> 8) & 0xFF) * grayscale;
            if (green > 65535) {
                green = 65535;
            }
            int blue = grayscale * (rgb & 0xFF);
            if (blue > 65535) {
                blue = 65535;
            }
            rgb = (blue >> 8) + (green & 0xFF00) + ((red << 8) & 0xFF001F);
        }
    }
    return rgb;
}

void SceneGraph::addGlPlainTile(int colorSW, jvm::JArray<jvm::JArray<int> > heights, jvm::JArray<jvm::JArray<float> > normalsX, int x, jvm::JArray<jvm::JArray<float> > normalsZ, int colorSE, int8_t rotation, int y, int colorNE, bool blendTexture, int8_t shape, int colorNW, jvm::JArray<jvm::JArray<float> > normalsY, int colorBase, jvm::Ref<GlTile> glTile) {
    int packedSW = (colorSW << 8) + 255;
    int packedSE = (colorSE << 8) + 255;
    int packedNE = (colorNE << 8) + 255;
    int packedNW = (colorBase << 8) + 255;
    jvm::JArray<int> shapeVerts = UNDERLAY_SHAPE_VERTICES[shape];
    jvm::JArray<int> vertIndices = jvm::JArray<int>(shapeVerts.length() >> 1);
    int idx = 0;
    for (idx = 0; idx < vertIndices.length(); idx++) {
        vertIndices[idx] = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, false, glTile, normalsX, colorNW, shapeVerts[idx + idx], normalsZ, shapeVerts[idx + idx + 1]);
    }
    jvm::JArray<int> blendIndices = nullptr;
    if (blendTexture) {
        int vertex2 = 0;
        if (shape == 1) {
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 64, normalsZ, 128);
            vertex2 = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 64);
            blendIndices = jvm::JArray<int>{vertex2, idx, vertIndices[2], idx, vertIndices[0], vertIndices[2]};
        } else if (shape == 2) {
            blendIndices = jvm::JArray<int>(6);
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 128);
            vertex2 = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 64, normalsZ, 0);
            blendIndices[2] = idx;
            blendIndices[0] = vertIndices[0];
            blendIndices[5] = vertIndices[0];
            blendIndices[3] = idx;
            blendIndices[1] = vertex2;
            blendIndices[4] = vertIndices[1];
        } else if (shape == 3) {
            blendIndices = jvm::JArray<int>(6);
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 128);
            vertex2 = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 64, normalsZ, 0);
            blendIndices[4] = vertex2;
            blendIndices[1] = vertIndices[1];
            blendIndices[0] = vertIndices[2];
            blendIndices[3] = idx;
            blendIndices[2] = idx;
            blendIndices[5] = vertIndices[2];
        } else if (shape == 4) {
            blendIndices = jvm::JArray<int>(3);
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 128);
            blendIndices[0] = vertIndices[3];
            blendIndices[2] = vertIndices[0];
            blendIndices[1] = idx;
        } else if (shape == 5) {
            blendIndices = jvm::JArray<int>(3);
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 128);
            blendIndices[1] = idx;
            blendIndices[0] = vertIndices[2];
            blendIndices[2] = vertIndices[3];
        } else if (shape == 6) {
            blendIndices = jvm::JArray<int>(6);
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 0);
            vertex2 = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 128);
            blendIndices[1] = idx;
            blendIndices[0] = vertIndices[3];
            blendIndices[2] = vertex2;
            blendIndices[4] = vertIndices[0];
            blendIndices[3] = vertex2;
            blendIndices[5] = vertIndices[3];
        } else if (shape == 7) {
            blendIndices = jvm::JArray<int>(6);
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 128);
            vertex2 = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 0);
            blendIndices[3] = idx;
            blendIndices[2] = idx;
            blendIndices[0] = vertIndices[1];
            blendIndices[4] = vertIndices[2];
            blendIndices[1] = vertex2;
            blendIndices[5] = vertIndices[1];
        } else if (shape == 8) {
            blendIndices = jvm::JArray<int>(3);
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 0);
            blendIndices[2] = vertIndices[4];
            blendIndices[0] = vertIndices[3];
            blendIndices[1] = idx;
        } else if (shape == 9) {
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 64);
            vertex2 = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 96, normalsZ, 32);
            int vertex3 = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 64, normalsZ, 0);
            blendIndices = jvm::JArray<int>{vertex2, idx, vertIndices[4], vertex2, vertIndices[4], vertIndices[3], vertex2, vertIndices[3], vertIndices[2], vertex2, vertIndices[2], vertIndices[1], vertex2, vertIndices[1], vertex3};
        } else if (shape == 10) {
            blendIndices = jvm::JArray<int>(9);
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 128);
            blendIndices[0] = vertIndices[2];
            blendIndices[8] = vertIndices[0];
            blendIndices[1] = idx;
            blendIndices[4] = idx;
            blendIndices[2] = vertIndices[3];
            blendIndices[7] = idx;
            blendIndices[3] = vertIndices[3];
            blendIndices[5] = vertIndices[4];
            blendIndices[6] = vertIndices[4];
        } else if (shape == 11) {
            blendIndices = jvm::JArray<int>(12);
            idx = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 64);
            vertex2 = computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (int)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 64);
            blendIndices[5] = idx;
            blendIndices[1] = idx;
            blendIndices[8] = idx;
            blendIndices[0] = vertIndices[3];
            blendIndices[2] = vertIndices[0];
            blendIndices[11] = vertex2;
            blendIndices[6] = vertIndices[2];
            blendIndices[7] = vertex2;
            blendIndices[10] = vertIndices[1];
            blendIndices[3] = vertIndices[3];
            blendIndices[4] = vertIndices[2];
            blendIndices[9] = vertIndices[2];
        }
    }
    glTile->addFace(y, x, colorNW, vertIndices, blendIndices, false);
}

int SceneGraph::computeGlTileVertex(int colorNW, float depthScale, int colorSW, int colorSE, jvm::JArray<jvm::JArray<int> > underwaterHeights, jvm::JArray<jvm::JArray<int> > heights, int x, jvm::JArray<jvm::JArray<float> > normalsY, int colorNE, int rotation, bool isBlendVertex, jvm::Ref<GlTile> glTile, jvm::JArray<jvm::JArray<float> > normalsX, int y, int vx, jvm::JArray<jvm::JArray<float> > normalsZ, int vy) {
    int tmp = 0;
    if (rotation == 1) {
        tmp = vx;
        vx = vy;
        vy = 128 - tmp;
    } else if (rotation == 2) {
        vy = 128 - vy;
        vx = 128 - vx;
    } else if (rotation == 3) {
        tmp = vx;
        vx = 128 - vy;
        vy = tmp;
    }
    float normalZ = 0;
    float normalY = 0;
    int vertexColor = 0;
    float normalX = 0;
    if (vx == 0 && vy == 0) {
        normalZ = normalsZ[x][y];
        normalY = normalsY[x][y];
        normalX = normalsX[x][y];
        vertexColor = colorSW;
    } else if (vx == 128 && vy == 0) {
        vertexColor = colorSE;
        normalZ = normalsZ[x + 1][y];
        normalY = normalsY[x + 1][y];
        normalX = normalsX[x + 1][y];
    } else if (vx == 128 && vy == 128) {
        normalY = normalsY[x + 1][y + 1];
        normalX = normalsX[x + 1][y + 1];
        normalZ = normalsZ[x + 1][y + 1];
        vertexColor = colorNE;
    } else if (vx == 0 && vy == 128) {
        normalY = normalsY[x][y + 1];
        normalZ = normalsZ[x][y + 1];
        normalX = normalsX[x][y + 1];
        vertexColor = colorNW;
    } else {
        normalX = normalsX[x][y];
        normalZ = normalsZ[x][y];
        float yFrac = (float)vy / 128.0f;
        float xFrac = (float)vx / 128.0f;
        float lerpNX = normalX + (normalsX[x + 1][y] - normalX) * xFrac;
        float lerpNZ = normalZ + (normalsZ[x + 1][y] - normalZ) * xFrac;
        float nx01 = normalsX[x][y + 1];
        float nz01 = normalsZ[x][y + 1];
        float lerpNZNext = nz01 + (normalsZ[x + 1][y + 1] - nz01) * xFrac;
        normalY = normalsY[x][y];
        normalZ = lerpNZ + yFrac * (lerpNZNext - lerpNZ);
        float ny01 = normalsY[x][y + 1];
        float lerpNXNext = nx01 + (normalsX[x + 1][y + 1] - nx01) * xFrac;
        normalX = lerpNX + yFrac * (lerpNXNext - lerpNX);
        float lerpNYNext = ny01 + (normalsY[x + 1][y + 1] - ny01) * xFrac;
        float lerpNY = normalY + (normalsY[x + 1][y] - normalY) * xFrac;
        normalY = lerpNY + (lerpNYNext - lerpNY) * yFrac;
        int smoothA = getSmoothedHeight(vx, colorSW, colorSE);
        int smoothB = getSmoothedHeight(vx, colorNW, colorNE);
        vertexColor = getSmoothedHeight(vy, smoothA, smoothB);
    }
    int yFine = vy + (y << 7);
    int height = interpolateHeight(vx, y, heights, x, vy);
    int xFine = (x << 7) + vx;
    return glTile->addVertex(xFine, height, yFine, normalX, normalZ, normalY, isBlendVertex ? vertexColor & -256 : vertexColor, underwaterHeights == nullptr ? 0.0f : (float)(height - interpolateHeight(vx, y, underwaterHeights, x, vy)) / depthScale);
}

int SceneGraph::interpolateHeight(int xFrac, int y, jvm::JArray<jvm::JArray<int> > heights, int x, int yFrac) {
    int xLerp = (xFrac * heights[x + 1][y] + (128 - xFrac) * heights[x][y]) >> 7;
    int xLerpNext = (heights[x][y + 1] * (128 - xFrac) + heights[x + 1][y + 1] * xFrac) >> 7;
    return (xLerp * (128 - yFrac) + yFrac * xLerpNext) >> 7;
}

int SceneGraph::getSmoothedHeight(int frac, int colorA, int colorB) {
    if (colorA == colorB) {
        return colorA;
    } else {
        int invFrac = 128 - frac;
        int highBits = (frac * ((jvm::iushr(colorB, 7)) & 0x1FE01FE) + invFrac * ((jvm::iushr(colorA, 7)) & 0x1FE01FE)) & -16711936;
        int lowBits = (invFrac * (colorA & 0xFF00FF) + (colorB & 0xFF00FF) * frac) & -16711936;
        return highBits + (lowBits >> 7);
    }
}

void SceneGraph::clearTerrainRegion(int level, int x, int y, int width, int height) {
    int i = 0;
    int j = 0;
    for (i = x; i <= width + x; i++) {
        for (j = y; j <= height + y; j++) {
            if (j >= 0 && j < 104 && i >= 0 && i < 104) {
                shadowmap[level][j][i] = (int8_t)127;
            }
        }
    }
    for (i = x; i < width + x; i++) {
        for (j = y; j < y + height; j++) {
            if (j >= 0 && j < 104 && i >= 0 && i < 104) {
                tileHeights[level][j][i] = level <= 0 ? 0 : tileHeights[level - 1][j][i];
            }
        }
    }
    if (y > 0 && y < 104) {
        for (i = x + 1; i < x + width; i++) {
            if (i >= 0 && i < 104) {
                tileHeights[level][y][i] = tileHeights[level][y - 1][i];
            }
        }
    }
    if (x > 0 && x < 104) {
        for (i = y + 1; i < y + height; i++) {
            if (i >= 0 && i < 104) {
                tileHeights[level][i][x] = tileHeights[level][i][x - 1];
            }
        }
    }
    if ((y < 0) || (x < 0) || (y >= 104) || (x >= 104)) {
        return;
    }
    if (level == 0) {
        if (y > 0 && SceneGraph::tileHeights[level][y - 1][x] != 0) {
            tileHeights[level][y][x] = tileHeights[level][y - 1][x];
        } else if (x > 0 && SceneGraph::tileHeights[level][y][x - 1] != 0) {
            tileHeights[level][y][x] = tileHeights[level][y][x - 1];
        } else if (y > 0 && x > 0 && SceneGraph::tileHeights[level][y - 1][x - 1] != 0) {
            tileHeights[level][y][x] = tileHeights[level][y - 1][x - 1];
        }
    } else if (y > 0 && SceneGraph::tileHeights[level - 1][y - 1][x] != tileHeights[level][y - 1][x]) {
        tileHeights[level][y][x] = tileHeights[level][y - 1][x];
    } else if (x > 0 && SceneGraph::tileHeights[level][y][x - 1] != tileHeights[level - 1][y][x - 1]) {
        tileHeights[level][y][x] = tileHeights[level][y][x - 1];
    } else if (y > 0 && x > 0 && SceneGraph::tileHeights[level][y - 1][x - 1] != tileHeights[level - 1][y - 1][x - 1]) {
        tileHeights[level][y][x] = tileHeights[level][y - 1][x - 1];
    }
}

void SceneGraph::readTerrain(jvm::JArray<jvm::Ref<CollisionMap> > collisionMaps, bool underwater, int baseX, int baseY, int tileX, int tileY, jvm::JArray<int8_t> src) {
    int x = 0;
    int y = 0;
    if (!underwater) {
        for (int level = 0; level < 4; level++) {
            for (x = 0; x < 64; x++) {
                for (y = 0; y < 64; y++) {
                    if (tileX + x > 0 && x + tileX < 103 && baseY + y > 0 && y + baseY < 103) {
                        collisionMaps[level]->flags[x + tileX][baseY + y] &= -16777217;
                    }
                }
            }
        }
    }
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(src);
    int8_t levelCount = 0;
    if (underwater) {
        levelCount = (int8_t)1;
    } else {
        levelCount = (int8_t)4;
    }
    int z = 0;
    for (x = 0; x < levelCount; x++) {
        for (y = 0; y < 64; y++) {
            for (z = 0; z < 64; z++) {
                readTile(baseX, tileY, underwater, buffer, z + baseY, tileX + y, 0, x);
            }
        }
    }
    bool hasOcclusion = false;
    int startX = 0;
    int endX = 0;
    int startY = 0;
    int endY = 0;
    while (buffer->offset < buffer->data.length()) {
        y = buffer->g1();
        if (y != 129) {
            buffer->offset--;
            break;
        }
        for (z = 0; z < 4; z++) {
            int8_t occlusionType = buffer->g1b();
            if (occlusionType == 0) {
                startX = tileX;
                if (tileX < 0) {
                    startX = 0;
                } else if (tileX >= 104) {
                    startX = 104;
                }
                startY = baseY;
                if (baseY < 0) {
                    startY = 0;
                } else if (baseY >= 104) {
                    startY = 104;
                }
                endX = tileX + 64;
                endY = baseY + 64;
                if (endY < 0) {
                    endY = 0;
                } else if (endY >= 104) {
                    endY = 104;
                }
                if (endX < 0) {
                    endX = 0;
                } else if (endX >= 104) {
                    endX = 104;
                }
                while (startX < endX) {
                    while (startY < endY) {
                        occlusionHeights[z][startX][startY] = (int8_t)0;
                        startY++;
                    }
                    startX++;
                }
            } else if (occlusionType == 1) {
                for (startX = 0; startX < 64; startX += 4) {
                    for (endX = 0; endX < 64; endX += 4) {
                        int8_t heightVal = buffer->g1b();
                        for (endY = startX + tileX; endY < tileX + startX + 4; endY++) {
                            for (int py = baseY + endX; py < baseY + endX + 4; py++) {
                                if (endY >= 0 && endY < 104 && py >= 0 && py < 104) {
                                    occlusionHeights[z][endY][py] = heightVal;
                                }
                            }
                        }
                    }
                }
            } else if (occlusionType == 2 && z > 0) {
                endX = tileX + 64;
                startY = baseY;
                endY = baseY + 64;
                if (endX < 0) {
                    endX = 0;
                } else if (endX >= 104) {
                    endX = 104;
                }
                if (baseY < 0) {
                    startY = 0;
                } else if (baseY >= 104) {
                    startY = 104;
                }
                if (endY < 0) {
                    endY = 0;
                } else if (endY >= 104) {
                    endY = 104;
                }
                startX = tileX;
                if (tileX < 0) {
                    startX = 0;
                } else if (tileX >= 104) {
                    startX = 104;
                }
                while (endX > startX) {
                    while (startY < endY) {
                        occlusionHeights[z][startX][startY] = occlusionHeights[z - 1][startX][startY];
                        startY++;
                    }
                    startX++;
                }
            }
        }
        hasOcclusion = true;
    }
    int count = 0;
    if (GlRenderer::enabled && !underwater) {
        jvm::Ref<Environment> environment = nullptr;
        while (true) {
            do {
                {
                    while (buffer->offset < buffer->data.length()) {
                        z = buffer->g1();
                        if (z != 0) {
                            if (z != 1) {
                                throw jvm::IllegalStateException();
                            }
                            count = buffer->g1();
                            goto readEntry_continue2;
                        }
                        environment = jvm::jnew<Environment>(buffer);
                    }
                    if (environment == nullptr) {
                        environment = jvm::jnew<Environment>();
                    }
                    for (z = 0; z < 8; z++) {
                        for (count = 0; count < 8; count++) {
                            startX = z + (tileX >> 3);
                            endX = (baseY >> 3) + count;
                            if (startX >= 0 && startX < 13 && endX >= 0 && endX < 13) {
                                FogManager::chunksAtmosphere[startX][endX] = environment;
                            }
                        }
                    }
                    goto parseEnvironment_break1;
                }
                readEntry_continue2:;
            } while (count <= 0);
            int regionX = (tileX + Camera::originX) >> 6;
            int regionY = (baseY + Camera::originY) >> 6;
            int regionId = (regionX << 8) + regionY;
            for (startX = 0; startX < count; startX++) {
                jvm::Ref<Light> lightObj = jvm::jnew<Light>(buffer);
                if (lightObj->animationPreset == 31) {
                    jvm::Ref<LightType> lightType = LightTypeList::get(buffer->g2());
                    lightObj->setFlickerParams(lightType->flickerType, lightType->flickerSpeed, lightType->alphaMin, lightType->alphaMax);
                }
                lightObj->matchesStaticLightOverride = LightingManager::matchesStaticLightOverride(regionId, lightObj->x, lightObj->y, lightObj->level);
                lightObj->y += baseY << 7;
                lightObj->x += tileX << 7;
                endY = lightObj->y >> 7;
                startY = lightObj->x >> 7;
                if (startY >= 0 && endY >= 0 && startY < 104 && endY < 104) {
                    lightObj->onBridge = (renderFlags[1][startY][endY] & 0x2) != 0;
                    lightObj->y = tileHeights[lightObj->level][startY][endY] - lightObj->y;
                    LightingManager::addLight(lightObj);
                }
            }
        }
        parseEnvironment_break1:;
    }
    if (hasOcclusion) {
        return;
    }
    for (y = 0; y < 4; y++) {
        for (z = 0; z < 16; z++) {
            for (count = 0; count < 16; count++) {
                startX = (tileX >> 2) + z;
                endX = count + (baseY >> 2);
                if (startX >= 0 && startX < 26 && endX >= 0 && endX < 26) {
                    occlusionHeights[y][startX][endX] = (int8_t)0;
                }
            }
        }
    }
}

void SceneGraph::readDynamicTerrain(int rotation, int tileX, int level, jvm::JArray<jvm::Ref<CollisionMap> > collisionMaps, int tileY, jvm::JArray<int8_t> src, int srcLevel, int srcChunkY, int srcChunkX, bool underwater) {
    int j = 0;
    if (!underwater) {
        for (int i = 0; i < 8; i++) {
            for (j = 0; j < 8; j++) {
                if (tileX + i > 0 && i + tileX < 103 && j + tileY > 0 && tileY + j < 103) {
                    collisionMaps[level]->flags[i + tileX][j + tileY] &= -16777217;
                }
            }
        }
    }
    int8_t levelCount = 0;
    if (underwater) {
        levelCount = (int8_t)1;
    } else {
        levelCount = (int8_t)4;
    }
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(src);
    int k = 0;
    int l = 0;
    for (j = 0; j < levelCount; j++) {
        for (k = 0; k < 64; k++) {
            for (l = 0; l < 64; l++) {
                if (srcLevel == j && srcChunkX <= k && srcChunkX + 8 > k && srcChunkY <= l && l < srcChunkY + 8) {
                    readTile(0, 0, underwater, buffer, SceneGraph::rotateY(rotation, k & 0x7, l & 0x7) + tileY, SceneGraph::rotateX(rotation, l & 0x7, k & 0x7) + tileX, rotation, level);
                } else {
                    readTile(0, 0, underwater, buffer, -1, -1, 0, 0);
                }
            }
        }
    }
    int ix = 0;
    int tx = 0;
    int px = 0;
    int py = 0;
    int rx = 0;
    while (buffer->data.length() > buffer->offset) {
        k = buffer->g1();
        if (k != 129) {
            buffer->offset--;
            break;
        }
        for (l = 0; l < 4; l++) {
            int8_t occType = buffer->g1b();
            int endX = 0;
            if (occType == 0) {
                if (l <= srcLevel) {
                    endX = tileX + 7;
                    ix = tileX;
                    px = tileY + 7;
                    if (px < 0) {
                        px = 0;
                    } else if (px >= 104) {
                        px = 104;
                    }
                    if (endX < 0) {
                        endX = 0;
                    } else if (endX >= 104) {
                        endX = 104;
                    }
                    tx = tileY;
                    if (tileY < 0) {
                        tx = 0;
                    } else if (tileY >= 104) {
                        tx = 104;
                    }
                    if (tileX < 0) {
                        ix = 0;
                    } else if (tileX >= 104) {
                        ix = 104;
                    }
                    while (endX > ix) {
                        while (tx < px) {
                            occlusionHeights[level][ix][tx] = (int8_t)0;
                            tx++;
                        }
                        ix++;
                    }
                }
            } else if (occType == 1) {
                for (ix = 0; ix < 64; ix += 4) {
                    for (endX = 0; endX < 64; endX += 4) {
                        int8_t occHeight = buffer->g1b();
                        if (l <= srcLevel) {
                            for (px = ix; px < ix + 4; px++) {
                                for (py = endX; py < endX + 4; py++) {
                                    if (px >= srcChunkX && px < srcChunkX + 8 && py >= srcChunkY && srcChunkY + 8 > srcChunkY) {
                                        rx = tileX + SceneGraph::rotateX(rotation, py & 0x7, px & 0x7);
                                        int ry = SceneGraph::rotateY(rotation, px & 0x7, py & 0x7) + tileY;
                                        if (rx >= 0 && rx < 104 && ry >= 0 && ry < 104) {
                                            occlusionHeights[level][rx][ry] = occHeight;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            } else if (occType == 2) {
            }
        }
    }
    int lightCount = 0;
    if (GlRenderer::enabled && !underwater) {
        jvm::Ref<Environment> environment = nullptr;
        while (true) {
            do {
                {
                    while (buffer->data.length() > buffer->offset) {
                        l = buffer->g1();
                        if (l != 0) {
                            if (l != 1) {
                                throw jvm::IllegalStateException();
                            }
                            lightCount = buffer->g1();
                            goto readEntry_continue2;
                        }
                        environment = jvm::jnew<Environment>(buffer);
                    }
                    if (environment == nullptr) {
                        environment = jvm::jnew<Environment>();
                    }
                    FogManager::chunksAtmosphere[tileX >> 3][tileY >> 3] = environment;
                    goto parseEnvironment_break1;
                }
                readEntry_continue2:;
            } while (lightCount <= 0);
            for (ix = 0; ix < lightCount; ix++) {
                jvm::Ref<Light> lightObj = jvm::jnew<Light>(buffer);
                if (lightObj->animationPreset == 31) {
                    jvm::Ref<LightType> lightType = LightTypeList::get(buffer->g2());
                    lightObj->setFlickerParams(lightType->flickerType, lightType->flickerSpeed, lightType->alphaMin, lightType->alphaMax);
                }
                tx = lightObj->x >> 7;
                px = lightObj->y >> 7;
                if (srcLevel == lightObj->level && tx >= srcChunkX && srcChunkX + 8 > tx && srcChunkY <= px && srcChunkY + 8 > px) {
                    py = rotateXFine(rotation, lightObj->x & 0x3FF, lightObj->y & 0x3FF) + (tileX << 7);
                    rx = rotateYFine(lightObj->x & 0x3FF, rotation, lightObj->y & 0x3FF) + (tileY << 7);
                    lightObj->x = py;
                    lightObj->y = rx;
                    tx = lightObj->x >> 7;
                    px = lightObj->y >> 7;
                    if (tx >= 0 && px >= 0 && tx < 104 && px < 104) {
                        lightObj->onBridge = (renderFlags[1][tx][px] & 0x2) != 0;
                        lightObj->y = tileHeights[lightObj->level][tx][px] - lightObj->y;
                        LightingManager::addLight(lightObj);
                    }
                }
            }
        }
        parseEnvironment_break1:;
    }
    k = tileX + 7;
    l = tileY + 7;
    for (lightCount = tileX; lightCount < k; lightCount++) {
        for (ix = tileY; ix < l; ix++) {
            occlusionHeights[level][lightCount][ix] = (int8_t)0;
        }
    }
}

int SceneGraph::rotateX(int rotation, int y, int x) {
    int angle = rotation & 0x3;
    if (angle == 0) {
        return x;
    } else if (angle == 1) {
        return y;
    } else if (angle == 2) {
        return 7 - x;
    } else {
        return 7 - y;
    }
}

int SceneGraph::rotateY(int rotation, int x, int y) {
    int angle = rotation & 0x3;
    if (angle == 0) {
        return y;
    } else if (angle == 1) {
        return 7 - x;
    } else if (angle == 2) {
        return 7 - y;
    } else {
        return x;
    }
}

int SceneGraph::rotateXFine(int rotation, int x, int y) {
    int angle = rotation & 0x3;
    if (angle == 0) {
        return x;
    } else if (angle == 1) {
        return y;
    } else if (angle == 2) {
        return 1023 - x;
    } else {
        return 1023 - y;
    }
}

int SceneGraph::rotateYFine(int x, int rotation, int y) {
    int angle = rotation & 0x3;
    if (angle == 0) {
        return y;
    } else if (angle == 1) {
        return 1023 - x;
    } else if (angle == 2) {
        return 1023 - y;
    } else {
        return x;
    }
}

// static initializers, in Java's textual order
void SceneGraph::clinit() {
    renderFlags = jvm::newArray3D<int8_t>(4, 104, 104);
    objStacks = jvm::newArray3D<jvm::Ref<LinkedList> >(4, 104, 104);
    WALL_DECO_ROT_SIZE_Y_DIR = jvm::JArray<int>{0, -1, 0, 1};
    WALL_OFFSET_Y = jvm::JArray<int>{-1, -1, 1, 1};
    WALL_OFFSET_X = jvm::JArray<int>{1, -1, -1, 1};
    WALL_ROTATION_TYPE1 = jvm::JArray<int>{1, 2, 4, 8};
    WALL_DRAW_FLAGS = jvm::JArray<int>{76, 8, 137, 4, 0, 1, 38, 2, 19};
    projectiles = jvm::jnew<LinkedList>();
    spotanims = jvm::jnew<LinkedList>();
    OVERLAY_SHAPE_VERTICES = jvm::JArray<jvm::JArray<int> >{jvm::JArray<int>(0), jvm::JArray<int>{128, 0, 128, 128, 0, 128}, jvm::JArray<int>{0, 0, 128, 0, 128, 128, 64, 128},
        jvm::JArray<int>{0, 128, 0, 0, 128, 0, 64, 128}, jvm::JArray<int>{0, 0, 64, 128, 0, 128}, jvm::JArray<int>{128, 128, 64, 128, 128, 0},
        jvm::JArray<int>{64, 0, 128, 0, 128, 128, 64, 128}, jvm::JArray<int>{128, 0, 128, 128, 0, 128, 0, 64, 64, 0},
        jvm::JArray<int>{0, 0, 64, 0, 0, 64}, jvm::JArray<int>{0, 0, 128, 0, 128, 128, 64, 96, 32, 64}, jvm::JArray<int>{0, 128, 0, 0, 32, 64, 64, 96, 128, 128},
        jvm::JArray<int>{0, 128, 0, 0, 32, 32, 96, 32, 128, 0, 128, 128}};
    WALL_DECO_ROT_SIZE_X_DIR = jvm::JArray<int>{1, 0, -1, 0};
    WALL_SCENERY_DIR_TYPE1 = jvm::JArray<int>{0, 0, 2, 0, 0, 2, 1, 1, 0};
    WALL_SCENERY_DIR_TYPE2 = jvm::JArray<int>{2, 0, 0, 2, 0, 0, 0, 4, 4};
    WALL_SCENERY_DIR_TYPE3 = jvm::JArray<int>{0, 4, 4, 8, 0, 0, 8, 0, 0};
    WALL_SCENERY_DIR_TYPE4 = jvm::JArray<int>{1, 1, 0, 0, 0, 8, 0, 0, 8};
    WALL_UNCULL_FLAGS = jvm::JArray<int>{160, 192, 80, 96, 0, 144, 80, 48, 160};
    WALL_VISIBILITY_FLAGS = jvm::JArray<int>{19, 55, 38, 155, 255, 110, 137, 205, 76};
    OVERLAY_TRIANGLE_FLAGS = jvm::JArray<jvm::JArray<bool> >{jvm::JArray<bool>(0), jvm::JArray<bool>{true, false, true}, jvm::JArray<bool>{true, false, false, true},
        jvm::JArray<bool>{false, false, true, true}, jvm::JArray<bool>{true, true, false}, jvm::JArray<bool>{false, true, true},
        jvm::JArray<bool>{true, false, false, true}, jvm::JArray<bool>{false, false, false, true, true},
        jvm::JArray<bool>{false, true, true}, jvm::JArray<bool>{true, false, true, true, true}, jvm::JArray<bool>{false, true, true, true, true},
        jvm::JArray<bool>{false, true, true, true, true, false}};
    projectedX = jvm::JArray<int>(6);
    screenY = jvm::JArray<int>(6);
    screenX = jvm::JArray<int>(6);
    projectedZ = jvm::JArray<int>(6);
    projectedY = jvm::JArray<int>(6);
    tileQueue = jvm::jnew<LinkedList>();
    UNDERLAY_SHAPE_VERTICES = jvm::JArray<jvm::JArray<int> >{jvm::JArray<int>{0, 128, 0, 0, 128, 0, 128, 128}, jvm::JArray<int>{0, 128, 0, 0, 128, 0}, jvm::JArray<int>{0, 0, 64, 128, 0, 128},
        jvm::JArray<int>{128, 128, 64, 128, 128, 0}, jvm::JArray<int>{0, 0, 128, 0, 128, 128, 64, 128}, jvm::JArray<int>{0, 128, 0, 0, 128, 0, 64, 128},
        jvm::JArray<int>{64, 128, 0, 128, 0, 0, 64, 0}, jvm::JArray<int>{0, 0, 64, 0, 0, 64}, jvm::JArray<int>{128, 0, 128, 128, 0, 128, 0, 64, 64, 0},
        jvm::JArray<int>{0, 128, 0, 0, 32, 64, 64, 96, 128, 128}, jvm::JArray<int>{0, 0, 128, 0, 128, 128, 64, 96, 32, 64},
        jvm::JArray<int>{0, 0, 128, 0, 96, 32, 32, 32}};
    SHAPE_BLEND_VERTEX_COUNT = jvm::JArray<int>{0, 2, 2, 2, 1, 1, 2, 2, 1, 3, 1, 1};
    overlayEdgeLookup = jvm::JArray<int>{1, 1, 1, 1, 4, 1, 1, 5, 6, 1, 5, 0, 7, 0, 4, 1, 7, 2, 1, 1, 6, 1, 1, 3, 6, 1, 7, 0, 0, 6, 7, 0, 1, 7,
        6, 1, 1, 1, 5, 4, 3, 2, 1, 1, 0, 4, 1, 5};
    tileEdgeMasks = jvm::JArray<jvm::JArray<bool> >{jvm::JArray<bool>{true, true, true}, jvm::JArray<bool>{false, false}, jvm::JArray<bool>{false, true},
        jvm::JArray<bool>{true, false}, jvm::JArray<bool>{false, true, true}, jvm::JArray<bool>{true, false, true},
        jvm::JArray<bool>{false, true, false}, jvm::JArray<bool>{true, false, false}};
    lightnessJitter = jvm::d2i((jvm::mathRandom() * 17.0)) - 8;
    hueJitter = jvm::d2i((jvm::mathRandom() * 33.0)) - 16;
}

} // namespace rt4
