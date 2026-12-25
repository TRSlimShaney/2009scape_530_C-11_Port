// rt4/SceneGraph.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- SceneGraph ------------------------------------------------------------

jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > SceneGraph::renderFlags;
jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<LinkedList> > > > SceneGraph::objStacks;
jvm::JArray<jint> SceneGraph::WALL_DECO_ROT_SIZE_Y_DIR;
jvm::JArray<jint> SceneGraph::WALL_OFFSET_Y;
jvm::JArray<jint> SceneGraph::WALL_OFFSET_X;
jvm::JArray<jint> SceneGraph::WALL_ROTATION_TYPE1;
jvm::JArray<jint> SceneGraph::WALL_DRAW_FLAGS;
jvm::Ref<LinkedList> SceneGraph::projectiles;
jvm::Ref<LinkedList> SceneGraph::spotanims;
jvm::JArray<jvm::JArray<jint> > SceneGraph::OVERLAY_SHAPE_VERTICES;
jvm::JArray<jint> SceneGraph::WALL_DECO_ROT_SIZE_X_DIR;
jvm::JArray<jint> SceneGraph::WALL_SCENERY_DIR_TYPE1;
jvm::JArray<jint> SceneGraph::WALL_SCENERY_DIR_TYPE2;
jvm::JArray<jint> SceneGraph::WALL_SCENERY_DIR_TYPE3;
jvm::JArray<jint> SceneGraph::WALL_SCENERY_DIR_TYPE4;
jvm::JArray<jint> SceneGraph::WALL_UNCULL_FLAGS;
jvm::JArray<jint> SceneGraph::WALL_VISIBILITY_FLAGS;
jvm::JArray<jvm::JArray<jboolean> > SceneGraph::OVERLAY_TRIANGLE_FLAGS;
jvm::JArray<jint> SceneGraph::projectedX;
jvm::JArray<jint> SceneGraph::screenY;
jvm::JArray<jint> SceneGraph::screenX;
jvm::JArray<jint> SceneGraph::projectedZ;
jvm::JArray<jint> SceneGraph::projectedY;
jvm::Ref<LinkedList> SceneGraph::tileQueue;
jvm::JArray<jvm::JArray<jint> > SceneGraph::UNDERLAY_SHAPE_VERTICES;
jvm::JArray<jint> SceneGraph::SHAPE_BLEND_VERTEX_COUNT;
jvm::JArray<jint> SceneGraph::overlayEdgeLookup;
jvm::JArray<jvm::JArray<jboolean> > SceneGraph::tileEdgeMasks;
jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > SceneGraph::tiles;
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > SceneGraph::tileHeights;
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > SceneGraph::surfaceTileHeights;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > SceneGraph::tileOverlays;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > SceneGraph::tileShapes;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > SceneGraph::tileAngles;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > SceneGraph::tileUnderlays;
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > SceneGraph::occludeFlags;
jvm::JArray<jint> SceneGraph::rowCount;
jint SceneGraph::firstVisibleLevel = 99;
jvm::JArray<jint> SceneGraph::rowChroma;
jvm::JArray<jint> SceneGraph::rowSaturation;
jvm::JArray<jint> SceneGraph::rowWeightedHue;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > SceneGraph::shadowmap;
jvm::JArray<jint> SceneGraph::rowLightness;
jvm::JArray<jvm::Ref<Occluder> > SceneGraph::activeOccluders;
jint SceneGraph::activeOccluderCount = 0;
jint SceneGraph::sceneryLen = 0;
jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > SceneGraph::surfaceGroundTiles;
jvm::JArray<jvm::JArray<jvm::Ref<GlTile> > > SceneGraph::surfaceHdTiles;
jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > SceneGraph::underWaterGroundTiles;
jvm::JArray<jvm::JArray<jvm::Ref<GlTile> > > SceneGraph::underWaterHdTiles;
jvm::JArray<jvm::Ref<Occluder> > SceneGraph::occluders;
jint SceneGraph::width;
jint SceneGraph::length;
jint SceneGraph::occluderCount;
jvm::JArray<jvm::Ref<Scenery> > SceneGraph::scenery;
jvm::JArray<jvm::Ref<Scenery> > SceneGraph::sceneryBuffer;
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > SceneGraph::underwaterTileHeights;
jvm::JArray<jvm::JArray<jvm::Ref<GlTile> > > SceneGraph::underwaterHdTiles;
jint SceneGraph::levels;
jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > SceneGraph::occlusionHeights;
jint SceneGraph::visibility;
jvm::JArray<jvm::JArray<jint> > SceneGraph::tileWaterData;
jvm::JArray<jvm::JArray<jvm::JArray<jint> > > SceneGraph::occlusionCache;
jvm::JArray<jvm::JArray<jboolean> > SceneGraph::visibleTiles;
jvm::JArray<jvm::JArray<jboolean> > SceneGraph::visibilityPoints;
jint SceneGraph::currentChunkY;
jint SceneGraph::currentChunkX;
jint SceneGraph::lightnessJitter;
jint SceneGraph::hueJitter;
jint SceneGraph::cameraY;
jint SceneGraph::cameraTileY;
jint SceneGraph::sinYaw;
jint SceneGraph::lastUnderwaterFogRange = -1;
jvm::JArray<jint> SceneGraph::roofGroupMaxHeight;
jint SceneGraph::cosPitch;
jint SceneGraph::lastUnderwaterColor = -1;
jint SceneGraph::sinPitch;
jvm::JArray<jint> SceneGraph::roofGroupMinX;
jvm::JArray<jint> SceneGraph::roofGroupMaxZ;
jvm::JArray<jint> SceneGraph::roofGroupMinZ;
jvm::JArray<jint> SceneGraph::roofGroupMaxX;
jint SceneGraph::cameraZ;
jint SceneGraph::cameraTileX;
jint SceneGraph::cameraX;
jint SceneGraph::startLevel = 0;
jint SceneGraph::drawCycle;
jint SceneGraph::visibleTileCount = 0;
jboolean SceneGraph::levelsHidden = false;
jint SceneGraph::cosYaw;
jboolean SceneGraph::dynamicMapRegion = false;
jint SceneGraph::centralZoneX;
jint SceneGraph::centralZoneY;
jint SceneGraph::centralPlane = 0;

SceneGraph::SceneGraph() {
}

SceneGraph::~SceneGraph() {
}

// client!km.f (I)Z
jboolean SceneGraph::allLevelsAreVisible() {
    return GlRenderer::enabled || Preferences::allLevelsVisible;
}

// client!ql.a (IIII)I
jint SceneGraph::getTileHeight(jint level, jint xFine, jint yFine) {
    if (SceneGraph::tileHeights == nullptr) {
        return 0;
    }
    jint x = xFine >> 7;
    jint y = yFine >> 7;
    if ((x < 0) || (y < 0) || (x > 103) || (y > 103)) {
        return 0;
    }
    jint xFine2 = xFine & 0x7F;
    jint yFine2 = yFine & 0x7F;
    jint virtualLevel = level;
    if (level < 3 && (SceneGraph::renderFlags[1][x][y] & 0x2) == 2) {
        virtualLevel = level + 1;
    }
    jint heightZ0 = (xFine2 * SceneGraph::tileHeights[virtualLevel][x + 1][y + 1] + SceneGraph::tileHeights[virtualLevel][x][y + 1] * (128 - xFine2)) >> 7;
    jint heightZ1 = (xFine2 * SceneGraph::tileHeights[virtualLevel][x + 1][y] + (128 - xFine2) * SceneGraph::tileHeights[virtualLevel][x][y]) >> 7;
    return (yFine2 * heightZ0 + (128 - yFine2) * heightZ1) >> 7;
}

// client!ih.a (III)Lclient!jh;
jvm::Ref<Wall> SceneGraph::removeWall(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<Wall> wall = tile->wall;
        tile->wall = nullptr;
        return wall;
    }
}

// client!fc.a ()V
void SceneGraph::clear() {
    jint i = 0;
    jint x = 0;
    jint y = 0;
    if (SceneGraph::surfaceGroundTiles != nullptr) {
        for (i = 0; i < SceneGraph::surfaceGroundTiles.length(); i++) {
            for (x = 0; x < SceneGraph::width; x++) {
                for (y = 0; y < SceneGraph::length; y++) {
                    SceneGraph::surfaceGroundTiles[i][x][y] = nullptr;
                }
            }
        }
    }
    SceneGraph::surfaceHdTiles = nullptr;
    if (SceneGraph::underWaterGroundTiles != nullptr) {
        for (i = 0; i < SceneGraph::underWaterGroundTiles.length(); i++) {
            for (x = 0; x < SceneGraph::width; x++) {
                for (y = 0; y < SceneGraph::length; y++) {
                    SceneGraph::underWaterGroundTiles[i][x][y] = nullptr;
                }
            }
        }
    }
    SceneGraph::underWaterHdTiles = nullptr;
    SceneGraph::occluderCount = 0;
    if (SceneGraph::occluders != nullptr) {
        for (i = 0; i < SceneGraph::occluderCount; i++) {
            SceneGraph::occluders[i] = nullptr;
        }
    }
    if (SceneGraph::scenery != nullptr) {
        for (i = 0; i < SceneGraph::sceneryLen; i++) {
            SceneGraph::scenery[i] = nullptr;
        }
        SceneGraph::sceneryLen = 0;
    }
    if (SceneGraph::sceneryBuffer != nullptr) {
        for (i = 0; i < SceneGraph::sceneryBuffer.length(); i++) {
            SceneGraph::sceneryBuffer[i] = nullptr;
        }
    }
}

// client!vf.a (III)Lclient!jh;
jvm::Ref<Wall> SceneGraph::getWall(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    return tile == nullptr ? jvm::Ref<Wall>() : tile->wall;
}

// client!gj.a (III)Lclient!df;
jvm::Ref<WallDecor> SceneGraph::getWallDecor(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    return tile == nullptr ? jvm::Ref<WallDecor>() : tile->wallDecor;
}

// client!kf.b (III)Lclient!ec;
jvm::Ref<Scenery> SceneGraph::getScenery(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    }
    for (jint i = 0; i < tile->sceneryLen; i++) {
        jvm::Ref<Scenery> scenery = tile->scenery[i];
        if (((scenery->key >> 29) & INT64_C(3)) == INT64_C(2) && scenery->xMin == x && scenery->yMin == y) {
            return scenery;
        }
    }
    return nullptr;
}

// client!wa.a (III)Lclient!bm;
jvm::Ref<GroundDecor> SceneGraph::getGroundDecor(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    return (tile == nullptr) || (tile->groundDecor == nullptr) ? jvm::Ref<GroundDecor>() : tile->groundDecor;
}

// client!v.a (IIIJ)Z
jboolean SceneGraph::isLocValid(jint level, jint x, jint y, jlong key) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    if (tile == nullptr) {
        return false;
    } else if (tile->wall != nullptr && tile->wall->key == key) {
        return true;
    } else if (tile->wallDecor != nullptr && tile->wallDecor->key == key) {
        return true;
    } else if (tile->groundDecor != nullptr && tile->groundDecor->key == key) {
        return true;
    } else {
        for (jint i = 0; i < tile->sceneryLen; i++) {
            if (tile->scenery[i]->key == key) {
                return true;
            }
        }
        return false;
    }
}

// client!pl.a (ZI)V
void SceneGraph::load(jboolean underwater) {
    SceneGraph::rowWeightedHue = jvm::JArray<jint>(104);
    SceneGraph::rowSaturation = jvm::JArray<jint>(104);
    SceneGraph::firstVisibleLevel = 99;
    SceneGraph::rowChroma = jvm::JArray<jint>(104);
    jbyte plane = 0;
    if (underwater) {
        plane = (jbyte)1;
    } else {
        plane = (jbyte)4;
    }
    SceneGraph::tileShapes = jvm::newArray3D<jbyte>(plane, 104, 104);
    SceneGraph::rowCount = jvm::JArray<jint>(104);
    SceneGraph::occludeFlags = jvm::newArray3D<jint>(plane, 105, 105);
    SceneGraph::shadowmap = jvm::newArray3D<jbyte>(plane, 105, 105);
    SceneGraph::tileOverlays = jvm::newArray3D<jbyte>(plane, 104, 104);
    SceneGraph::rowLightness = jvm::JArray<jint>(104);
    SceneGraph::tileAngles = jvm::newArray3D<jbyte>(plane, 104, 104);
    SceneGraph::tileUnderlays = jvm::newArray3D<jbyte>(plane, 104, 104);
}

// client!ib.b (I)V
void SceneGraph::unload() {
    SceneGraph::rowChroma = nullptr;
    SceneGraph::occludeFlags = nullptr;
    SceneGraph::rowCount = nullptr;
    SceneGraph::tileShapes = nullptr;
    SceneGraph::tileAngles = nullptr;
    SceneGraph::shadowmap = nullptr;
    SceneGraph::tileOverlays = nullptr;
    SceneGraph::tileUnderlays = nullptr;
    SceneGraph::rowSaturation = nullptr;
    SceneGraph::rowWeightedHue = nullptr;
    SceneGraph::rowLightness = nullptr;
}

// client!um.c (III)Z
jboolean SceneGraph::isOccluded(jint x, jint z, jint y) {
    for (jint i = 0; i < SceneGraph::activeOccluderCount; i++) {
        jvm::Borrowed<Occluder> occluder = SceneGraph::activeOccluders[i];
        jint delta = 0;
        jint boundMin1 = 0;
        jint boundMax1 = 0;
        jint boundMin2 = 0;
        jint boundMax2 = 0;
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

// client!bj.a (III)J
jlong SceneGraph::getGroundDecorKey(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    return (tile == nullptr) || (tile->groundDecor == nullptr) ? INT64_C(0) : tile->groundDecor->key;
}

// client!wj.a (Z)V
void SceneGraph::setUnderwater(jboolean underwater) {
    if (underwater) {
        SceneGraph::tiles = SceneGraph::underWaterGroundTiles;
        SceneGraph::tileHeights = SceneGraph::underwaterTileHeights;
        SceneGraph::underwaterHdTiles = SceneGraph::underWaterHdTiles;
    } else {
        SceneGraph::tiles = SceneGraph::surfaceGroundTiles;
        SceneGraph::tileHeights = SceneGraph::surfaceTileHeights;
        SceneGraph::underwaterHdTiles = SceneGraph::surfaceHdTiles;
    }
    SceneGraph::levels = SceneGraph::tiles.length();
}

// client!wj.a (IIZLclient!wa;IIBII)V
void SceneGraph::readTile(jint baseX, jint baseY, jboolean underwater, jvm::Ref<Buffer> buffer, jint y, jint x, jint angle, jint level) {
    jint opcode = 0;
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
        SceneGraph::renderFlags[level][x][y] = (jbyte)0;
    }
    while (true) {
        opcode = buffer->g1();
        if (opcode == 0) {
            if (underwater) {
                SceneGraph::tileHeights[0][x][y] = SceneGraph::surfaceTileHeights[0][x][y];
            } else if (level == 0) {
                SceneGraph::tileHeights[0][x][y] = -PerlinNoise::getTileHeight(y + baseY + 556238, baseX + x + 932731) * 8;
            } else {
                SceneGraph::tileHeights[level][x][y] = SceneGraph::tileHeights[level - 1][x][y] - 240;
            }
            break;
        }
        if (opcode == 1) {
            jint height = buffer->g1();
            if (underwater) {
                SceneGraph::tileHeights[0][x][y] = SceneGraph::surfaceTileHeights[0][x][y] + height * 8;
            } else {
                if (height == 1) {
                    height = 0;
                }
                if (level == 0) {
                    SceneGraph::tileHeights[0][x][y] = -height * 8;
                } else {
                    SceneGraph::tileHeights[level][x][y] = SceneGraph::tileHeights[level - 1][x][y] - height * 8;
                }
            }
            break;
        }
        if (opcode <= 49) {
            SceneGraph::tileOverlays[level][x][y] = buffer->g1b();
            SceneGraph::tileShapes[level][x][y] = (jbyte)((opcode - 2) / 4);
            SceneGraph::tileAngles[level][x][y] = (jbyte)((opcode + angle - 2) & 0x3);
        } else if (opcode > 81) {
            SceneGraph::tileUnderlays[level][x][y] = (jbyte)(opcode - 81);
        } else if (!underwater) {
            SceneGraph::renderFlags[level][x][y] = (jbyte)(opcode - 49);
        }
    }
}

// client!hd.a (IIIIIIII)V
void SceneGraph::addLoc(jint level, jint orientation, jint shape, jint y, jint layer, jint x, jint seqId) {
    if ((x < 0) || (y < 0) || (x >= 103) || (y >= 103)) {
        return;
    }
    jint locId = 0;
    if (layer == 0) {
        jvm::Ref<Wall> wall = SceneGraph::getWall(level, x, y);
        if (wall != nullptr) {
            locId = 2147483647 & (jint)(jvm::lushr(wall->key, 32));
            if (shape == 2) {
                wall->primary = jvm::jnew<Loc>(locId, 2, orientation + 4, level, x, y, seqId, false, wall->primary);
                wall->secondary = jvm::jnew<Loc>(locId, 2, (orientation + 1) & 0x3, level, x, y, seqId, false, wall->secondary);
            } else {
                wall->primary = jvm::jnew<Loc>(locId, shape, orientation, level, x, y, seqId, false, wall->primary);
            }
        }
    }
    if (layer == 1) {
        jvm::Ref<WallDecor> wallDecor = SceneGraph::getWallDecor(level, x, y);
        if (wallDecor != nullptr) {
            locId = (jint)(jvm::lushr(wallDecor->key, 32)) & 2147483647;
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
        jvm::Ref<Scenery> scenery = SceneGraph::getScenery(level, x, y);
        if (scenery != nullptr) {
            scenery->entity = jvm::jnew<Loc>((jint)(jvm::lushr(scenery->key, 32)) & 2147483647, shape, orientation, level, x, y, seqId, false, scenery->entity);
        }
    }
    if (layer == 3) {
        jvm::Ref<GroundDecor> groundDecor = SceneGraph::getGroundDecor(level, x, y);
        if (groundDecor != nullptr) {
            groundDecor->entity = jvm::jnew<Loc>(2147483647 & (jint)(jvm::lushr(groundDecor->key, 32)), 22, orientation, level, x, y, seqId, false, groundDecor->entity);
        }
    }
}

// client!nh.a (IIIILclient!th;JZ)V
void SceneGraph::setGroundDecor(jint level, jint x, jint y, jint zFine, jvm::Ref<Entity> entity, jlong key, jboolean flat) {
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
    if (SceneGraph::tiles[level][x][y] == nullptr) {
        SceneGraph::tiles[level][x][y] = jvm::jnew<Tile>(level, x, y);
    }
    SceneGraph::tiles[level][x][y]->groundDecor = groundDecor;
}

// client!ia.a (IB)I
jint SceneGraph::getLocCollisionMask(jint shapeRotation) {
    jint shape = shapeRotation & 0x3F;
    jint rotation = (shapeRotation >> 6) & 0x3;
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

// client!vf.a (IIIILclient!th;Lclient!th;IIJ)V
void SceneGraph::setWall(jint level, jint x, jint y, jint zFine, jvm::Ref<Entity> primary, jvm::Ref<Entity> secondary, jint primaryFlags, jint secondaryFlags, jlong key) {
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
    for (jint level0 = level; level0 >= 0; level0--) {
        if (SceneGraph::tiles[level0][x][y] == nullptr) {
            SceneGraph::tiles[level0][x][y] = jvm::jnew<Tile>(level0, x, y);
        }
    }
    SceneGraph::tiles[level][x][y]->wall = wall;
}

// client!cd.a (IIIIZ)V
void SceneGraph::init(jint tileVisibility, jboolean hasUnderWaterMap) {
    SceneGraph::width = 104;
    SceneGraph::length = 104;
    SceneGraph::visibility = tileVisibility;
    SceneGraph::surfaceGroundTiles = jvm::newArray3D<jvm::Ref<Tile>>(4, SceneGraph::width, SceneGraph::length);
    SceneGraph::surfaceTileHeights = jvm::newArray3D<jint>(4, SceneGraph::width + 1, SceneGraph::length + 1);
    if (GlRenderer::enabled) {
        SceneGraph::surfaceHdTiles = jvm::JArray<jvm::JArray<jvm::Ref<GlTile> > >(4);
    }
    if (hasUnderWaterMap) {
        SceneGraph::underWaterGroundTiles = jvm::newArray3D<jvm::Ref<Tile>>(1, SceneGraph::width, SceneGraph::length);
        SceneGraph::tileWaterData = jvm::newArray2D<jint>(SceneGraph::width, SceneGraph::length);
        SceneGraph::underwaterTileHeights = jvm::newArray3D<jint>(1, SceneGraph::width + 1, SceneGraph::length + 1);
        if (GlRenderer::enabled) {
            SceneGraph::underWaterHdTiles = jvm::JArray<jvm::JArray<jvm::Ref<GlTile> > >(1);
        }
    } else {
        SceneGraph::underWaterGroundTiles = nullptr;
        SceneGraph::tileWaterData = nullptr;
        SceneGraph::underwaterTileHeights = nullptr;
        SceneGraph::underWaterHdTiles = nullptr;
    }
    SceneGraph::setUnderwater(false);
    SceneGraph::occluders = jvm::JArray<jvm::Ref<Occluder> >(500);
    SceneGraph::occluderCount = 0;
    SceneGraph::activeOccluders = jvm::JArray<jvm::Ref<Occluder> >(500);
    SceneGraph::activeOccluderCount = 0;
    SceneGraph::occlusionCache = jvm::newArray3D<jint>(4, SceneGraph::width + 1, SceneGraph::length + 1);
    SceneGraph::scenery = jvm::JArray<jvm::Ref<Scenery> >(5000);
    SceneGraph::sceneryLen = 0;
    SceneGraph::sceneryBuffer = jvm::JArray<jvm::Ref<Scenery> >(100);
    SceneGraph::visibleTiles = jvm::newArray2D<jboolean>(SceneGraph::visibility + SceneGraph::visibility + 1, SceneGraph::visibility + SceneGraph::visibility + 1);
    SceneGraph::visibilityPoints = jvm::newArray2D<jboolean>(SceneGraph::visibility + SceneGraph::visibility + 2, SceneGraph::visibility + SceneGraph::visibility + 2);
    SceneGraph::occlusionHeights = jvm::newArray3D<jbyte>(4, SceneGraph::width, SceneGraph::length);
}

// client!vj.a (III)J
jlong SceneGraph::getWallKey(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    return (tile == nullptr) || (tile->wall == nullptr) ? INT64_C(0) : tile->wall->key;
}

// client!l.a (III)J
jlong SceneGraph::getWallDecorKey(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    return (tile == nullptr) || (tile->wallDecor == nullptr) ? INT64_C(0) : tile->wallDecor->key;
}

// client!cl.a (III)J
jlong SceneGraph::getSceneryKey(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    if (tile == nullptr) {
        return INT64_C(0);
    }
    for (jint i = 0; i < tile->sceneryLen; i++) {
        jvm::Ref<Scenery> scenery = tile->scenery[i];
        if (((scenery->key >> 29) & INT64_C(3)) == INT64_C(2) && scenery->xMin == x && scenery->yMin == y) {
            return scenery->key;
        }
    }
    return INT64_C(0);
}

// client!g.a (III)Lclient!df;
jvm::Ref<WallDecor> SceneGraph::removeWallDecor(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<WallDecor> wallDecor = tile->wallDecor;
        tile->wallDecor = nullptr;
        return wallDecor;
    }
}

// client!dk.a (III)Lclient!ec;
jvm::Ref<Scenery> SceneGraph::removeScenery(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    }
    for (jint i = 0; i < tile->sceneryLen; i++) {
        jvm::Ref<Scenery> scenery = tile->scenery[i];
        if (((scenery->key >> 29) & INT64_C(3)) == INT64_C(2) && scenery->xMin == x && scenery->yMin == y) {
            SceneGraph::removeScenery(scenery);
            return scenery;
        }
    }
    return nullptr;
}

// client!vl.a (III)Lclient!bm;
jvm::Ref<GroundDecor> SceneGraph::removeGroundDecor(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<GroundDecor> groundDecor = tile->groundDecor;
        tile->groundDecor = nullptr;
        return groundDecor;
    }
}

// client!vk.a (Lclient!ec;)V
void SceneGraph::removeScenery(jvm::Ref<Scenery> scenery) {
    for (jint x = scenery->xMin; x <= scenery->xMax; x++) {
        for (jint y = scenery->yMin; y <= scenery->yMax; y++) {
            jvm::Ref<Tile> tile = SceneGraph::tiles[scenery->level][x][y];
            if (tile != nullptr) {
                jint i = 0;
                for (i = 0; i < tile->sceneryLen; i++) {
                    if (tile->scenery[i] == scenery) {
                        tile->sceneryLen--;
                        for (jint j = i; j < tile->sceneryLen; j++) {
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

// client!di.a ([Lclient!mj;ZI)V
void SceneGraph::buildScene(jvm::JArray<jvm::Ref<CollisionMap> > collisionMaps, jboolean underwater) {
    jint level = 0;
    jint x = 0;
    if (!underwater) {
        for (level = 0; level < 4; level++) {
            for (x = 0; x < 104; x++) {
                for (jint y = 0; y < 104; y++) {
                    if ((SceneGraph::renderFlags[level][x][y] & 0x1) == 1) {
                        jint transformedLevel = level;
                        if ((SceneGraph::renderFlags[1][x][y] & 0x2) == 2) {
                            transformedLevel = level - 1;
                        }
                        if (transformedLevel >= 0) {
                            collisionMaps[transformedLevel]->flagTile(y, x);
                        }
                    }
                }
            }
        }
        SceneGraph::hueJitter += jvm::d2i((jvm::mathRandom() * 5.0)) - 2;
        if (SceneGraph::hueJitter < -16) {
            SceneGraph::hueJitter = -16;
        }
        if (SceneGraph::hueJitter > 16) {
            SceneGraph::hueJitter = 16;
        }
        SceneGraph::lightnessJitter += jvm::d2i((jvm::mathRandom() * 5.0)) - 2;
        if (SceneGraph::lightnessJitter < -8) {
            SceneGraph::lightnessJitter = -8;
        }
        if (SceneGraph::lightnessJitter > 8) {
            SceneGraph::lightnessJitter = 8;
        }
    }
    jbyte levels = 0;
    if (underwater) {
        levels = (jbyte)1;
    } else {
        levels = (jbyte)4;
    }
    level = (SceneGraph::lightnessJitter >> 2) << 10;
    jvm::JArray<jvm::JArray<jint> > underlayColors = jvm::newArray2D<jint>(104, 104);
    jvm::JArray<jvm::JArray<jint> > tileLightness = jvm::newArray2D<jint>(104, 104);
    x = SceneGraph::hueJitter >> 1;
    jint currentLevel = 0;
    jint i = 0;
    jint j = 0;
    jint k = 0;
    jint overlay = 0;
    jint m = 0;
    jint n = 0;
    jint p = 0;
    jint z = 0;
    jint q = 0;
    jint r = 0;
    jint s = 0;
    for (currentLevel = 0; currentLevel < levels; currentLevel++) {
        jvm::JArray<jvm::JArray<jbyte> > shadowData = SceneGraph::shadowmap[currentLevel];
        jint t = 0;
        jint v = 0;
        jint w = 0;
        jint u = 0;
        if (!GlRenderer::enabled) {
            i = jvm::d2i(std::sqrt(5100.0));
            j = (i * 768) >> 8;
            for (k = 1; k < 103; k++) {
                for (overlay = 1; overlay < 103; overlay++) {
                    p = SceneGraph::tileHeights[currentLevel][overlay][k + 1] - SceneGraph::tileHeights[currentLevel][overlay][k - 1];
                    n = SceneGraph::tileHeights[currentLevel][overlay + 1][k] - SceneGraph::tileHeights[currentLevel][overlay - 1][k];
                    z = jvm::d2i(std::sqrt((jdouble)(n * n + p * p + 65536)));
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
            overlay = jvm::d2i(std::sqrt((jdouble)(j * j + i * i + k * k)));
            m = (overlay * 1024) >> 8;
            for (n = 1; n < 103; n++) {
                for (p = 1; p < 103; p++) {
                    q = SceneGraph::tileHeights[currentLevel][p + 1][n] - SceneGraph::tileHeights[currentLevel][p - 1][n];
                    r = SceneGraph::tileHeights[currentLevel][p][n + 1] - SceneGraph::tileHeights[currentLevel][p][n - 1];
                    s = jvm::d2i(std::sqrt((jdouble)(q * q + r * r + 65536)));
                    t = jvm::idiv((q << 8), s);
                    u = (shadowData[p][n + 1] >> 3) + (shadowData[p][n - 1] >> 2) + (shadowData[p - 1][n] >> 2) + (shadowData[p + 1][n] >> 3) + (shadowData[p][n] >> 1);
                    v = jvm::idiv(-65536, s);
                    w = jvm::idiv((r << 8), s);
                    z = jvm::idiv((k * w + i * t + v * j), m) + 96;
                    tileLightness[p][n] = z - jvm::f2i(((jfloat)u * 1.7f));
                }
            }
        }
        for (i = 0; i < 104; i++) {
            SceneGraph::rowWeightedHue[i] = 0;
            SceneGraph::rowSaturation[i] = 0;
            SceneGraph::rowLightness[i] = 0;
            SceneGraph::rowChroma[i] = 0;
            SceneGraph::rowCount[i] = 0;
        }
        for (i = -5; i < 104; i++) {
            for (j = 0; j < 104; j++) {
                k = i + 5;
                jint unused = 0;
                if (k < 104) {
                    overlay = SceneGraph::tileUnderlays[currentLevel][k][j] & 0xFF;
                    if (overlay > 0) {
                        jvm::Ref<FluType> type = FluTypeList::get(overlay - 1);
                        SceneGraph::rowWeightedHue[j] += type->weightedHue;
                        SceneGraph::rowSaturation[j] += type->saturation;
                        SceneGraph::rowLightness[j] += type->lightness;
                        SceneGraph::rowChroma[j] += type->chroma;
                        unused = SceneGraph::rowCount[j]++;
                    }
                }
                overlay = i - 5;
                if (overlay >= 0) {
                    m = SceneGraph::tileUnderlays[currentLevel][overlay][j] & 0xFF;
                    if (m > 0) {
                        jvm::Ref<FluType> fluType2 = FluTypeList::get(m - 1);
                        SceneGraph::rowWeightedHue[j] -= fluType2->weightedHue;
                        SceneGraph::rowSaturation[j] -= fluType2->saturation;
                        SceneGraph::rowLightness[j] -= fluType2->lightness;
                        SceneGraph::rowChroma[j] -= fluType2->chroma;
                        unused = SceneGraph::rowCount[j]--;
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
                        k += SceneGraph::rowSaturation[z];
                        n += SceneGraph::rowCount[z];
                        j += SceneGraph::rowWeightedHue[z];
                        m += SceneGraph::rowChroma[z];
                        overlay += SceneGraph::rowLightness[z];
                    }
                    q = p - 5;
                    if (q >= 0) {
                        k -= SceneGraph::rowSaturation[q];
                        m -= SceneGraph::rowChroma[q];
                        j -= SceneGraph::rowWeightedHue[q];
                        n -= SceneGraph::rowCount[q];
                        overlay -= SceneGraph::rowLightness[q];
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
                    if (underwater || SceneGraph::allLevelsAreVisible() || ((SceneGraph::renderFlags[0][i][j] & 0x2) != 0) || ((SceneGraph::renderFlags[currentLevel][i][j] & 0x10) == 0 && SceneGraph::getRenderLevel(j, i, currentLevel) == SceneGraph::centralPlane)) {
                        if (SceneGraph::firstVisibleLevel > currentLevel) {
                            SceneGraph::firstVisibleLevel = currentLevel;
                        }
                        k = SceneGraph::tileUnderlays[currentLevel][i][j] & 0xFF;
                        overlay = SceneGraph::tileOverlays[currentLevel][i][j] & 0xFF;
                        if ((k > 0) || (overlay > 0)) {
                            n = SceneGraph::tileHeights[currentLevel][i + 1][j];
                            m = SceneGraph::tileHeights[currentLevel][i][j];
                            z = SceneGraph::tileHeights[currentLevel][i][j + 1];
                            p = SceneGraph::tileHeights[currentLevel][i + 1][j + 1];
                            if (currentLevel > 0) {
                                jboolean occludesUnder = (k != 0) || (SceneGraph::tileShapes[currentLevel][i][j] == 0);
                                if (overlay > 0 && !FloTypeList::get(overlay - 1)->occludeUnderlay) {
                                    occludesUnder = false;
                                }
                                if (occludesUnder && m == n && m == p && z == m) {
                                    SceneGraph::occludeFlags[currentLevel][i][j] |= 0x4;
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
                                SceneGraph::setTile(currentLevel, i, j, 0, 0, -1, m, n, p, z, ColorUtils::multiplyLightnessSafe(s, q), ColorUtils::multiplyLightnessSafe(t, q), ColorUtils::multiplyLightnessSafe(v, q), ColorUtils::multiplyLightnessSafe(w, q), 0, 0, 0, 0, r, 0);
                                if (GlRenderer::enabled && currentLevel > 0 && q != -1 && FluTypeList::get(k - 1)->blockShadow) {
                                    ShadowManager::addFloorShadow(0, 0, true, false, i, j, m - SceneGraph::tileHeights[0][i][j], -SceneGraph::tileHeights[0][i + 1][j] + n, p - SceneGraph::tileHeights[0][i + 1][j + 1], z - SceneGraph::tileHeights[0][i][j + 1]);
                                }
                                if (GlRenderer::enabled && !underwater && SceneGraph::tileWaterData != nullptr && currentLevel == 0) {
                                    for (u = i - 1; u <= i + 1; u++) {
                                        for (jint ny = j - 1; ny <= j + 1; ny++) {
                                            if (((u != i) || (j != ny)) && u >= 0 && u < 104 && ny >= 0 && ny < 104) {
                                                jint adjOverlay = SceneGraph::tileOverlays[currentLevel][u][ny] & 0xFF;
                                                if (adjOverlay != 0) {
                                                    jvm::Ref<FloType> adjFloType = FloTypeList::get(adjOverlay - 1);
                                                    if (adjFloType->texture != -1 && Rasteriser::textureProvider->getMaterialType(adjFloType->texture) == MaterialManager::WATER) {
                                                        SceneGraph::tileWaterData[i][j] = adjFloType->waterColor + (adjFloType->waterOpacity << 24);
                                                        goto tileLoop_continue1;
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            } else {
                                u = SceneGraph::tileShapes[currentLevel][i][j] + 1;
                                jbyte overlayAngle = SceneGraph::tileAngles[currentLevel][i][j];
                                jvm::Ref<FloType> overlayType = FloTypeList::get(overlay - 1);
                                jint overlayBaseColor = 0;
                                jint overlayRgb = 0;
                                jint texture = 0;
                                if (GlRenderer::enabled && !underwater && SceneGraph::tileWaterData != nullptr && currentLevel == 0) {
                                    if (overlayType->texture != -1 && Rasteriser::textureProvider->getMaterialType(overlayType->texture) == MaterialManager::WATER) {
                                        SceneGraph::tileWaterData[i][j] = (overlayType->waterOpacity << 24) + overlayType->waterColor;
                                    } else {
                                        for (texture = i - 1; texture <= i + 1; texture++) {
                                            for (overlayBaseColor = j - 1; overlayBaseColor <= j + 1; overlayBaseColor++) {
                                                if (((i != texture) || (overlayBaseColor != j)) && texture >= 0 && texture < 104 && overlayBaseColor >= 0 && overlayBaseColor < 104) {
                                                    overlayRgb = SceneGraph::tileOverlays[currentLevel][texture][overlayBaseColor] & 0xFF;
                                                    if (overlayRgb != 0) {
                                                        jvm::Ref<FloType> adjFloType2 = FloTypeList::get(overlayRgb - 1);
                                                        if (adjFloType2->texture != -1 && Rasteriser::textureProvider->getMaterialType(adjFloType2->texture) == MaterialManager::WATER) {
                                                            SceneGraph::tileWaterData[i][j] = adjFloType2->waterColor + (adjFloType2->waterOpacity << 24);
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
                                jint adjustedHsl = 0;
                                jint adjustedHue = 0;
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
                                    jint secondaryHsl = (adjustedHue & 0x380) + (((adjustedHue + level) & 0xFC00) + adjustedHsl);
                                    overlayRgb = Rasteriser::palette[ColorUtils::multiplyLightnessGrayscale(secondaryHsl, 96)];
                                }
                                SceneGraph::setTile(currentLevel, i, j, u, (jint)overlayAngle, texture, m, n, p, z, ColorUtils::multiplyLightnessSafe(s, q), ColorUtils::multiplyLightnessSafe(t, q), ColorUtils::multiplyLightnessSafe(v, q), ColorUtils::multiplyLightnessSafe(w, q), ColorUtils::multiplyLightnessGrayscale(overlayBaseColor, s), ColorUtils::multiplyLightnessGrayscale(overlayBaseColor, t), ColorUtils::multiplyLightnessGrayscale(overlayBaseColor, v), ColorUtils::multiplyLightnessGrayscale(overlayBaseColor, w), r, overlayRgb);
                                if (GlRenderer::enabled && currentLevel > 0) {
                                    ShadowManager::addFloorShadow(u, (jint)overlayAngle, (overlayBaseColor == -2) || !overlayType->castsShadow, (q == -1) || !FluTypeList::get(k - 1)->blockShadow, i, j, m - SceneGraph::tileHeights[0][i][j], n - SceneGraph::tileHeights[0][i + 1][j], p - SceneGraph::tileHeights[0][i + 1][j + 1], -SceneGraph::tileHeights[0][i][j + 1] + z);
                                }
                            }
                        }
                    }
                }
                tileLoop_continue1:;
            }
        }
        if (GlRenderer::enabled) {
            jvm::JArray<jvm::JArray<jfloat> > normalsY = jvm::newArray2D<jfloat>(105, 105);
            jvm::JArray<jvm::JArray<jint> > levelHeights = SceneGraph::tileHeights[currentLevel];
            jvm::JArray<jvm::JArray<jfloat> > normalsX = jvm::newArray2D<jfloat>(105, 105);
            jvm::JArray<jvm::JArray<jfloat> > normalsZ = jvm::newArray2D<jfloat>(105, 105);
            m = 1;
            while (true) {
                if (m > 103) {
                    jvm::JArray<jvm::Ref<GlTile> > plainTiles;
                    if (underwater) {
                        plainTiles = SceneGraph::buildGlPlainTiles(SceneGraph::renderFlags, SceneGraph::tileShapes[currentLevel], SceneGraph::tileUnderlays[currentLevel], tileLightness, normalsX, SceneGraph::tileWaterData, SceneGraph::tileOverlays[currentLevel], SceneGraph::tileAngles[currentLevel], normalsY, currentLevel, normalsZ, underlayColors, SceneGraph::tileHeights[currentLevel], SceneGraph::surfaceTileHeights[0]);
                        SceneGraph::setUnderwaterHdTiles(currentLevel, plainTiles);
                        break;
                    }
                    plainTiles = SceneGraph::buildGlPlainTiles(SceneGraph::renderFlags, SceneGraph::tileShapes[currentLevel], SceneGraph::tileUnderlays[currentLevel], tileLightness, normalsX, nullptr, SceneGraph::tileOverlays[currentLevel], SceneGraph::tileAngles[currentLevel], normalsY, currentLevel, normalsZ, underlayColors, SceneGraph::tileHeights[currentLevel], nullptr);
                    jvm::JArray<jvm::Ref<GlTile> > shapedTiles = SceneGraph::buildGlShapedTiles(normalsX, normalsY, SceneGraph::tileHeights[currentLevel], currentLevel, normalsZ, SceneGraph::tileAngles[currentLevel], tileLightness, SceneGraph::tileShapes[currentLevel], SceneGraph::tileUnderlays[currentLevel], SceneGraph::tileOverlays[currentLevel], SceneGraph::renderFlags);
                    jvm::JArray<jvm::Ref<GlTile> > allTiles = jvm::JArray<jvm::Ref<GlTile> >(plainTiles.length() + shapedTiles.length());
                    for (z = 0; z < plainTiles.length(); z++) {
                        allTiles[z] = plainTiles[z];
                    }
                    for (z = 0; z < shapedTiles.length(); z++) {
                        allTiles[plainTiles.length() + z] = shapedTiles[z];
                    }
                    SceneGraph::setUnderwaterHdTiles(currentLevel, allTiles);
                    SceneGraph::buildGlLighting(normalsZ, SceneGraph::tileUnderlays[currentLevel], SceneGraph::tileAngles[currentLevel], LightingManager::lights, currentLevel, LightingManager::lightCount, normalsX, SceneGraph::tileShapes[currentLevel], SceneGraph::tileOverlays[currentLevel], SceneGraph::tileHeights[currentLevel], normalsY);
                    break;
                }
                for (n = 1; n <= 103; n++) {
                    z = levelHeights[n][m + 1] - levelHeights[n][m - 1];
                    p = levelHeights[n + 1][m] - levelHeights[n - 1][m];
                    jfloat normalLen = (jfloat)std::sqrt((jdouble)(p * p + z * z + 65536));
                    normalsY[n][m] = (jfloat)p / normalLen;
                    normalsX[n][m] = -256.0f / normalLen;
                    normalsZ[n][m] = (jfloat)z / normalLen;
                }
                m++;
            }
        }
        SceneGraph::tileUnderlays[currentLevel] = nullptr;
        SceneGraph::tileOverlays[currentLevel] = nullptr;
        SceneGraph::tileShapes[currentLevel] = nullptr;
        SceneGraph::tileAngles[currentLevel] = nullptr;
        SceneGraph::shadowmap[currentLevel] = nullptr;
    }
    SceneGraph::mergeSceneNormals();
    if (underwater) {
        return;
    }
    jint col = 0;
    for (currentLevel = 0; currentLevel < 104; currentLevel++) {
        for (col = 0; col < 104; col++) {
            if ((SceneGraph::renderFlags[1][currentLevel][col] & 0x2) == 2) {
                SceneGraph::bridgeTile(currentLevel, col);
            }
        }
    }
    for (currentLevel = 0; currentLevel < 4; currentLevel++) {
        for (col = 0; col <= 104; col++) {
            for (i = 0; i <= 104; i++) {
                if ((SceneGraph::occludeFlags[currentLevel][i][col] & 0x1) != 0) {
                    m = currentLevel;
                    for (j = col; j > 0 && (SceneGraph::occludeFlags[currentLevel][i][j - 1] & 0x1) != 0; j--) {
                    }
                    overlay = currentLevel;
                    for (k = col; k < 104 && (SceneGraph::occludeFlags[currentLevel][i][k + 1] & 0x1) != 0; k++) {
                    }
                    while (overlay > 0) {
                        for (n = j; n <= k; n++) {
                            if ((SceneGraph::occludeFlags[overlay - 1][i][n] & 0x1) == 0) {
                                goto expandLevelDown_break3;
                            }
                        }
                        overlay--;
                    }
                    expandLevelDown_break3:;
                    while (m < 3) {
                        for (n = j; n <= k; n++) {
                            if ((SceneGraph::occludeFlags[m + 1][i][n] & 0x1) == 0) {
                                goto expandLevelUp_break4;
                            }
                        }
                        m++;
                    }
                    expandLevelUp_break4:;
                    n = (m + 1 - overlay) * (-j + (k - -1));
                    if (n >= 8) {
                        z = SceneGraph::tileHeights[m][i][j] - 240;
                        q = SceneGraph::tileHeights[overlay][i][j];
                        Occluder::add(1, i * 128, i * 128, j * 128, k * 128 + 128, z, q);
                        for (r = overlay; r <= m; r++) {
                            for (s = j; s <= k; s++) {
                                SceneGraph::occludeFlags[r][i][s] &= -2;
                            }
                        }
                    }
                }
                if ((SceneGraph::occludeFlags[currentLevel][i][col] & 0x2) != 0) {
                    for (j = i; j > 0 && (SceneGraph::occludeFlags[currentLevel][j - 1][col] & 0x2) != 0; j--) {
                    }
                    m = currentLevel;
                    overlay = currentLevel;
                    for (k = i; k < 104 && (SceneGraph::occludeFlags[currentLevel][k + 1][col] & 0x2) != 0; k++) {
                    }
                    while (overlay > 0) {
                        for (n = j; n <= k; n++) {
                            if ((SceneGraph::occludeFlags[overlay - 1][n][col] & 0x2) == 0) {
                                goto expandLevelDown_break5;
                            }
                        }
                        overlay--;
                    }
                    expandLevelDown_break5:;
                    while (m < 3) {
                        for (n = j; n <= k; n++) {
                            if ((SceneGraph::occludeFlags[m + 1][n][col] & 0x2) == 0) {
                                goto expandLevelUp_break6;
                            }
                        }
                        m++;
                    }
                    expandLevelUp_break6:;
                    n = (k + 1 - j) * (-overlay + m - -1);
                    if (n >= 8) {
                        z = SceneGraph::tileHeights[m][j][col] - 240;
                        q = SceneGraph::tileHeights[overlay][j][col];
                        Occluder::add(2, j * 128, k * 128 + 128, col * 128, col * 128, z, q);
                        for (r = overlay; r <= m; r++) {
                            for (s = j; s <= k; s++) {
                                SceneGraph::occludeFlags[r][s][col] &= -3;
                            }
                        }
                    }
                }
                if ((SceneGraph::occludeFlags[currentLevel][i][col] & 0x4) != 0) {
                    j = i;
                    k = i;
                    for (overlay = col; overlay > 0 && (SceneGraph::occludeFlags[currentLevel][i][overlay - 1] & 0x4) != 0; overlay--) {
                    }
                    for (m = col; m < 104 && (SceneGraph::occludeFlags[currentLevel][i][m + 1] & 0x4) != 0; m++) {
                    }
                    while (j > 0) {
                        for (n = overlay; n <= m; n++) {
                            if ((SceneGraph::occludeFlags[currentLevel][j - 1][n] & 0x4) == 0) {
                                goto expandMinX_break7;
                            }
                        }
                        j--;
                    }
                    expandMinX_break7:;
                    while (k < 104) {
                        for (n = overlay; n <= m; n++) {
                            if ((SceneGraph::occludeFlags[currentLevel][k + 1][n] & 0x4) == 0) {
                                goto expandMaxX_break8;
                            }
                        }
                        k++;
                    }
                    expandMaxX_break8:;
                    if ((k + 1 - j) * (m - (overlay - 1)) >= 4) {
                        n = SceneGraph::tileHeights[currentLevel][j][overlay];
                        Occluder::add(4, j * 128, k * 128 + 128, overlay * 128, m * 128 + 128, n, n);
                        for (p = j; p <= k; p++) {
                            for (z = overlay; z <= m; z++) {
                                SceneGraph::occludeFlags[currentLevel][p][z] &= -5;
                            }
                        }
                    }
                }
            }
        }
    }
}

// client!ih.a (I[Lclient!hg;)V
void SceneGraph::setUnderwaterHdTiles(jint level, jvm::JArray<jvm::Ref<GlTile> > hdTiles) {
    SceneGraph::underwaterHdTiles[level] = hdTiles;
}

// client!ob.a (IIIIIIIIIIIIIIIIIIII)V
void SceneGraph::setTile(jint level, jint x, jint y, jint shape, jint angle, jint texture, jint heightSW, jint heightSE, jint heightNE, jint heightNW, jint underlayColorSW, jint underlayColorSE, jint underlayColorNE, jint underlayColorNW, jint overlayColorSW, jint overlayColorSE, jint overlayColorNE, jint overlayColorNW, jint underlayRgb, jint overlayRgb) {
    jvm::Ref<PlainTile> tile;
    jint level0 = 0;
    if (shape == 0) {
        tile = jvm::jnew<PlainTile>(underlayColorSW, underlayColorSE, underlayColorNE, underlayColorNW, -1, underlayRgb, false);
        for (level0 = level; level0 >= 0; level0--) {
            if (SceneGraph::tiles[level0][x][y] == nullptr) {
                SceneGraph::tiles[level0][x][y] = jvm::jnew<Tile>(level0, x, y);
            }
        }
        SceneGraph::tiles[level][x][y]->plainTile = tile;
    } else if (shape == 1) {
        tile = jvm::jnew<PlainTile>(overlayColorSW, overlayColorSE, overlayColorNE, overlayColorNW, texture, overlayRgb, heightSW == heightSE && heightSW == heightNE && heightSW == heightNW);
        for (level0 = level; level0 >= 0; level0--) {
            if (SceneGraph::tiles[level0][x][y] == nullptr) {
                SceneGraph::tiles[level0][x][y] = jvm::jnew<Tile>(level0, x, y);
            }
        }
        SceneGraph::tiles[level][x][y]->plainTile = tile;
    } else {
        jvm::Ref<ShapedTile> shapedTile = jvm::jnew<ShapedTile>(shape, angle, texture, x, y, heightSW, heightSE, heightNE, heightNW, underlayColorSW, underlayColorSE, underlayColorNE, underlayColorNW, overlayColorSW, overlayColorSE, overlayColorNE, overlayColorNW, underlayRgb, overlayRgb);
        for (level0 = level; level0 >= 0; level0--) {
            if (SceneGraph::tiles[level0][x][y] == nullptr) {
                SceneGraph::tiles[level0][x][y] = jvm::jnew<Tile>(level0, x, y);
            }
        }
        SceneGraph::tiles[level][x][y]->shapedTile = shapedTile;
    }
}

// client!rm.a (III)V
void SceneGraph::mergeSceneNormals() {
    for (jint level = 0; level < SceneGraph::levels; level++) {
        for (jint x = 0; x < SceneGraph::width; x++) {
            for (jint y = 0; y < SceneGraph::length; y++) {
                jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
                if (tile != nullptr) {
                    jvm::Ref<Wall> wall = tile->wall;
                    if (wall != nullptr && wall->primary->canMerge()) {
                        SceneGraph::mergeEntityNormals(wall->primary, level, x, y, 1, 1);
                        if (wall->secondary != nullptr && wall->secondary->canMerge()) {
                            SceneGraph::mergeEntityNormals(wall->secondary, level, x, y, 1, 1);
                            wall->primary->mergeNormals(wall->secondary, 0, 0, 0, false);
                            wall->secondary = wall->secondary->createModel();
                        }
                        wall->primary = wall->primary->createModel();
                    }
                    for (jint i = 0; i < tile->sceneryLen; i++) {
                        jvm::Ref<Scenery> s = tile->scenery[i];
                        if (s != nullptr && s->entity->canMerge()) {
                            SceneGraph::mergeEntityNormals(s->entity, level, x, y, s->xMax + 1 - s->xMin, s->yMax - s->yMin + 1);
                            s->entity = s->entity->createModel();
                        }
                    }
                    jvm::Ref<GroundDecor> groundDecor = tile->groundDecor;
                    if (groundDecor != nullptr && groundDecor->entity->canMerge()) {
                        SceneGraph::mergeGroundDecorNormals(groundDecor->entity, level, x, y);
                        groundDecor->entity = groundDecor->entity->createModel();
                    }
                }
            }
        }
    }
}

// client!ib.a (IIIIIIIILclient!th;IZJ)Z
jboolean SceneGraph::addSceneryEntity(jint level, jint xMin, jint yMin, jint xSize, jint ySize, jint xFine, jint yFine, jint zFine, jvm::Ref<Entity> entity, jint orientation, jboolean temporary, jlong key) {
    jboolean isUnderwater = SceneGraph::tileHeights == SceneGraph::underwaterTileHeights;
    jint waterData = 0;
    jint x = 0;
    for (jint tx = xMin; tx < xMin + xSize; tx++) {
        for (x = yMin; x < yMin + ySize; x++) {
            if ((tx < 0) || (x < 0) || (tx >= SceneGraph::width) || (x >= SceneGraph::length)) {
                return false;
            }
            jvm::Ref<Tile> tile = SceneGraph::tiles[level][tx][x];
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
    jint y = 0;
    for (x = xMin; x < xMin + xSize; x++) {
        for (y = yMin; y < yMin + ySize; y++) {
            jint flags = 0;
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
            for (jint lvl = level; lvl >= 0; lvl--) {
                if (SceneGraph::tiles[lvl][x][y] == nullptr) {
                    SceneGraph::tiles[lvl][x][y] = jvm::jnew<Tile>(lvl, x, y);
                }
            }
            jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
            tile->scenery[tile->sceneryLen] = s;
            tile->interiorFlags[tile->sceneryLen] = flags;
            tile->allInteriorFlags |= flags;
            tile->sceneryLen++;
            if (isUnderwater && SceneGraph::tileWaterData[x][y] != 0) {
                waterData = SceneGraph::tileWaterData[x][y];
            }
        }
    }
    if (isUnderwater && waterData != 0) {
        for (x = xMin; x < xMin + xSize; x++) {
            for (y = yMin; y < yMin + ySize; y++) {
                if (SceneGraph::tileWaterData[x][y] == 0) {
                    SceneGraph::tileWaterData[x][y] = waterData;
                }
            }
        }
    }
    if (temporary) {
        SceneGraph::scenery[SceneGraph::sceneryLen++] = s;
    }
    return true;
}

// client!dg.a (IIIIILclient!th;IJZ)Z
jboolean SceneGraph::add(jint level, jint xFine, jint yFine, jint zFine, jint radius, jvm::Ref<Entity> entity, jint orientation, jlong key, jboolean extendWithOrientation) {
    if (entity == nullptr) {
        return true;
    }
    jint xMin = xFine - radius;
    jint yMin = yFine - radius;
    jint xMax = xFine + radius;
    jint yMax = yFine + radius;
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
    return SceneGraph::addSceneryEntity(level, xMin, yMin, xMax + 1 - xMin, yMax - yMin + 1, xFine, yFine, zFine, entity, orientation, true, key);
}

// client!dg.a (IIIIIILclient!mj;)V
void SceneGraph::addGroundDecorEntity(jint y, jint x, jint level, jint layer, jint transformedLevel, jvm::Ref<CollisionMap> collision) {
    jlong key = INT64_C(0);
    if (layer == 0) {
        key = SceneGraph::getWallKey(level, x, y);
    } else if (layer == 1) {
        key = SceneGraph::getWallDecorKey(level, x, y);
    } else if (layer == 2) {
        key = SceneGraph::getSceneryKey(level, x, y);
    } else if (layer == 3) {
        key = SceneGraph::getGroundDecorKey(level, x, y);
    }
    jint shape = ((jint)key >> 14) & 0x1F;
    jint id = (jint)(jvm::lushr(key, 32)) & 2147483647;
    jvm::Ref<LocType> type = LocTypeList::get(id);
    if (type->hasAreaSound()) {
        AreaSoundManager::remove(x, type, y, level);
    }
    jint angle = ((jint)key >> 20) & 0x3;
    if (key == INT64_C(0)) {
        return;
    }
    jvm::Ref<Entity> primaryEntity = nullptr;
    jvm::Ref<Entity> secondaryEntity = nullptr;
    if (layer == 0) {
        jvm::Ref<Wall> wall = SceneGraph::removeWall(level, x, y);
        if (wall != nullptr) {
            primaryEntity = wall->primary;
            secondaryEntity = wall->secondary;
        }
        if (type->blockwalk != 0) {
            collision->unflagWall(angle, type->blockrange, y, shape, x);
        }
    } else if (layer == 1) {
        jvm::Ref<WallDecor> wallDecor = SceneGraph::removeWallDecor(level, x, y);
        if (wallDecor != nullptr) {
            primaryEntity = wallDecor->primary;
            secondaryEntity = wallDecor->secondary;
        }
    } else if (layer == 2) {
        jvm::Ref<Scenery> scenery = SceneGraph::removeScenery(level, x, y);
        if (scenery != nullptr) {
            primaryEntity = scenery->entity;
        }
        if (type->blockwalk != 0 && type->width + x < 104 && type->width + y < 104 && x + type->length < 104 && y + type->length < 104) {
            collision->unflagScenery(x, type->width, type->blockrange, angle, type->length, y);
        }
    } else if (layer == 3) {
        jvm::Ref<GroundDecor> groundDecor = SceneGraph::removeGroundDecor(level, x, y);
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
            Loc::buildStaticShadow(type, SceneGraph::WALL_DECO_ROT_SIZE_Y_DIR[angle] * 8, angle, SceneGraph::WALL_DECO_ROT_SIZE_X_DIR[angle] * 8, 4, x, y, transformedLevel);
        }
    } else if (shape == 6) {
        if (jvm::instanceOf<Loc>(primaryEntity)) {
            (jvm::jcast<Loc>(primaryEntity))->resetShadow();
        } else {
            Loc::buildStaticShadow(type, SceneGraph::WALL_OFFSET_Y[angle] * 8, angle + 4, SceneGraph::WALL_OFFSET_X[angle] * 8, 4, x, y, transformedLevel);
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
            Loc::buildStaticShadow(type, SceneGraph::WALL_OFFSET_Y[angle] * 8, angle + 4, SceneGraph::WALL_OFFSET_X[angle] * 8, 4, x, y, transformedLevel);
        }
        if (jvm::instanceOf<Loc>(secondaryEntity)) {
            (jvm::jcast<Loc>(secondaryEntity))->resetShadow();
        } else {
            Loc::buildStaticShadow(type, SceneGraph::WALL_OFFSET_Y[angle] * 8, ((angle + 2) & 0x3) + 4, SceneGraph::WALL_OFFSET_X[angle] * 8, 4, x, y, transformedLevel);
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

// client!sd.c (II)V
void SceneGraph::bridgeTile(jint x, jint y) {
    jvm::Ref<Tile> groundTile = SceneGraph::tiles[0][x][y];
    for (jint level = 0; level < 3; level++) {
        jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y] = SceneGraph::tiles[level + 1][x][y];
        if (tile != nullptr) {
            tile->drawLevel--;
            for (jint i = 0; i < tile->sceneryLen; i++) {
                jvm::Ref<Scenery> s = tile->scenery[i];
                if (((s->key >> 29) & INT64_C(3)) == INT64_C(2) && s->xMin == x && s->yMin == y) {
                    s->level--;
                }
            }
        }
    }
    if (SceneGraph::tiles[0][x][y] == nullptr) {
        SceneGraph::tiles[0][x][y] = jvm::jnew<Tile>(0, x, y);
    }
    SceneGraph::tiles[0][x][y]->linkedTile = groundTile;
    SceneGraph::tiles[3][x][y] = nullptr;
}

// client!fm.a (IIIIII)Z
jboolean SceneGraph::isAreaVisible(jint level, jint xMin, jint xMax, jint yMin, jint yMax, jint height) {
    jint xFine = 0;
    jint yFine = 0;
    if ((xMin != xMax) || (yMin != yMax)) {
        for (xFine = xMin; xFine <= xMax; xFine++) {
            for (yFine = yMin; yFine <= yMax; yFine++) {
                if (SceneGraph::occlusionCache[level][xFine][yFine] == -SceneGraph::drawCycle) {
                    return false;
                }
            }
        }
        xFine = (xMin << 7) + 1;
        yFine = (yMin << 7) + 2;
        jint z = SceneGraph::tileHeights[level][xMin][yMin] + height;
        if (!SceneGraph::isOccluded(xFine, z, yFine)) {
            return false;
        }
        jint xFineMax = (xMax << 7) - 1;
        if (!SceneGraph::isOccluded(xFineMax, z, yFine)) {
            return false;
        }
        jint yFineMax = (yMax << 7) - 1;
        if (!SceneGraph::isOccluded(xFine, z, yFineMax)) {
            return false;
        } else {
            return SceneGraph::isOccluded(xFineMax, z, yFineMax);
        }
    } else if (SceneGraph::isTileOccluded(level, xMin, yMin)) {
        xFine = xMin << 7;
        yFine = yMin << 7;
        return SceneGraph::isOccluded(xFine + 1, SceneGraph::tileHeights[level][xMin][yMin] + height, yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, SceneGraph::tileHeights[level][xMin + 1][yMin] + height, yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, SceneGraph::tileHeights[level][xMin + 1][yMin + 1] + height, yFine + 128 - 1) && SceneGraph::isOccluded(xFine + 1, SceneGraph::tileHeights[level][xMin][yMin + 1] + height, yFine + 128 - 1);
    } else {
        return false;
    }
}

// client!hc.a (IIIILclient!th;Lclient!th;IIIIJ)V
void SceneGraph::setWallDecor(jint level, jint x, jint y, jint orientation, jvm::Ref<Entity> primary, jvm::Ref<Entity> secondary, jint flags, jint zFine, jint xOffset, jint yOffset, jlong key) {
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
    for (jint level0 = level; level0 >= 0; level0--) {
        if (SceneGraph::tiles[level0][x][y] == nullptr) {
            SceneGraph::tiles[level0][x][y] = jvm::jnew<Tile>(level0, x, y);
        }
    }
    SceneGraph::tiles[level][x][y]->wallDecor = wallDecor;
}

// client!pb.b (III)Lclient!jj;
jvm::Ref<ObjStackEntity> SceneGraph::removeObjStack(jint level, jint x, jint y) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    if (tile == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<ObjStackEntity> entity = tile->objStack;
        tile->objStack = nullptr;
        return entity;
    }
}

// The water of the last underwater tile, if renderTile did not set it up (not in Java)
static jboolean skippedWater = false;
static jint skippedWaterData = 0;

// Whether renderTile has anything to draw on a tile besides the ground (not in Java)
jboolean SceneGraph::hasEntities(jvm::Borrowed<Tile> tile) {
    return tile->sceneryLen > 0 || tile->wall != nullptr || tile->wallDecor != nullptr || tile->groundDecor != nullptr || tile->objStack != nullptr || tile->linkedTile != nullptr;
}

// client!ub.a (Lclient!bj;Z)V
void SceneGraph::renderTile(jvm::Ref<Tile> startTile, jboolean checkInterior) {
    SceneGraph::tileQueue->addTail(startTile);
    // SceneGraph::tiles owns every tile below, and nothing changes it while the scene is drawn
    jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > levelTiles;
    while (true) {
        jvm::Ref<Node> queued;
        jvm::Borrowed<Tile> tile;
        jint tileX = 0;
        jint tileY = 0;
        jint drawLevel = 0;
        jint level = 0;
        jint i = 0;
        jint bestIndex = 0;
        jint flags = 0;
        jint distY = 0;
        jint distMax = 0;
        jvm::Borrowed<Tile> adjacentTile;
        jint k = 0;
        do {
            do {
                do {
                    do {
                        do {
                            do {
                                while (true) {
                                    jint var9 = 0;
                                    jint var10 = 0;
                                    jint var17 = 0;
                                    jint var18 = 0;
                                    jvm::Ref<Wall> var22;
                                    jboolean var24 = false;
                                    jvm::Ref<Scenery> var25;
                                    jvm::Borrowed<Tile> var32;
                                    while (true) {
                                        do {
                                            queued = SceneGraph::tileQueue->removeHead();
                                            tile = jvm::Borrowed<Tile>(static_cast<Tile*>(queued.get()));  // the queue only holds tiles
                                            if (tile == nullptr) {
                                                return;
                                            }
                                        } while (!tile->checkedBelowLevel);
                                        tileX = tile->x;
                                        tileY = tile->y;
                                        drawLevel = tile->drawLevel;
                                        level = tile->level;
                                        if (levelTiles != SceneGraph::tiles[drawLevel]) {
                                            levelTiles = SceneGraph::tiles[drawLevel];
                                        }
                                        jfloat depthLayer = 0.0f;
                                        if (GlRenderer::enabled) {
                                            if (SceneGraph::underwaterTileHeights == SceneGraph::tileHeights) {
                                                var9 = SceneGraph::tileWaterData[tileX][tileY];
                                                // Java sets up the water for every tile. Most have nothing under it to
                                                // draw, and skipping those halves the GL calls of a frame (70000 to 35000).
                                                if (!SceneGraph::hasEntities(tile)) {
                                                    skippedWater = true;
                                                    skippedWaterData = var9;
                                                } else {
                                                    skippedWater = false;
                                                    var10 = var9 & 0xFFFFFF;
                                                    if (var10 != SceneGraph::lastUnderwaterColor) {
                                                        SceneGraph::lastUnderwaterColor = var10;
                                                        WaterMaterialRenderer::setUnderwaterColor(var10);
                                                        FogManager::setFogColor(WaterMaterialRenderer::getWaterFogColor());
                                                    }
                                                    i = (jvm::iushr(var9, 24)) << 3;
                                                    if (i != SceneGraph::lastUnderwaterFogRange) {
                                                        SceneGraph::lastUnderwaterFogRange = i;
                                                        MaterialManager::setUnderwaterFogRange(i);
                                                    }
                                                    bestIndex = (SceneGraph::surfaceTileHeights[0][tileX][tileY] + SceneGraph::surfaceTileHeights[0][tileX + 1][tileY] + SceneGraph::surfaceTileHeights[0][tileX][tileY + 1] + SceneGraph::surfaceTileHeights[0][tileX + 1][tileY + 1]) >> 2;
                                                    MaterialManager::setMaterial(-bestIndex, 3);
                                                }
                                                depthLayer = 201.5f;
                                                GlRenderer::setDepthLayer(depthLayer);
                                            } else {
                                                depthLayer = 201.5f - (jfloat)(level + 1) * 50.0f;
                                                GlRenderer::setDepthLayer(depthLayer);
                                            }
                                        }
                                        if (!tile->visible) {
                                            break;
                                        }
                                        if (checkInterior) {
                                            if (drawLevel > 0) {
                                                adjacentTile = SceneGraph::tiles[drawLevel - 1][tileX][tileY];
                                                if (adjacentTile != nullptr && adjacentTile->checkedBelowLevel) {
                                                    continue;
                                                }
                                            }
                                            if (tileX <= SceneGraph::cameraTileX && tileX > LightingManager::visibleMinX) {
                                                adjacentTile = levelTiles[tileX - 1][tileY];
                                                if (adjacentTile != nullptr && adjacentTile->checkedBelowLevel && (adjacentTile->visible || ((tile->allInteriorFlags & 0x1) == 0))) {
                                                    continue;
                                                }
                                            }
                                            if (tileX >= SceneGraph::cameraTileX && tileX < LightingManager::visibleMaxX - 1) {
                                                adjacentTile = levelTiles[tileX + 1][tileY];
                                                if (adjacentTile != nullptr && adjacentTile->checkedBelowLevel && (adjacentTile->visible || ((tile->allInteriorFlags & 0x4) == 0))) {
                                                    continue;
                                                }
                                            }
                                            if (tileY <= SceneGraph::cameraTileY && tileY > LightingManager::visibleMinY) {
                                                adjacentTile = levelTiles[tileX][tileY - 1];
                                                if (adjacentTile != nullptr && adjacentTile->checkedBelowLevel && (adjacentTile->visible || ((tile->allInteriorFlags & 0x8) == 0))) {
                                                    continue;
                                                }
                                            }
                                            if (tileY >= SceneGraph::cameraTileY && tileY < LightingManager::visibleMaxY - 1) {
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
                                                GlRenderer::setDepthLayer(201.5f - (jfloat)(adjacentTile->level + 1) * 50.0f);
                                            }
                                            if (adjacentTile->plainTile == nullptr) {
                                                if (adjacentTile->shapedTile != nullptr) {
                                                    SceneGraph::drawShapedTile(adjacentTile->shapedTile, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, tileX, tileY, 0, SceneGraph::isTileOccluded(0, tileX, tileY));
                                                }
                                            } else {
                                                SceneGraph::drawPlainTile(adjacentTile->plainTile, 0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, tileX, tileY, SceneGraph::isTileOccluded(0, tileX, tileY));
                                            }
                                            var22 = adjacentTile->wall;
                                            if (var22 != nullptr) {
                                                if (GlRenderer::enabled) {
                                                    if ((var22->primaryFlags & tile->wallDrawFlags) == 0) {
                                                        LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                    } else {
                                                        LightingManager::updateLightsForWallPiece(var22->primaryFlags, SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, level, tileX, tileY);
                                                    }
                                                }
                                                var22->primary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, var22->xFine - SceneGraph::cameraX, var22->zFine - SceneGraph::cameraZ, var22->yFine - SceneGraph::cameraY, var22->key, drawLevel, nullptr);
                                            }
                                            for (i = 0; i < adjacentTile->sceneryLen; i++) {
                                                var25 = adjacentTile->scenery[i];
                                                if (var25 != nullptr) {
                                                    if (GlRenderer::enabled) {
                                                        LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                    }
                                                    var25->entity->render(var25->orientation, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, var25->xFine - SceneGraph::cameraX, var25->zFine - SceneGraph::cameraZ, var25->yFine - SceneGraph::cameraY, var25->key, drawLevel, nullptr);
                                                }
                                            }
                                            if (GlRenderer::enabled) {
                                                GlRenderer::setDepthLayer(depthLayer);
                                            }
                                        }
                                        var24 = false;
                                        if (tile->plainTile == nullptr) {
                                            if (tile->shapedTile != nullptr) {
                                                if (SceneGraph::isTileOccluded(level, tileX, tileY)) {
                                                    SceneGraph::drawShapedTile(tile->shapedTile, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, tileX, tileY, level, true);
                                                } else {
                                                    var24 = true;
                                                    SceneGraph::drawShapedTile(tile->shapedTile, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, tileX, tileY, level, false);
                                                }
                                            }
                                        } else if (SceneGraph::isTileOccluded(level, tileX, tileY)) {
                                            SceneGraph::drawPlainTile(tile->plainTile, level, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, tileX, tileY, true);
                                        } else {
                                            var24 = true;
                                            if ((tile->plainTile->colorNE != 12345678) || (MiniMenu::walkPending && drawLevel <= MiniMenu::walkDestPlane)) {
                                                SceneGraph::drawPlainTile(tile->plainTile, level, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, tileX, tileY, false);
                                            }
                                        }
                                        if (var24) {
                                            jvm::Ref<GroundDecor> groundDecor = tile->groundDecor;
                                            if (groundDecor != nullptr && (groundDecor->key & INT64_C(2147483648)) != INT64_C(0)) {
                                                if (GlRenderer::enabled && groundDecor->flat) {
                                                    GlRenderer::setDepthLayer(depthLayer + 50.0f - 1.5f);
                                                }
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                }
                                                groundDecor->entity->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, groundDecor->xFine - SceneGraph::cameraX, groundDecor->zFine - SceneGraph::cameraZ, groundDecor->yFine - SceneGraph::cameraY, groundDecor->key, drawLevel, nullptr);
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
                                            if (SceneGraph::cameraTileX == tileX) {
                                                var10++;
                                            } else if (SceneGraph::cameraTileX < tileX) {
                                                var10 += 2;
                                            }
                                            if (SceneGraph::cameraTileY == tileY) {
                                                var10 += 3;
                                            } else if (SceneGraph::cameraTileY > tileY) {
                                                var10 += 6;
                                            }
                                            i = SceneGraph::WALL_VISIBILITY_FLAGS[var10];
                                            tile->wallDrawFlags = SceneGraph::WALL_DRAW_FLAGS[var10];
                                        }
                                        if (wall != nullptr) {
                                            if ((wall->primaryFlags & SceneGraph::WALL_UNCULL_FLAGS[var10]) == 0) {
                                                tile->sceneryDrawFlags = 0;
                                            } else if (wall->primaryFlags == 16) {
                                                tile->sceneryDrawFlags = 3;
                                                tile->sceneryDrawnDirFlags = SceneGraph::WALL_SCENERY_DIR_TYPE1[var10];
                                                tile->scenerySkipDirFlags = 3 - tile->sceneryDrawnDirFlags;
                                            } else if (wall->primaryFlags == 32) {
                                                tile->sceneryDrawFlags = 6;
                                                tile->sceneryDrawnDirFlags = SceneGraph::WALL_SCENERY_DIR_TYPE2[var10];
                                                tile->scenerySkipDirFlags = 6 - tile->sceneryDrawnDirFlags;
                                            } else if (wall->primaryFlags == 64) {
                                                tile->sceneryDrawFlags = 12;
                                                tile->sceneryDrawnDirFlags = SceneGraph::WALL_SCENERY_DIR_TYPE3[var10];
                                                tile->scenerySkipDirFlags = 12 - tile->sceneryDrawnDirFlags;
                                            } else {
                                                tile->sceneryDrawFlags = 9;
                                                tile->sceneryDrawnDirFlags = SceneGraph::WALL_SCENERY_DIR_TYPE4[var10];
                                                tile->scenerySkipDirFlags = 9 - tile->sceneryDrawnDirFlags;
                                            }
                                            if ((wall->primaryFlags & i) != 0 && !SceneGraph::isWallVisible(level, tileX, tileY, wall->primaryFlags)) {
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                }
                                                wall->primary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, wall->xFine - SceneGraph::cameraX, wall->zFine - SceneGraph::cameraZ, wall->yFine - SceneGraph::cameraY, wall->key, drawLevel, nullptr);
                                            }
                                            if ((wall->secondaryFlags & i) != 0 && !SceneGraph::isWallVisible(level, tileX, tileY, wall->secondaryFlags)) {
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                }
                                                wall->secondary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, wall->xFine - SceneGraph::cameraX, wall->zFine - SceneGraph::cameraZ, wall->yFine - SceneGraph::cameraY, wall->key, drawLevel, nullptr);
                                            }
                                        }
                                        if (wallDecor != nullptr && !SceneGraph::isTileVisible(level, tileX, tileY, wallDecor->primary->getMinY())) {
                                            if (GlRenderer::enabled) {
                                                GlRenderer::setDepthLayer(depthLayer - 0.5f);
                                            }
                                            if ((wallDecor->flags & i) != 0) {
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                }
                                                wallDecor->primary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, wallDecor->xFine + wallDecor->xOffset - SceneGraph::cameraX, wallDecor->orientation - SceneGraph::cameraZ, wallDecor->yFine + wallDecor->yOffset - SceneGraph::cameraY, wallDecor->key, drawLevel, nullptr);
                                            } else if (wallDecor->flags == 256) {
                                                flags = wallDecor->xFine - SceneGraph::cameraX;
                                                distY = wallDecor->orientation - SceneGraph::cameraZ;
                                                distMax = wallDecor->yFine - SceneGraph::cameraY;
                                                var17 = wallDecor->zFine;
                                                if ((var17 == 1) || (var17 == 2)) {
                                                    var18 = -flags;
                                                } else {
                                                    var18 = flags;
                                                }
                                                jint rotatedY = 0;
                                                if ((var17 == 2) || (var17 == 3)) {
                                                    rotatedY = -distMax;
                                                } else {
                                                    rotatedY = distMax;
                                                }
                                                if (rotatedY < var18) {
                                                    if (GlRenderer::enabled) {
                                                        LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                    }
                                                    wallDecor->primary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, flags + wallDecor->xOffset, distY, distMax + wallDecor->yOffset, wallDecor->key, drawLevel, nullptr);
                                                } else if (wallDecor->secondary != nullptr) {
                                                    if (GlRenderer::enabled) {
                                                        LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                    }
                                                    wallDecor->secondary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, flags, distY, distMax, wallDecor->key, drawLevel, nullptr);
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
                                                    LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                }
                                                groundDecor2->entity->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, groundDecor2->xFine - SceneGraph::cameraX, groundDecor2->zFine - SceneGraph::cameraZ, groundDecor2->yFine - SceneGraph::cameraY, groundDecor2->key, drawLevel, nullptr);
                                                if (GlRenderer::enabled && groundDecor2->flat) {
                                                    GlRenderer::setDepthLayer(depthLayer);
                                                }
                                            }
                                            jvm::Ref<ObjStackEntity> objStack = tile->objStack;
                                            if (objStack != nullptr && objStack->heightOffset == 0) {
                                                if (GlRenderer::enabled) {
                                                    LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                }
                                                if (objStack->secondary != nullptr) {
                                                    objStack->secondary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, objStack->xFine - SceneGraph::cameraX, objStack->zFine - SceneGraph::cameraZ, objStack->yFine - SceneGraph::cameraY, objStack->key, drawLevel, nullptr);
                                                }
                                                if (objStack->tertiary != nullptr) {
                                                    objStack->tertiary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, objStack->xFine - SceneGraph::cameraX, objStack->zFine - SceneGraph::cameraZ, objStack->yFine - SceneGraph::cameraY, objStack->key, drawLevel, nullptr);
                                                }
                                                if (objStack->primary != nullptr) {
                                                    objStack->primary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, objStack->xFine - SceneGraph::cameraX, objStack->zFine - SceneGraph::cameraZ, objStack->yFine - SceneGraph::cameraY, objStack->key, drawLevel, nullptr);
                                                }
                                            }
                                        }
                                        flags = tile->allInteriorFlags;
                                        if (flags != 0) {
                                            if (tileX < SceneGraph::cameraTileX && (flags & 0x4) != 0) {
                                                var32 = levelTiles[tileX + 1][tileY];
                                                if (var32 != nullptr && var32->checkedBelowLevel) {
                                                    SceneGraph::tileQueue->addTail(var32);
                                                }
                                            }
                                            if (tileY < SceneGraph::cameraTileY && (flags & 0x2) != 0) {
                                                var32 = levelTiles[tileX][tileY + 1];
                                                if (var32 != nullptr && var32->checkedBelowLevel) {
                                                    SceneGraph::tileQueue->addTail(var32);
                                                }
                                            }
                                            if (tileX > SceneGraph::cameraTileX && (flags & 0x1) != 0) {
                                                var32 = levelTiles[tileX - 1][tileY];
                                                if (var32 != nullptr && var32->checkedBelowLevel) {
                                                    SceneGraph::tileQueue->addTail(var32);
                                                }
                                            }
                                            if (tileY > SceneGraph::cameraTileY && (flags & 0x8) != 0) {
                                                var32 = levelTiles[tileX][tileY - 1];
                                                if (var32 != nullptr && var32->checkedBelowLevel) {
                                                    SceneGraph::tileQueue->addTail(var32);
                                                }
                                            }
                                        }
                                        break;
                                    }
                                    if (tile->sceneryDrawFlags != 0) {
                                        var24 = true;
                                        for (var10 = 0; var10 < tile->sceneryLen; var10++) {
                                            if (tile->scenery[var10]->drawCycle != SceneGraph::drawCycle && (tile->interiorFlags[var10] & tile->sceneryDrawFlags) == tile->sceneryDrawnDirFlags) {
                                                var24 = false;
                                                break;
                                            }
                                        }
                                        if (var24) {
                                            var22 = tile->wall;
                                            if (!SceneGraph::isWallVisible(level, tileX, tileY, var22->primaryFlags)) {
                                                if (GlRenderer::enabled) {
                                                    {
                                                        if ((var22->key & INT64_C(1032192)) == INT64_C(16384)) {
                                                            i = var22->xFine - SceneGraph::cameraX;
                                                            bestIndex = var22->yFine - SceneGraph::cameraY;
                                                            k = (jint)((var22->key >> 20) & INT64_C(3));
                                                            if (k == 0) {
                                                                i -= 64;
                                                                bestIndex += 64;
                                                                if (bestIndex < i && tileX > 0 && tileY < SceneGraph::length - 1) {
                                                                    LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX - 1, tileY + 1);
                                                                    goto wallLighting_break1;
                                                                }
                                                            } else if (k == 1) {
                                                                i += 64;
                                                                bestIndex += 64;
                                                                if (bestIndex < -i && tileX < SceneGraph::width - 1 && tileY < SceneGraph::length - 1) {
                                                                    LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX + 1, tileY + 1);
                                                                    goto wallLighting_break1;
                                                                }
                                                            } else if (k == 2) {
                                                                i += 64;
                                                                bestIndex -= 64;
                                                                if (bestIndex > i && tileX < SceneGraph::width - 1 && tileY > 0) {
                                                                    LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX + 1, tileY - 1);
                                                                    goto wallLighting_break1;
                                                                }
                                                            } else if (k == 3) {
                                                                i -= 64;
                                                                bestIndex -= 64;
                                                                if (bestIndex > -i && tileX > 0 && tileY > 0) {
                                                                    LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX - 1, tileY - 1);
                                                                    goto wallLighting_break1;
                                                                }
                                                            }
                                                        }
                                                        LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                    }
                                                    wallLighting_break1:;
                                                }
                                                var22->primary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, var22->xFine - SceneGraph::cameraX, var22->zFine - SceneGraph::cameraZ, var22->yFine - SceneGraph::cameraY, var22->key, drawLevel, nullptr);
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
                                                if (var25->drawCycle != SceneGraph::drawCycle) {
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
                                                    SceneGraph::sceneryBuffer[var10++] = var25;
                                                    k = SceneGraph::cameraTileX - var25->xMin;
                                                    flags = var25->xMax - SceneGraph::cameraTileX;
                                                    if (flags > k) {
                                                        k = flags;
                                                    }
                                                    distY = SceneGraph::cameraTileY - var25->yMin;
                                                    distMax = var25->yMax - SceneGraph::cameraTileY;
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
                                                jvm::Borrowed<Scenery> candidate = SceneGraph::sceneryBuffer[k];
                                                if (candidate->drawCycle != SceneGraph::drawCycle) {
                                                    if (candidate->drawPriority > i) {
                                                        i = candidate->drawPriority;
                                                        bestIndex = k;
                                                    } else if (candidate->drawPriority == i) {
                                                        distY = candidate->xFine - SceneGraph::cameraX;
                                                        distMax = candidate->yFine - SceneGraph::cameraY;
                                                        var17 = SceneGraph::sceneryBuffer[bestIndex]->xFine - SceneGraph::cameraX;
                                                        var18 = SceneGraph::sceneryBuffer[bestIndex]->yFine - SceneGraph::cameraY;
                                                        if (distY * distY + distMax * distMax > var17 * var17 + var18 * var18) {
                                                            bestIndex = k;
                                                        }
                                                    }
                                                }
                                            }
                                            if (bestIndex == -1) {
                                                break;
                                            }
                                            jvm::Ref<Scenery> selected = SceneGraph::sceneryBuffer[bestIndex];
                                            selected->drawCycle = SceneGraph::drawCycle;
                                            if (!SceneGraph::isAreaVisible(level, selected->xMin, selected->xMax, selected->yMin, selected->yMax, selected->entity->getMinY())) {
                                                if (GlRenderer::enabled) {
                                                    if ((selected->key & INT64_C(1032192)) == INT64_C(147456)) {
                                                        LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                                                        flags = selected->xFine - SceneGraph::cameraX;
                                                        distY = selected->yFine - SceneGraph::cameraY;
                                                        distMax = (jint)((selected->key >> 20) & INT64_C(3));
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
                                                        LightingManager::updateLightsForRegion(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, selected->xMin, selected->yMin, selected->xMax, selected->yMax);
                                                    }
                                                }
                                                selected->entity->render(selected->orientation, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, selected->xFine - SceneGraph::cameraX, selected->zFine - SceneGraph::cameraZ, selected->yFine - SceneGraph::cameraY, selected->key, drawLevel, nullptr);
                                            }
                                            for (flags = selected->xMin; flags <= selected->xMax; flags++) {
                                                for (distY = selected->yMin; distY <= selected->yMax; distY++) {
                                                    jvm::Borrowed<Tile> neighborTile = levelTiles[flags][distY];
                                                    if (neighborTile->sceneryDrawFlags != 0) {
                                                        SceneGraph::tileQueue->addTail(neighborTile);
                                                    } else if (((flags != tileX) || (distY != tileY)) && neighborTile->checkedBelowLevel) {
                                                        SceneGraph::tileQueue->addTail(neighborTile);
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
                        if ((tileX > SceneGraph::cameraTileX) || (tileX <= LightingManager::visibleMinX)) {
                            break;
                        }
                        adjacentTile = levelTiles[tileX - 1][tileY];
                    } while (adjacentTile != nullptr && adjacentTile->checkedBelowLevel);
                    if ((tileX < SceneGraph::cameraTileX) || (tileX >= LightingManager::visibleMaxX - 1)) {
                        break;
                    }
                    adjacentTile = levelTiles[tileX + 1][tileY];
                } while (adjacentTile != nullptr && adjacentTile->checkedBelowLevel);
                if ((tileY > SceneGraph::cameraTileY) || (tileY <= LightingManager::visibleMinY)) {
                    break;
                }
                adjacentTile = levelTiles[tileX][tileY - 1];
            } while (adjacentTile != nullptr && adjacentTile->checkedBelowLevel);
            if ((tileY < SceneGraph::cameraTileY) || (tileY >= LightingManager::visibleMaxY - 1)) {
                break;
            }
            adjacentTile = levelTiles[tileX][tileY + 1];
        } while (adjacentTile != nullptr && adjacentTile->checkedBelowLevel);
        tile->checkedBelowLevel = false;
        SceneGraph::visibleTileCount--;
        jvm::Ref<ObjStackEntity> objStack2 = tile->objStack;
        if (objStack2 != nullptr && objStack2->heightOffset != 0) {
            if (GlRenderer::enabled) {
                LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
            }
            if (objStack2->secondary != nullptr) {
                objStack2->secondary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, objStack2->xFine - SceneGraph::cameraX, objStack2->zFine - SceneGraph::cameraZ - objStack2->heightOffset, objStack2->yFine - SceneGraph::cameraY, objStack2->key, drawLevel, nullptr);
            }
            if (objStack2->tertiary != nullptr) {
                objStack2->tertiary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, objStack2->xFine - SceneGraph::cameraX, objStack2->zFine - SceneGraph::cameraZ - objStack2->heightOffset, objStack2->yFine - SceneGraph::cameraY, objStack2->key, drawLevel, nullptr);
            }
            if (objStack2->primary != nullptr) {
                objStack2->primary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, objStack2->xFine - SceneGraph::cameraX, objStack2->zFine - SceneGraph::cameraZ - objStack2->heightOffset, objStack2->yFine - SceneGraph::cameraY, objStack2->key, drawLevel, nullptr);
            }
        }
        if (tile->wallDrawFlags != 0) {
            jvm::Ref<WallDecor> wallDecor2 = tile->wallDecor;
            if (wallDecor2 != nullptr && !SceneGraph::isTileVisible(level, tileX, tileY, wallDecor2->primary->getMinY())) {
                if ((wallDecor2->flags & tile->wallDrawFlags) != 0) {
                    if (GlRenderer::enabled) {
                        LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                    }
                    wallDecor2->primary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, wallDecor2->xFine + wallDecor2->xOffset - SceneGraph::cameraX, wallDecor2->orientation - SceneGraph::cameraZ, wallDecor2->yFine + wallDecor2->yOffset - SceneGraph::cameraY, wallDecor2->key, drawLevel, nullptr);
                } else if (wallDecor2->flags == 256) {
                    i = wallDecor2->xFine - SceneGraph::cameraX;
                    bestIndex = wallDecor2->orientation - SceneGraph::cameraZ;
                    k = wallDecor2->yFine - SceneGraph::cameraY;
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
                            LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                        }
                        wallDecor2->primary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, i + wallDecor2->xOffset, bestIndex, k + wallDecor2->yOffset, wallDecor2->key, drawLevel, nullptr);
                    } else if (wallDecor2->secondary != nullptr) {
                        if (GlRenderer::enabled) {
                            LightingManager::updateLightsForTile(SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, drawLevel, tileX, tileY);
                        }
                        wallDecor2->secondary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, i, bestIndex, k, wallDecor2->key, drawLevel, nullptr);
                    }
                }
            }
            jvm::Ref<Wall> wall2 = tile->wall;
            if (wall2 != nullptr) {
                if ((wall2->secondaryFlags & tile->wallDrawFlags) != 0 && !SceneGraph::isWallVisible(level, tileX, tileY, wall2->secondaryFlags)) {
                    if (GlRenderer::enabled) {
                        LightingManager::updateLightsForWallPiece(wall2->secondaryFlags, SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, level, tileX, tileY);
                    }
                    wall2->secondary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, wall2->xFine - SceneGraph::cameraX, wall2->zFine - SceneGraph::cameraZ, wall2->yFine - SceneGraph::cameraY, wall2->key, drawLevel, nullptr);
                }
                if ((wall2->primaryFlags & tile->wallDrawFlags) != 0 && !SceneGraph::isWallVisible(level, tileX, tileY, wall2->primaryFlags)) {
                    if (GlRenderer::enabled) {
                        LightingManager::updateLightsForWallPiece(wall2->primaryFlags, SceneGraph::cameraX, SceneGraph::cameraZ, SceneGraph::cameraY, level, tileX, tileY);
                    }
                    wall2->primary->render(0, SceneGraph::sinPitch, SceneGraph::cosPitch, SceneGraph::sinYaw, SceneGraph::cosYaw, wall2->xFine - SceneGraph::cameraX, wall2->zFine - SceneGraph::cameraZ, wall2->yFine - SceneGraph::cameraY, wall2->key, drawLevel, nullptr);
                }
            }
        }
        jvm::Borrowed<Tile> nextTile;
        if (drawLevel < SceneGraph::levels - 1) {
            nextTile = SceneGraph::tiles[drawLevel + 1][tileX][tileY];
            if (nextTile != nullptr && nextTile->checkedBelowLevel) {
                SceneGraph::tileQueue->addTail(nextTile);
            }
        }
        if (tileX < SceneGraph::cameraTileX) {
            nextTile = levelTiles[tileX + 1][tileY];
            if (nextTile != nullptr && nextTile->checkedBelowLevel) {
                SceneGraph::tileQueue->addTail(nextTile);
            }
        }
        if (tileY < SceneGraph::cameraTileY) {
            nextTile = levelTiles[tileX][tileY + 1];
            if (nextTile != nullptr && nextTile->checkedBelowLevel) {
                SceneGraph::tileQueue->addTail(nextTile);
            }
        }
        if (tileX > SceneGraph::cameraTileX) {
            nextTile = levelTiles[tileX - 1][tileY];
            if (nextTile != nullptr && nextTile->checkedBelowLevel) {
                SceneGraph::tileQueue->addTail(nextTile);
            }
        }
        if (tileY > SceneGraph::cameraTileY) {
            nextTile = levelTiles[tileX][tileY - 1];
            if (nextTile != nullptr && nextTile->checkedBelowLevel) {
                SceneGraph::tileQueue->addTail(nextTile);
            }
        }
    }
}

// client!wh.a (IIII)Z
jboolean SceneGraph::isTileVisible(jint level, jint x, jint y, jint height) {
    if (SceneGraph::isTileOccluded(level, x, y)) {
        jint xFine = x << 7;
        jint yFine = y << 7;
        return SceneGraph::isOccluded(xFine + 1, SceneGraph::tileHeights[level][x][y] + height, yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, SceneGraph::tileHeights[level][x + 1][y] + height, yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, SceneGraph::tileHeights[level][x + 1][y + 1] + height, yFine + 128 - 1) && SceneGraph::isOccluded(xFine + 1, SceneGraph::tileHeights[level][x][y + 1] + height, yFine + 128 - 1);
    } else {
        return false;
    }
}

// client!vd.b (IIII)Z
jboolean SceneGraph::isWallVisible(jint level, jint x, jint y, jint wallFlags) {
    if (!SceneGraph::isTileOccluded(level, x, y)) {
        return false;
    }
    jint xFine = x << 7;
    jint yFine = y << 7;
    jint tileHeight = SceneGraph::tileHeights[level][x][y] - 1;
    jint midHeight = tileHeight - 120;
    jint topHeight = tileHeight - 230;
    jint peakHeight = tileHeight - 238;
    if (wallFlags < 16) {
        if (wallFlags == 1) {
            if (xFine > SceneGraph::cameraX) {
                if (!SceneGraph::isOccluded(xFine, tileHeight, yFine)) {
                    return false;
                }
                if (!SceneGraph::isOccluded(xFine, tileHeight, yFine + 128)) {
                    return false;
                }
            }
            if (level > 0) {
                if (!SceneGraph::isOccluded(xFine, midHeight, yFine)) {
                    return false;
                }
                if (!SceneGraph::isOccluded(xFine, midHeight, yFine + 128)) {
                    return false;
                }
            }
            if (!SceneGraph::isOccluded(xFine, topHeight, yFine)) {
                return false;
            }
            return SceneGraph::isOccluded(xFine, topHeight, yFine + 128);
        }
        if (wallFlags == 2) {
            if (yFine < SceneGraph::cameraY) {
                if (!SceneGraph::isOccluded(xFine, tileHeight, yFine + 128)) {
                    return false;
                }
                if (!SceneGraph::isOccluded(xFine + 128, tileHeight, yFine + 128)) {
                    return false;
                }
            }
            if (level > 0) {
                if (!SceneGraph::isOccluded(xFine, midHeight, yFine + 128)) {
                    return false;
                }
                if (!SceneGraph::isOccluded(xFine + 128, midHeight, yFine + 128)) {
                    return false;
                }
            }
            if (!SceneGraph::isOccluded(xFine, topHeight, yFine + 128)) {
                return false;
            }
            return SceneGraph::isOccluded(xFine + 128, topHeight, yFine + 128);
        }
        if (wallFlags == 4) {
            if (xFine < SceneGraph::cameraX) {
                if (!SceneGraph::isOccluded(xFine + 128, tileHeight, yFine)) {
                    return false;
                }
                if (!SceneGraph::isOccluded(xFine + 128, tileHeight, yFine + 128)) {
                    return false;
                }
            }
            if (level > 0) {
                if (!SceneGraph::isOccluded(xFine + 128, midHeight, yFine)) {
                    return false;
                }
                if (!SceneGraph::isOccluded(xFine + 128, midHeight, yFine + 128)) {
                    return false;
                }
            }
            if (!SceneGraph::isOccluded(xFine + 128, topHeight, yFine)) {
                return false;
            }
            return SceneGraph::isOccluded(xFine + 128, topHeight, yFine + 128);
        }
        if (wallFlags == 8) {
            if (yFine > SceneGraph::cameraY) {
                if (!SceneGraph::isOccluded(xFine, tileHeight, yFine)) {
                    return false;
                }
                if (!SceneGraph::isOccluded(xFine + 128, tileHeight, yFine)) {
                    return false;
                }
            }
            if (level > 0) {
                if (!SceneGraph::isOccluded(xFine, midHeight, yFine)) {
                    return false;
                }
                if (!SceneGraph::isOccluded(xFine + 128, midHeight, yFine)) {
                    return false;
                }
            }
            if (!SceneGraph::isOccluded(xFine, topHeight, yFine)) {
                return false;
            }
            return SceneGraph::isOccluded(xFine + 128, topHeight, yFine);
        }
    }
    if (!SceneGraph::isOccluded(xFine + 64, peakHeight, yFine + 64)) {
        return false;
    } else if (wallFlags == 16) {
        return SceneGraph::isOccluded(xFine, topHeight, yFine + 128);
    } else if (wallFlags == 32) {
        return SceneGraph::isOccluded(xFine + 128, topHeight, yFine + 128);
    } else if (wallFlags == 64) {
        return SceneGraph::isOccluded(xFine + 128, topHeight, yFine);
    } else if (wallFlags == 128) {
        return SceneGraph::isOccluded(xFine, topHeight, yFine);
    } else {
        return true;
    }
}

// client!p.a (IZIZLclient!mj;IIIBII)V
void SceneGraph::addLoc(jint currentPlane, jboolean lowmem, jint plane, jboolean highmem, jvm::Ref<CollisionMap> map, jint locIndex, jint locType, jint x, jint y, jint orientation) {
    if (lowmem && !SceneGraph::allLevelsAreVisible() && (SceneGraph::renderFlags[0][x][y] & 0x2) == 0) {
        if (((SceneGraph::renderFlags[plane][x][y] & 0x10) != 0) || (SceneGraph::getRenderLevel(y, x, plane) != SceneGraph::centralPlane)) {
            return;
        }
    }
    if (plane < SceneGraph::firstVisibleLevel) {
        SceneGraph::firstVisibleLevel = plane;
    }
    jvm::Ref<LocType> loc = LocTypeList::get(locIndex);
    if (GlRenderer::enabled && loc->render) {
        return;
    }
    jint width = 0;
    jint length = 0;
    if ((orientation == 1) || (orientation == 3)) {
        length = loc->width;
        width = loc->length;
    } else {
        width = loc->width;
        length = loc->length;
    }
    jint west = 0;
    jint east = 0;
    if (x + width <= 104) {
        west = x + (width >> 1);
        east = x + ((width + 1) >> 1);
    } else {
        east = x + 1;
        west = x;
    }
    jint south = 0;
    jint north = 0;
    if (length + y > 104) {
        south = y;
        north = y + 1;
    } else {
        south = (length >> 1) + y;
        north = y + ((length + 1) >> 1);
    }
    jvm::JArray<jvm::JArray<jint> > currentHeightmap = SceneGraph::tileHeights[currentPlane];
    jint xFine = (width << 6) + (x << 7);
    jint yFine = (length << 6) + (y << 7);
    jint averageY = (currentHeightmap[west][north] + currentHeightmap[east][south] + currentHeightmap[west][south] + currentHeightmap[east][north]) >> 2;
    jint diffAverageY = 0;
    jvm::JArray<jvm::JArray<jint> > heightmap;
    if (GlRenderer::enabled && currentPlane != 0) {
        heightmap = SceneGraph::tileHeights[0];
        diffAverageY = averageY - ((heightmap[east][north] + heightmap[east][south] + heightmap[west][south] + heightmap[west][north]) >> 2);
    }
    heightmap = nullptr;
    jlong bitset = x | 0x40000000 | ((jlong)y << 7) | ((jlong)locType << 14) | ((jlong)orientation << 20);
    if (highmem) {
        heightmap = SceneGraph::surfaceTileHeights[0];
    } else if (currentPlane < 3) {
        heightmap = SceneGraph::tileHeights[currentPlane + 1];
    }
    if ((loc->interactable == 0) || highmem) {
        bitset |= JLONG_MIN;
    }
    if (loc->supportitems == 1) {
        bitset |= INT64_C(4194304);
    }
    if (loc->hasanimation) {
        bitset |= JINT_MIN;
    }
    if (loc->hasAreaSound()) {
        AreaSoundManager::add(y, loc, orientation, nullptr, x, plane, nullptr);
    }
    jboolean castsShadow = loc->castshadow & !highmem;
    bitset |= (jlong)locIndex << 32;
    jvm::Ref<Entity> entity;
    jvm::Ref<LocEntity> locEntity;
    jint walloff = 0;
    jlong wallKey = 0;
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
            SceneGraph::setGroundDecor(plane, x, y, averageY, entity, bitset, loc->clipped);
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
            jboolean added = SceneGraph::addEntity(plane, x, y, averageY, width, length, entity, bitset);
            if (loc->active && added && lowmem) {
                jint shadowSize = 15;
                if (jvm::instanceOf<Model>(entity)) {
                    shadowSize = (jvm::jcast<Model>(entity))->getLengthXZ() / 4;
                    if (shadowSize > 30) {
                        shadowSize = 30;
                    }
                }
                for (jint sx = 0; sx <= width; sx++) {
                    for (jint sy = 0; sy <= length; sy++) {
                        if (SceneGraph::shadowmap[plane][x + sx][sy + y] < shadowSize) {
                            SceneGraph::shadowmap[plane][x + sx][y + sy] = (jbyte)shadowSize;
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
        SceneGraph::addEntity(plane, x, y, averageY, 1, 1, entity, bitset);
        if (lowmem && locType <= LocType::ROOF_FLAT && locType != LocType::ROOF_DIAGONAL_WITH_ROOFEDGE && plane > 0) {
            SceneGraph::occludeFlags[plane][x][y] |= 0x4;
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
        SceneGraph::setWall(plane, x, y, averageY, entity, nullptr, SceneGraph::WALL_ROTATION_TYPE1[orientation], 0, bitset);
        if (lowmem) {
            if (orientation == 0) {
                if (loc->active) {
                    SceneGraph::shadowmap[plane][x][y] = (jbyte)50;
                    SceneGraph::shadowmap[plane][x][y + 1] = (jbyte)50;
                }
                if (loc->occlude) {
                    SceneGraph::occludeFlags[plane][x][y] |= 0x1;
                }
            } else if (orientation == 1) {
                if (loc->active) {
                    SceneGraph::shadowmap[plane][x][y + 1] = (jbyte)50;
                    SceneGraph::shadowmap[plane][x + 1][y + 1] = (jbyte)50;
                }
                if (loc->occlude) {
                    SceneGraph::occludeFlags[plane][x][y + 1] |= 0x2;
                }
            } else if (orientation == 2) {
                if (loc->active) {
                    SceneGraph::shadowmap[plane][x + 1][y] = (jbyte)50;
                    SceneGraph::shadowmap[plane][x + 1][y + 1] = (jbyte)50;
                }
                if (loc->occlude) {
                    SceneGraph::occludeFlags[plane][x + 1][y] |= 0x1;
                }
            } else if (orientation == 3) {
                if (loc->active) {
                    SceneGraph::shadowmap[plane][x][y] = (jbyte)50;
                    SceneGraph::shadowmap[plane][x + 1][y] = (jbyte)50;
                }
                if (loc->occlude) {
                    SceneGraph::occludeFlags[plane][x][y] |= 0x2;
                }
            }
        }
        if (loc->blockwalk != 0 && map != nullptr) {
            map->flagWall(orientation, locType, loc->blockrange, y, x);
        }
        if (loc->walloff != 16) {
            SceneGraph::setWallDecoration(plane, x, y, loc->walloff);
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
        SceneGraph::setWall(plane, x, y, averageY, entity, nullptr, LoginManager::WALL_ROTATION_FLAGS[orientation], 0, bitset);
        if (loc->active && lowmem) {
            if (orientation == 0) {
                SceneGraph::shadowmap[plane][x][y + 1] = (jbyte)50;
            } else if (orientation == 1) {
                SceneGraph::shadowmap[plane][x + 1][y + 1] = (jbyte)50;
            } else if (orientation == 2) {
                SceneGraph::shadowmap[plane][x + 1][y] = (jbyte)50;
            } else if (orientation == 3) {
                SceneGraph::shadowmap[plane][x][y] = (jbyte)50;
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
        SceneGraph::setWall(plane, x, y, averageY, primaryWallEntity, secondaryWallEntity, SceneGraph::WALL_ROTATION_TYPE1[orientation], SceneGraph::WALL_ROTATION_TYPE1[walloff], bitset);
        if (loc->occlude && lowmem) {
            if (orientation == 0) {
                SceneGraph::occludeFlags[plane][x][y] |= 0x1;
                SceneGraph::occludeFlags[plane][x][y + 1] |= 0x2;
            } else if (orientation == 1) {
                SceneGraph::occludeFlags[plane][x][y + 1] |= 0x2;
                SceneGraph::occludeFlags[plane][x + 1][y] |= 0x1;
            } else if (orientation == 2) {
                SceneGraph::occludeFlags[plane][x + 1][y] |= 0x1;
                SceneGraph::occludeFlags[plane][x][y] |= 0x2;
            } else if (orientation == 3) {
                SceneGraph::occludeFlags[plane][x][y] |= 0x2;
                SceneGraph::occludeFlags[plane][x][y] |= 0x1;
            }
        }
        if (loc->blockwalk != 0 && map != nullptr) {
            map->flagWall(orientation, locType, loc->blockrange, y, x);
        }
        if (loc->walloff != 16) {
            SceneGraph::setWallDecoration(plane, x, y, loc->walloff);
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
        SceneGraph::setWall(plane, x, y, averageY, entity, nullptr, LoginManager::WALL_ROTATION_FLAGS[orientation], 0, bitset);
        if (loc->active && lowmem) {
            if (orientation == 0) {
                SceneGraph::shadowmap[plane][x][y + 1] = (jbyte)50;
            } else if (orientation == 1) {
                SceneGraph::shadowmap[plane][x + 1][y + 1] = (jbyte)50;
            } else if (orientation == 2) {
                SceneGraph::shadowmap[plane][x + 1][y] = (jbyte)50;
            } else if (orientation == 3) {
                SceneGraph::shadowmap[plane][x][y] = (jbyte)50;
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
        SceneGraph::addEntity(plane, x, y, averageY, 1, 1, entity, bitset);
        if (loc->blockwalk != 0 && map != nullptr) {
            map->flagScenery(x, loc->blockrange, y, width, length);
        }
        if (loc->walloff != 16) {
            SceneGraph::setWallDecoration(plane, x, y, loc->walloff);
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
        SceneGraph::setWallDecor(plane, x, y, averageY, entity, nullptr, SceneGraph::WALL_ROTATION_TYPE1[orientation], 0, 0, 0, bitset);
    } else if (locType == LocType::WALLDECOR_STRAIGHT_YOFFSET) {
        walloff = 16;
        wallKey = SceneGraph::getWallKey(plane, x, y);
        if (wallKey != INT64_C(0)) {
            walloff = LocTypeList::get(2147483647 & (jint)(jvm::lushr(wallKey, 32)))->walloff;
        }
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            decorLocEntity = loc->getStaticEntity(orientation, xFine, currentHeightmap, 4, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(decorLocEntity->sprite, xFine - SceneGraph::WALL_DECO_ROT_SIZE_X_DIR[orientation] * 8, diffAverageY, yFine - SceneGraph::WALL_DECO_ROT_SIZE_Y_DIR[orientation] * 8);
            }
            decorEntity = decorLocEntity->model;
        } else {
            decorEntity = jvm::jnew<Loc>(locIndex, 4, orientation, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        SceneGraph::setWallDecor(plane, x, y, averageY, decorEntity, nullptr, SceneGraph::WALL_ROTATION_TYPE1[orientation], 0, walloff * SceneGraph::WALL_DECO_ROT_SIZE_X_DIR[orientation], SceneGraph::WALL_DECO_ROT_SIZE_Y_DIR[orientation] * walloff, bitset);
    } else if (locType == LocType::WALLDECOR_DIAGONAL_XOFFSET) {
        walloff = 8;
        wallKey = SceneGraph::getWallKey(plane, x, y);
        if (wallKey != INT64_C(0)) {
            walloff = LocTypeList::get(2147483647 & (jint)(jvm::lushr(wallKey, 32)))->walloff / 2;
        }
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            decorLocEntity = loc->getStaticEntity(orientation + 4, xFine, currentHeightmap, 4, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(decorLocEntity->sprite, xFine - SceneGraph::WALL_OFFSET_X[orientation] * 8, diffAverageY, yFine - SceneGraph::WALL_OFFSET_Y[orientation] * 8);
            }
            decorEntity = decorLocEntity->model;
        } else {
            decorEntity = jvm::jnew<Loc>(locIndex, 4, orientation + 4, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        SceneGraph::setWallDecor(plane, x, y, averageY, decorEntity, nullptr, 256, orientation, walloff * SceneGraph::WALL_OFFSET_X[orientation], walloff * SceneGraph::WALL_OFFSET_Y[orientation], bitset);
    } else if (locType == LocType::WALLDECOR_DIAGONAL_YOFFSET) {
        jint oppositeOrientation = (orientation + 2) & 0x3;
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            jvm::Ref<LocEntity> oppositeLocEntity = loc->getStaticEntity(oppositeOrientation + 4, xFine, currentHeightmap, 4, averageY, heightmap, lowmem, nullptr, castsShadow, yFine);
            if (GlRenderer::enabled && castsShadow) {
                ShadowManager::addObjectShadow(oppositeLocEntity->sprite, xFine, diffAverageY, yFine);
            }
            entity = oppositeLocEntity->model;
        } else {
            entity = jvm::jnew<Loc>(locIndex, 4, oppositeOrientation + 4, currentPlane, x, y, loc->anim, loc->allowrandomizedanimation, nullptr);
        }
        SceneGraph::setWallDecor(plane, x, y, averageY, entity, nullptr, 256, oppositeOrientation, 0, 0, bitset);
    } else if (locType == LocType::WALLDECOR_DIAGONAL_BOTH) {
        walloff = 8;
        wallKey = SceneGraph::getWallKey(plane, x, y);
        if (wallKey != INT64_C(0)) {
            walloff = LocTypeList::get(2147483647 & (jint)(jvm::lushr(wallKey, 32)))->walloff / 2;
        }
        jint oppositeOrientation2 = (orientation + 2) & 0x3;
        jvm::Ref<Entity> secondaryDecorEntity;
        if (loc->anim == -1 && loc->multiLocs == nullptr && !loc->dynamic) {
            jint yOff = SceneGraph::WALL_OFFSET_Y[orientation] * 8;
            jint xOff = SceneGraph::WALL_OFFSET_X[orientation] * 8;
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
        SceneGraph::setWallDecor(plane, x, y, averageY, decorEntity, secondaryDecorEntity, 256, orientation, walloff * SceneGraph::WALL_OFFSET_X[orientation], SceneGraph::WALL_OFFSET_Y[orientation] * walloff, bitset);
    }
}

// client!ch.c (I)V
void SceneGraph::checkPlaneChange() {
    if (!SceneGraph::allLevelsAreVisible() && SceneGraph::centralPlane != Player::plane) {
        LoginManager::loadRegion(Player::plane, SceneGraph::centralZoneY, SceneGraph::centralZoneX, PlayerList::self->movementQueueY[0], false, PlayerList::self->movementQueueX[0]);
    } else if (Player::plane != LightingManager::minimapRenderedPlane && MiniMap::renderMap(Player::plane)) {
        LightingManager::minimapRenderedPlane = Player::plane;
        ScriptRunner::updateRoofRemovalMode();
    }
}

// client!jk.a (IZ[BII[Lclient!mj;)V
void SceneGraph::readLocs(jint baseX, jboolean highmem, jvm::JArray<jbyte> src, jint baseY, jvm::JArray<jvm::Ref<CollisionMap> > maps) {
    jvm::Ref<Buffer> b = jvm::jnew<Buffer>(src);
    jint locIndex = -1;
    while (true) {
        jint locOffset = b->gVarSmart();
        if (locOffset == 0) {
            return;
        }
        locIndex += locOffset;
        jint position = 0;
        while (true) {
            jint posOffset = b->gsmarts();
            if (posOffset == 0) {
                break;
            }
            position += posOffset - 1;
            jint y = position & 0x3F;
            jint x = (position >> 6) & 0x3F;
            jint plane = position >> 12;
            jint flags = b->g1();
            jint type = flags >> 2;
            jint orientation = flags & 0x3;
            jint tileX = x + baseX;
            jint tileY = y + baseY;
            if (tileX > 0 && tileY > 0 && tileX < 103 && tileY < 103) {
                jvm::Ref<CollisionMap> map = nullptr;
                if (!highmem) {
                    jint markingPlane = plane;
                    if ((SceneGraph::renderFlags[1][tileX][tileY] & 0x2) == 2) {
                        markingPlane--;
                    }
                    if (markingPlane >= 0) {
                        map = maps[markingPlane];
                    }
                }
                SceneGraph::addLoc(plane, !highmem, plane, highmem, map, locIndex, type, tileX, tileY, orientation);
            }
        }
    }
}

// client!vh.a (Lclient!th;III)V
void SceneGraph::mergeGroundDecorNormals(jvm::Ref<Entity> entity, jint level, jint x, jint y) {
    jvm::Ref<Tile> neighbor;
    if (x < SceneGraph::width) {
        neighbor = SceneGraph::tiles[level][x + 1][y];
        if (neighbor != nullptr && neighbor->groundDecor != nullptr && neighbor->groundDecor->entity->canMerge()) {
            entity->mergeNormals(neighbor->groundDecor->entity, 128, 0, 0, true);
        }
    }
    if (y < SceneGraph::width) {
        neighbor = SceneGraph::tiles[level][x][y + 1];
        if (neighbor != nullptr && neighbor->groundDecor != nullptr && neighbor->groundDecor->entity->canMerge()) {
            entity->mergeNormals(neighbor->groundDecor->entity, 0, 0, 128, true);
        }
    }
    if (x < SceneGraph::width && y < SceneGraph::length) {
        neighbor = SceneGraph::tiles[level][x + 1][y + 1];
        if (neighbor != nullptr && neighbor->groundDecor != nullptr && neighbor->groundDecor->entity->canMerge()) {
            entity->mergeNormals(neighbor->groundDecor->entity, 128, 0, 128, true);
        }
    }
    if (x < SceneGraph::width && y > 0) {
        neighbor = SceneGraph::tiles[level][x + 1][y - 1];
        if (neighbor != nullptr && neighbor->groundDecor != nullptr && neighbor->groundDecor->entity->canMerge()) {
            entity->mergeNormals(neighbor->groundDecor->entity, 128, 0, -128, true);
        }
    }
}

// client!mf.a (IIIII[[[B[I[I[I[I[IIBII)V
void SceneGraph::setPlainTile(jint camX, jint camZ, jint camY, jint pitch, jint yaw, jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > occlusionData, jvm::JArray<jint> roofMaxHeight, jvm::JArray<jint> roofMinX, jvm::JArray<jint> roofMaxX, jvm::JArray<jint> roofMaxZ, jvm::JArray<jint> roofMinZ, jint occlusionLevel, jbyte occlusionFlag, jint entityMinX, jint entityMinY) {
    if (camX < 0) {
        camX = 0;
    } else if (camX >= SceneGraph::width * 128) {
        camX = SceneGraph::width * 128 - 1;
    }
    if (camY < 0) {
        camY = 0;
    } else if (camY >= SceneGraph::length * 128) {
        camY = SceneGraph::length * 128 - 1;
    }
    SceneGraph::sinPitch = MathUtils::sin[pitch];
    SceneGraph::cosPitch = MathUtils::cos[pitch];
    SceneGraph::sinYaw = MathUtils::sin[yaw];
    SceneGraph::cosYaw = MathUtils::cos[yaw];
    SceneGraph::cameraX = camX;
    SceneGraph::cameraZ = camZ;
    SceneGraph::cameraY = camY;
    SceneGraph::cameraTileX = camX / 128;
    SceneGraph::cameraTileY = camY / 128;
    LightingManager::visibleMinX = SceneGraph::cameraTileX - SceneGraph::visibility;
    if (LightingManager::visibleMinX < 0) {
        LightingManager::visibleMinX = 0;
    }
    LightingManager::visibleMinY = SceneGraph::cameraTileY - SceneGraph::visibility;
    if (LightingManager::visibleMinY < 0) {
        LightingManager::visibleMinY = 0;
    }
    LightingManager::visibleMaxX = SceneGraph::cameraTileX + SceneGraph::visibility;
    if (LightingManager::visibleMaxX > SceneGraph::width) {
        LightingManager::visibleMaxX = SceneGraph::width;
    }
    LightingManager::visibleMaxY = SceneGraph::cameraTileY + SceneGraph::visibility;
    if (LightingManager::visibleMaxY > SceneGraph::length) {
        LightingManager::visibleMaxY = SceneGraph::length;
    }
    jshort viewDistance = 0;
    if (GlRenderer::enabled) {
        viewDistance = (jshort)GlobalConfig::VIEW_DISTANCE;
    } else {
        viewDistance = (jshort)3500;
    }
    jint vx = 0;
    jint vy = 0;
    for (vx = 0; vx < SceneGraph::visibility + SceneGraph::visibility + 2; vx++) {
        for (vy = 0; vy < SceneGraph::visibility + SceneGraph::visibility + 2; vy++) {
            jint dx = ((vx - SceneGraph::visibility) << 7) - (SceneGraph::cameraX & 0x7F);
            jint dy = ((vy - SceneGraph::visibility) << 7) - (SceneGraph::cameraY & 0x7F);
            jint tx = SceneGraph::cameraTileX + vx - SceneGraph::visibility;
            jint ty = SceneGraph::cameraTileY + vy - SceneGraph::visibility;
            if (tx >= 0 && ty >= 0 && tx < SceneGraph::width && ty < SceneGraph::length) {
                jint highZ = 0;
                if (SceneGraph::underwaterTileHeights == nullptr) {
                    highZ = SceneGraph::surfaceTileHeights[0][tx][ty] + 128 - SceneGraph::cameraZ;
                } else {
                    highZ = SceneGraph::underwaterTileHeights[0][tx][ty] + 128 - SceneGraph::cameraZ;
                }
                jint lowZ = SceneGraph::surfaceTileHeights[3][tx][ty] - SceneGraph::cameraZ - 1000;
                SceneGraph::visibilityPoints[vx][vy] = SceneGraph::projectToScreen(dx, lowZ, highZ, dy, (jint)viewDistance);
            } else {
                SceneGraph::visibilityPoints[vx][vy] = false;
            }
        }
    }
    for (vx = 0; vx < SceneGraph::visibility + SceneGraph::visibility + 1; vx++) {
        for (vy = 0; vy < SceneGraph::visibility + SceneGraph::visibility + 1; vy++) {
            SceneGraph::visibleTiles[vx][vy] = SceneGraph::visibilityPoints[vx][vy] || SceneGraph::visibilityPoints[vx + 1][vy] || SceneGraph::visibilityPoints[vx][vy + 1] || SceneGraph::visibilityPoints[vx + 1][vy + 1];
        }
    }
    SceneGraph::roofGroupMaxHeight = roofMaxHeight;
    SceneGraph::roofGroupMinX = roofMinX;
    SceneGraph::roofGroupMaxX = roofMaxX;
    SceneGraph::roofGroupMaxZ = roofMaxZ;
    SceneGraph::roofGroupMinZ = roofMinZ;
    SceneGraph::buildActiveOccluders();
    if (SceneGraph::underWaterGroundTiles != nullptr) {
        SceneGraph::setUnderwater(true);
        SceneGraph::setShapedTile(camX, camZ, camY, nullptr, 0, (jbyte)0, entityMinX, entityMinY);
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
        SceneGraph::setUnderwater(false);
    }
    SceneGraph::setShapedTile(camX, camZ, camY, occlusionData, occlusionLevel, occlusionFlag, entityMinX, entityMinY);
}

// client!uc.a (III[[[BIBII)V
void SceneGraph::setShapedTile(jint camX, jint camZ, jint camY, jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > occlusionData, jint occlusionLevel, jbyte occlusionFlag, jint entityMinX, jint entityMinY) {
    SceneGraph::drawCycle++;
    SceneGraph::visibleTileCount = 0;
    jint minX = entityMinX - 16;
    jint maxX = entityMinX + 16;
    jint minY = entityMinY - 16;
    jint maxY = entityMinY + 16;
    jint x = 0;
    jint y = 0;
    jint farX = 0;
    for (jint lvl = SceneGraph::startLevel; lvl < SceneGraph::levels; lvl++) {
        jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > levelTiles = SceneGraph::tiles[lvl];
        for (x = LightingManager::visibleMinX; x < LightingManager::visibleMaxX; x++) {
            const jvm::JArray<jvm::Ref<Tile> >& column = levelTiles[x];
            for (y = LightingManager::visibleMinY; y < LightingManager::visibleMaxY; y++) {
                jvm::Borrowed<Tile> tile = column[y];
                if (tile != nullptr) {
                    if (SceneGraph::visibleTiles[x + SceneGraph::visibility - SceneGraph::cameraTileX][y + SceneGraph::visibility - SceneGraph::cameraTileY] && ((occlusionData == nullptr) || (lvl < occlusionLevel) || (occlusionData[lvl][x][y] != occlusionFlag))) {
                        tile->visible = true;
                        tile->checkedBelowLevel = true;
                        tile->hasUpdated = tile->sceneryLen > 0;
                        SceneGraph::visibleTileCount++;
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
    jboolean isUnderwater = SceneGraph::tileHeights == SceneGraph::underwaterTileHeights;
    if (GlRenderer::enabled) {
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glPushMatrix();
        gl->glTranslatef((jfloat)(-camX), (jfloat)(-camZ), (jfloat)(-camY));
        if (isUnderwater) {
            UnderwaterMaterialRenderer::applyFogFade();
            MaterialManager::setMaterial(-1, 3);
            MaterialManager::renderingUnderwater = true;
            UnderwaterMaterialRenderer::enableSecondaryTexCoordArray();
            SceneGraph::lastUnderwaterColor = -1;
            SceneGraph::lastUnderwaterFogRange = -1;
            for (x = 0; x < SceneGraph::underwaterHdTiles[0].length(); x++) {
                jvm::Ref<GlTile> hdTile = SceneGraph::underwaterHdTiles[0][x];
                jfloat depth = 251.5f - (hdTile->blend ? 1.0f : 0.5f);
                if (hdTile->underwaterColor != SceneGraph::lastUnderwaterColor) {
                    SceneGraph::lastUnderwaterColor = hdTile->underwaterColor;
                    WaterMaterialRenderer::setUnderwaterColor(hdTile->underwaterColor);
                    FogManager::setFogColor(WaterMaterialRenderer::getWaterFogColor());
                }
                hdTile->renderTiles(SceneGraph::tiles, depth, false);
            }
            UnderwaterMaterialRenderer::disableSecondaryTexCoordArray();
        } else {
            x = SceneGraph::startLevel;
            while (true) {
                if (x >= SceneGraph::levels) {
                    LightingManager::renderLightMeshes(SceneGraph::cameraTileX, SceneGraph::cameraTileY, SceneGraph::tiles);
                    break;
                }
                for (y = 0; y < SceneGraph::underwaterHdTiles[x].length(); y++) {
                    jvm::Ref<GlTile> hdTile = SceneGraph::underwaterHdTiles[x][y];
                    jfloat depth = 201.5f - (jfloat)x * 50.0f - (hdTile->blend ? 1.0f : 0.5f);
                    if (hdTile->texture != -1 && Rasteriser::textureProvider->getMaterialType(hdTile->texture) == MaterialManager::WATER && Preferences::highWaterDetail) {
                        WaterMaterialRenderer::setUnderwaterColor(hdTile->underwaterColor);
                    }
                    hdTile->renderTiles(SceneGraph::tiles, depth, false);
                }
                if (x == 0 && Preferences::sceneryShadowsType > 0) {
                    GlRenderer::setDepthLayer(101.5f);
                    ShadowManager::renderShadowMapGL(SceneGraph::cameraTileX, SceneGraph::cameraTileY, SceneGraph::visibility, camZ, SceneGraph::visibleTiles, SceneGraph::tileHeights[0]);
                }
                x++;
            }
        }
        gl->glPopMatrix();
    }
    jint nearY = 0;
    jint farY = 0;
    jvm::Borrowed<Tile> tile;
    jint lvl = 0;
    jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > levelTiles;
    jint nearX = 0;
    jint dy = 0;
    for (lvl = SceneGraph::startLevel; lvl < SceneGraph::levels; lvl++) {
        levelTiles = SceneGraph::tiles[lvl];
        for (y = -SceneGraph::visibility; y <= 0; y++) {
            nearX = SceneGraph::cameraTileX + y;
            farX = SceneGraph::cameraTileX - y;
            if ((nearX >= LightingManager::visibleMinX) || (farX < LightingManager::visibleMaxX)) {
                for (dy = -SceneGraph::visibility; dy <= 0; dy++) {
                    nearY = SceneGraph::cameraTileY + dy;
                    farY = SceneGraph::cameraTileY - dy;
                    if (nearX >= LightingManager::visibleMinX) {
                        if (nearY >= LightingManager::visibleMinY) {
                            tile = levelTiles[nearX][nearY];
                            if (tile != nullptr && tile->visible) {
                                SceneGraph::renderTile(tile, true);
                            }
                        }
                        if (farY < LightingManager::visibleMaxY) {
                            tile = levelTiles[nearX][farY];
                            if (tile != nullptr && tile->visible) {
                                SceneGraph::renderTile(tile, true);
                            }
                        }
                    }
                    if (farX < LightingManager::visibleMaxX) {
                        if (nearY >= LightingManager::visibleMinY) {
                            tile = levelTiles[farX][nearY];
                            if (tile != nullptr && tile->visible) {
                                SceneGraph::renderTile(tile, true);
                            }
                        }
                        if (farY < LightingManager::visibleMaxY) {
                            tile = levelTiles[farX][farY];
                            if (tile != nullptr && tile->visible) {
                                SceneGraph::renderTile(tile, true);
                            }
                        }
                    }
                    if (SceneGraph::visibleTileCount == 0) {
                        if (!isUnderwater) {
                            MiniMenu::walkPending = false;
                        }
                        return;
                    }
                }
            }
        }
    }
    for (lvl = SceneGraph::startLevel; lvl < SceneGraph::levels; lvl++) {
        levelTiles = SceneGraph::tiles[lvl];
        for (y = -SceneGraph::visibility; y <= 0; y++) {
            nearX = SceneGraph::cameraTileX + y;
            farX = SceneGraph::cameraTileX - y;
            if ((nearX >= LightingManager::visibleMinX) || (farX < LightingManager::visibleMaxX)) {
                for (dy = -SceneGraph::visibility; dy <= 0; dy++) {
                    nearY = SceneGraph::cameraTileY + dy;
                    farY = SceneGraph::cameraTileY - dy;
                    if (nearX >= LightingManager::visibleMinX) {
                        if (nearY >= LightingManager::visibleMinY) {
                            tile = levelTiles[nearX][nearY];
                            if (tile != nullptr && tile->visible) {
                                SceneGraph::renderTile(tile, false);
                            }
                        }
                        if (farY < LightingManager::visibleMaxY) {
                            tile = levelTiles[nearX][farY];
                            if (tile != nullptr && tile->visible) {
                                SceneGraph::renderTile(tile, false);
                            }
                        }
                    }
                    if (farX < LightingManager::visibleMaxX) {
                        if (nearY >= LightingManager::visibleMinY) {
                            tile = levelTiles[farX][nearY];
                            if (tile != nullptr && tile->visible) {
                                SceneGraph::renderTile(tile, false);
                            }
                        }
                        if (farY < LightingManager::visibleMaxY) {
                            tile = levelTiles[farX][farY];
                            if (tile != nullptr && tile->visible) {
                                SceneGraph::renderTile(tile, false);
                            }
                        }
                    }
                    if (SceneGraph::visibleTileCount == 0) {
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

// client!lg.a (I)V
void SceneGraph::setBaseLevel(jint level) {
    SceneGraph::startLevel = level;
    for (jint x = 0; x < SceneGraph::width; x++) {
        for (jint y = 0; y < SceneGraph::length; y++) {
            if (SceneGraph::tiles[level][x][y] == nullptr) {
                SceneGraph::tiles[level][x][y] = jvm::jnew<Tile>(level, x, y);
            }
        }
    }
}

// client!fh.a (IIIILclient!th;JLclient!th;Lclient!th;)V
void SceneGraph::setObjStack(jint level, jint x, jint y, jint zFine, jvm::Ref<Entity> primary, jlong key, jvm::Ref<Entity> secondary, jvm::Ref<Entity> tertiary) {
    jvm::Ref<ObjStackEntity> entity = jvm::jnew<ObjStackEntity>();
    entity->primary = primary;
    entity->xFine = x * 128 + 64;
    entity->yFine = y * 128 + 64;
    entity->zFine = zFine;
    entity->key = key;
    entity->secondary = secondary;
    entity->tertiary = tertiary;
    jint maxSupportHeight = 0;
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    if (tile != nullptr) {
        for (jint i = 0; i < tile->sceneryLen; i++) {
            jvm::Ref<Scenery> scenery = tile->scenery[i];
            if ((scenery->key & INT64_C(4194304)) == INT64_C(4194304)) {
                jint minY = scenery->entity->getMinY();
                if (minY != -32768 && minY < maxSupportHeight) {
                    maxSupportHeight = minY;
                }
            }
        }
    }
    entity->heightOffset = -maxSupportHeight;
    if (SceneGraph::tiles[level][x][y] == nullptr) {
        SceneGraph::tiles[level][x][y] = jvm::jnew<Tile>(level, x, y);
    }
    SceneGraph::tiles[level][x][y]->objStack = entity;
}

// client!fh.a (Lclient!th;IIIII)V
void SceneGraph::mergeEntityNormals(jvm::Ref<Entity> entity, jint level, jint x, jint y, jint xSize, jint ySize) {
    jboolean sameLevel = true;
    jint startX = x;
    jint endX = x + xSize;
    jint startY = y - 1;
    jint endY = y + ySize;
    for (jint lvl = level; lvl <= level + 1; lvl++) {
        if (lvl != SceneGraph::levels) {
            for (jint tx = startX; tx <= endX; tx++) {
                if (tx >= 0 && tx < SceneGraph::width) {
                    for (jint ty = startY; ty <= endY; ty++) {
                        if (ty >= 0 && ty < SceneGraph::length && (!sameLevel || (tx >= endX) || (ty >= endY) || (ty < y && tx != x))) {
                            jvm::Ref<Tile> tile = SceneGraph::tiles[lvl][tx][ty];
                            if (tile != nullptr) {
                                jint heightDelta = (SceneGraph::tileHeights[lvl][tx][ty] + SceneGraph::tileHeights[lvl][tx + 1][ty] + SceneGraph::tileHeights[lvl][tx][ty + 1] + SceneGraph::tileHeights[lvl][tx + 1][ty + 1]) / 4 - (SceneGraph::tileHeights[level][x][y] + SceneGraph::tileHeights[level][x + 1][y] + SceneGraph::tileHeights[level][x][y + 1] + SceneGraph::tileHeights[level][x + 1][y + 1]) / 4;
                                jvm::Ref<Wall> wall = tile->wall;
                                if (wall != nullptr) {
                                    if (wall->primary->canMerge()) {
                                        entity->mergeNormals(wall->primary, (tx - x) * 128 + (1 - xSize) * 64, heightDelta, (ty - y) * 128 + (1 - ySize) * 64, sameLevel);
                                    }
                                    if (wall->secondary != nullptr && wall->secondary->canMerge()) {
                                        entity->mergeNormals(wall->secondary, (tx - x) * 128 + (1 - xSize) * 64, heightDelta, (ty - y) * 128 + (1 - ySize) * 64, sameLevel);
                                    }
                                }
                                for (jint i = 0; i < tile->sceneryLen; i++) {
                                    jvm::Ref<Scenery> s = tile->scenery[i];
                                    if (s != nullptr && s->entity->canMerge() && ((tx == s->xMin) || (tx == startX)) && ((ty == s->yMin) || (ty == startY))) {
                                        jint sWidth = s->xMax + 1 - s->xMin;
                                        jint sLength = s->yMax + 1 - s->yMin;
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

// client!bh.a (IIII)V
void SceneGraph::setWallDecoration(jint level, jint x, jint y, jint walloff) {
    jvm::Ref<Tile> tile = SceneGraph::tiles[level][x][y];
    if (tile == nullptr) {
        return;
    }
    jvm::Ref<WallDecor> wallDecor = tile->wallDecor;
    if (wallDecor != nullptr) {
        wallDecor->xOffset = wallDecor->xOffset * walloff / 16;
        wallDecor->yOffset = wallDecor->yOffset * walloff / 16;
    }
}

// client!s.a ([[F[[B[[B[Lclient!gi;II[[F[[B[[B[[II[[F)V
void SceneGraph::buildGlLighting(jvm::JArray<jvm::JArray<jfloat> > normalsX, jvm::JArray<jvm::JArray<jbyte> > overlays, jvm::JArray<jvm::JArray<jbyte> > rotations, jvm::JArray<jvm::Ref<Light> > lights, jint level, jint lightCount, jvm::JArray<jvm::JArray<jfloat> > normalsZ, jvm::JArray<jvm::JArray<jbyte> > shapes, jvm::JArray<jvm::JArray<jbyte> > underlays, jvm::JArray<jvm::JArray<jint> > heights, jvm::JArray<jvm::JArray<jfloat> > normalsY) {
    for (jint i = 0; i < lightCount; i++) {
        jvm::Ref<Light> light = lights[i];
        if (light->level == level) {
            jint spanOffset = 0;
            jvm::Ref<LightMesh> lightMesh = jvm::jnew<LightMesh>();
            jint minX = (light->x >> 7) - light->radius;
            jint minY = (light->y >> 7) - light->radius;
            if (minY < 0) {
                spanOffset = -minY;
                minY = 0;
            }
            jint maxY = light->radius + (light->y >> 7);
            if (maxY > 103) {
                maxY = 103;
            }
            jint y = 0;
            jshort span = 0;
            jint startX = 0;
            jint endX = 0;
            jint x = 0;
            jint overlayId = 0;
            jboolean rightOpen = false;
            jint adjEnd = 0;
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
                    jint underlayId = overlays[x][y] & 0xFF;
                    overlayId = underlays[x][y] & 0xFF;
                    jboolean hasOverlay = false;
                    jvm::Ref<FloType> floType;
                    jvm::JArray<jint> underlayVerts;
                    jvm::JArray<jint> overlayVerts;
                    if (underlayId == 0) {
                        if (overlayId == 0) {
                            continue;
                        }
                        floType = FloTypeList::get(overlayId - 1);
                        if (floType->baseColor == -1) {
                            continue;
                        }
                        if (shapes[x][y] != 0) {
                            underlayVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[shapes[x][y]];
                            lightMesh->indexCapacity += ((underlayVerts.length() >> 1) - 2) * 3;
                            lightMesh->vertexCapacity += underlayVerts.length() >> 1;
                            continue;
                        }
                    } else if (overlayId != 0) {
                        floType = FloTypeList::get(overlayId - 1);
                        jbyte shape = 0;
                        if (floType->baseColor == -1) {
                            shape = shapes[x][y];
                            if (shape != 0) {
                                overlayVerts = SceneGraph::OVERLAY_SHAPE_VERTICES[shape];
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
                    jvm::Ref<Scenery> scenery = SceneGraph::getScenery(level, x, y);
                    if (scenery != nullptr) {
                        jint locShape = (jint)(scenery->key >> 14) & 0x3F;
                        if (locShape == 9) {
                            overlayVerts = nullptr;
                            jint orientation = (jint)(scenery->key >> 20) & 0x3;
                            jboolean leftOpen = false;
                            jshort adjSpan = 0;
                            jint adjStart = 0;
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
                                    overlayVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[0];
                                } else if (leftOpen) {
                                    overlayVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[1];
                                } else if (rightOpen) {
                                    overlayVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[1];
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
                                    overlayVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[0];
                                } else if (leftOpen) {
                                    overlayVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[1];
                                } else if (rightOpen) {
                                    overlayVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[1];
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
                        overlayVerts = SceneGraph::OVERLAY_SHAPE_VERTICES[shapes[x][y]];
                        underlayVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[shapes[x][y]];
                        lightMesh->indexCapacity += ((underlayVerts.length() >> 1) - 2) * 3;
                        lightMesh->indexCapacity += ((overlayVerts.length() >> 1) - 2) * 3;
                        lightMesh->vertexCapacity += underlayVerts.length() >> 1;
                        lightMesh->vertexCapacity += overlayVerts.length() >> 1;
                    } else {
                        underlayVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[0];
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
                    jint underlayId2 = underlays[x][y] & 0xFF;
                    overlayId = overlays[x][y] & 0xFF;
                    jbyte rotation = rotations[x][y];
                    jboolean hasOverlay2 = false;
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
                            SceneGraph::applyLightToTile(normalsX, heights, x, normalsZ, y, SceneGraph::UNDERLAY_SHAPE_VERTICES[shapes[x][y]], lightMesh, light, normalsY, (jint)rotations[x][y]);
                            continue;
                        }
                    } else if (underlayId2 != 0) {
                        floType2 = FloTypeList::get(underlayId2 - 1);
                        if (floType2->baseColor == -1) {
                            SceneGraph::applyLightToTile(normalsX, heights, x, normalsZ, y, SceneGraph::OVERLAY_SHAPE_VERTICES[shapes[x][y]], lightMesh, light, normalsY, (jint)rotations[x][y]);
                            continue;
                        }
                        jbyte shape2 = shapes[x][y];
                        if (shape2 != 0) {
                            hasOverlay2 = true;
                        }
                    }
                    jvm::Ref<Scenery> scenery2 = SceneGraph::getScenery(level, x, y);
                    if (scenery2 != nullptr) {
                        jint locShape2 = (jint)(scenery2->key >> 14) & 0x3F;
                        if (locShape2 == 9) {
                            jvm::JArray<jint> shapeVerts = nullptr;
                            jint orientation2 = (jint)(scenery2->key >> 20) & 0x3;
                            jint adjEnd2 = 0;
                            jboolean rightOpen2 = false;
                            jshort adjSpan2 = 0;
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
                                    shapeVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[0];
                                } else if (rightOpen) {
                                    shapeVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[1];
                                    rotation = (jbyte)1;
                                } else if (rightOpen2) {
                                    shapeVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[1];
                                    rotation = (jbyte)3;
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
                                    shapeVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[0];
                                } else if (rightOpen) {
                                    rotation = (jbyte)0;
                                    shapeVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[1];
                                } else if (rightOpen2) {
                                    shapeVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[1];
                                    rotation = (jbyte)2;
                                }
                            }
                            if (shapeVerts != nullptr) {
                                SceneGraph::applyLightToTile(normalsX, heights, x, normalsZ, y, shapeVerts, lightMesh, light, normalsY, (jint)rotation);
                            }
                            continue;
                        }
                    }
                    if (hasOverlay2) {
                        SceneGraph::applyLightToTile(normalsX, heights, x, normalsZ, y, SceneGraph::OVERLAY_SHAPE_VERTICES[shapes[x][y]], lightMesh, light, normalsY, (jint)rotations[x][y]);
                        SceneGraph::applyLightToTile(normalsX, heights, x, normalsZ, y, SceneGraph::UNDERLAY_SHAPE_VERTICES[shapes[x][y]], lightMesh, light, normalsY, (jint)rotations[x][y]);
                    } else {
                        SceneGraph::applyLightToTile(normalsX, heights, x, normalsZ, y, SceneGraph::UNDERLAY_SHAPE_VERTICES[0], lightMesh, light, normalsY, (jint)rotation);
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

// client!pi.a ([[[B[[B[[B[[I[[F[[I[[B[[B[[FI[[F[[I[[I[[II)[Lclient!hg;
jvm::JArray<jvm::Ref<GlTile> > SceneGraph::buildGlPlainTiles(jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > renderFlags3D, jvm::JArray<jvm::JArray<jbyte> > overlayShapes, jvm::JArray<jvm::JArray<jbyte> > underlays, jvm::JArray<jvm::JArray<jint> > tileColors, jvm::JArray<jvm::JArray<jfloat> > normalsX, jvm::JArray<jvm::JArray<jint> > waterColors, jvm::JArray<jvm::JArray<jbyte> > overlays, jvm::JArray<jvm::JArray<jbyte> > shapes, jvm::JArray<jvm::JArray<jfloat> > normalsY, jint level, jvm::JArray<jvm::JArray<jfloat> > normalsZ, jvm::JArray<jvm::JArray<jint> > colorsNE, jvm::JArray<jvm::JArray<jint> > colorsSE, jvm::JArray<jvm::JArray<jint> > waterTileColors) {
    jvm::JArray<jvm::JArray<jint> > textureKeys = jvm::newArray2D<jint>(105, 105);
    jint tx = 0;
    for (jint x = 1; x <= 103; x++) {
        for (tx = 1; tx <= 103; tx++) {
            jbyte underlayId = underlays[x][tx];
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
    jint renderLevel = 0;
    jint waterColor = 0;
    jint texKeyNE = 0;
    jint ty = 0;
    for (tx = 1; tx <= 102; tx++) {
        for (ty = 1; ty <= 102; ty++) {
            if (underlays[tx][ty] != 0) {
                jvm::JArray<jint> shapeVerts;
                if (overlays[tx][ty] == 0) {
                    shapeVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[0];
                } else {
                    shapeVerts = SceneGraph::OVERLAY_SHAPE_VERTICES[overlayShapes[tx][ty]];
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
                jlong hashNE = (jlong)renderLevel | ((jlong)texKeyNE << 32);
                jint texKeyNW = textureKeys[tx][ty + 1];
                jint texKeySE = textureKeys[tx + 1][ty + 1];
                jlong hashNW = ((jlong)texKeyNW << 32) | (jlong)renderLevel;
                jint vertCount = shapeVerts.length() / 2;
                jlong hashSW = (jlong)renderLevel | ((jlong)waterColor << 32);
                jvm::Ref<GlTile> glTile = jvm::jcast<GlTile>(tileTable->get(hashSW));
                if (glTile == nullptr) {
                    glTile = jvm::jnew<GlTile>((waterColor >> 16) - 1, (jfloat)(waterColor & 0xFFFF), false, waterTileColors != nullptr, renderLevel);
                    tileTable->put(glTile, hashSW);
                }
                glTile->faceCapacity++;
                glTile->vertexCapacity += vertCount;
                if (hashNE != hashSW) {
                    glTile = jvm::jcast<GlTile>(tileTable->get(hashNE));
                    if (glTile == nullptr) {
                        glTile = jvm::jnew<GlTile>((texKeyNE >> 16) - 1, (jfloat)(texKeyNE & 0xFFFF), false, waterTileColors != nullptr, renderLevel);
                        tileTable->put(glTile, hashNE);
                    }
                    glTile->faceCapacity++;
                    glTile->vertexCapacity += vertCount;
                }
                jlong hashSE = ((jlong)texKeySE << 32) | (jlong)renderLevel;
                if (hashSE != hashSW && hashSE != hashNE) {
                    glTile = jvm::jcast<GlTile>(tileTable->get(hashSE));
                    if (glTile == nullptr) {
                        glTile = jvm::jnew<GlTile>((texKeySE >> 16) - 1, (jfloat)(texKeySE & 0xFFFF), false, waterTileColors != nullptr, renderLevel);
                        tileTable->put(glTile, hashSE);
                    }
                    glTile->vertexCapacity += vertCount;
                    glTile->faceCapacity++;
                }
                if (hashNW != hashSW && hashNE != hashNW && hashNW != hashSE) {
                    glTile = jvm::jcast<GlTile>(tileTable->get(hashNW));
                    if (glTile == nullptr) {
                        glTile = jvm::jnew<GlTile>((texKeyNW >> 16) - 1, (jfloat)(texKeyNW & 0xFFFF), false, waterTileColors != nullptr, renderLevel);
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
            jbyte underlay = underlays[tx][ty];
            if (underlay != 0) {
                if ((renderFlags3D[level][tx][ty] & 0x8) != 0) {
                    renderLevel = 0;
                } else if ((renderFlags3D[1][tx][ty] & 0x2) == 2 && level > 0) {
                    renderLevel = level - 1;
                } else {
                    renderLevel = level;
                }
                waterColor = 0;
                jvm::JArray<jboolean> triFlags = nullptr;
                texKeyNE = 128;
                if (waterColors != nullptr) {
                    texKeyNE = (jvm::iushr(waterColors[tx][ty], 24)) << 3;
                    waterColor = waterColors[tx][ty] & 0xFFFFFF;
                }
                jint keySW = 0;
                jint keySE = 0;
                jvm::JArray<jint> verts;
                jbyte rotation = 0;
                jint keyNE = 0;
                jint keyNW = 0;
                if (overlays[tx][ty] == 0) {
                    keySW = underlay == underlays[tx - 1][ty - 1] ? 1 : -1;
                    verts = SceneGraph::UNDERLAY_SHAPE_VERTICES[0];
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
                    jint diffSWNE = keySW - keySE;
                    jint diffNESW = keyNE - keyNW;
                    if (diffNESW < 0) {
                        diffNESW = -diffNESW;
                    }
                    if (diffSWNE < 0) {
                        diffSWNE = -diffSWNE;
                    }
                    rotation = (jbyte)(diffNESW <= diffSWNE ? 0 : 1);
                    shapes[tx][ty] = rotation;
                } else {
                    verts = SceneGraph::OVERLAY_SHAPE_VERTICES[overlayShapes[tx][ty]];
                    triFlags = SceneGraph::OVERLAY_TRIANGLE_FLAGS[overlayShapes[tx][ty]];
                    rotation = shapes[tx][ty];
                    if (verts.length() == 0) {
                        continue;
                    }
                }
                keySW = textureKeys[tx][ty];
                keyNE = textureKeys[tx + 1][ty];
                keySE = textureKeys[tx + 1][ty + 1];
                jlong tilHashSW = ((jlong)keySW << 32) | (jlong)waterColor;
                jlong tilHashNE = ((jlong)keyNE << 32) | (jlong)waterColor;
                jlong tilHashSE = ((jlong)keySE << 32) | (jlong)waterColor;
                jint colorSW = colorsNE[tx][ty];
                keyNW = textureKeys[tx][ty + 1];
                jint colorNE = colorsNE[tx + 1][ty + 1];
                jint colorSE = colorsNE[tx + 1][ty];
                jlong tilHashNW = (jlong)waterColor | ((jlong)keyNW << 32);
                jint colorNW = colorsNE[tx][ty + 1];
                jint lightSW = tileColors[tx][ty];
                jint lightSE = tileColors[tx + 1][ty];
                jint lightNE = tileColors[tx + 1][ty + 1];
                jint lightNW = tileColors[tx][ty + 1];
                jint texNE = (keyNE >> 16) - 1;
                jint texSW = (keySW >> 16) - 1;
                jint texSE = (keySE >> 16) - 1;
                jvm::Ref<GlTile> target = jvm::jcast<GlTile>(tileTable->get(tilHashSW));
                [&]() { jboolean seq1 = keySW <= keySW; jint seq2 = SceneGraph::getTexturedColor(texSW, colorSW, lightSW); jboolean seq3 = keySW <= keySE; jboolean seq4 = keyNW >= keySW; jint seq5 = SceneGraph::getTexturedColor(texSW, colorNW, lightNW); jint seq6 = SceneGraph::getTexturedColor(texSW, colorNE, lightNE); SceneGraph::addGlTileVertices(waterTileColors, seq1, seq2, target, verts, ty, renderLevel, tx, seq3, normalsY, seq4, normalsX, texKeyNE, seq5, seq6, keySW <= keyNE, colorsSE, normalsZ, rotation, SceneGraph::getTexturedColor(texSW, colorSE, lightSE), triFlags); }();
                jint texNW = (keyNW >> 16) - 1;
                if (tilHashNE != tilHashSW) {
                    target = jvm::jcast<GlTile>(tileTable->get(tilHashNE));
                    [&]() { jboolean seq7 = keyNE <= keySW; jint seq8 = SceneGraph::getTexturedColor(texNE, colorSW, lightSW); jboolean seq9 = keySE >= keyNE; jboolean seq10 = keyNE <= keyNW; jint seq11 = SceneGraph::getTexturedColor(texNE, colorNW, lightNW); jint seq12 = SceneGraph::getTexturedColor(texNE, colorNE, lightNE); SceneGraph::addGlTileVertices(waterTileColors, seq7, seq8, target, verts, ty, renderLevel, tx, seq9, normalsY, seq10, normalsX, texKeyNE, seq11, seq12, keyNE <= keyNE, colorsSE, normalsZ, rotation, SceneGraph::getTexturedColor(texNE, colorSE, lightSE), triFlags); }();
                }
                if (tilHashSE != tilHashSW && tilHashSE != tilHashNE) {
                    target = jvm::jcast<GlTile>(tileTable->get(tilHashSE));
                    [&]() { jboolean seq13 = keySW >= keySE; jint seq14 = SceneGraph::getTexturedColor(texSE, colorSW, lightSW); jboolean seq15 = keySE <= keySE; jboolean seq16 = keySE <= keyNW; jint seq17 = SceneGraph::getTexturedColor(texSE, colorNW, lightNW); jint seq18 = SceneGraph::getTexturedColor(texSE, colorNE, lightNE); SceneGraph::addGlTileVertices(waterTileColors, seq13, seq14, target, verts, ty, renderLevel, tx, seq15, normalsY, seq16, normalsX, texKeyNE, seq17, seq18, keyNE >= keySE, colorsSE, normalsZ, rotation, SceneGraph::getTexturedColor(texSE, colorSE, lightSE), triFlags); }();
                }
                if (tilHashNW != tilHashSW && tilHashNW != tilHashNE && tilHashNW != tilHashSE) {
                    target = jvm::jcast<GlTile>(tileTable->get(tilHashNW));
                    [&]() { jboolean seq19 = keyNW <= keySW; jint seq20 = SceneGraph::getTexturedColor(texNW, colorSW, lightSW); jboolean seq21 = keyNW <= keySE; jboolean seq22 = keyNW >= keyNW; jint seq23 = SceneGraph::getTexturedColor(texNW, colorNW, lightNW); jint seq24 = SceneGraph::getTexturedColor(texNW, colorNE, lightNE); SceneGraph::addGlTileVertices(waterTileColors, seq19, seq20, target, verts, ty, renderLevel, tx, seq21, normalsY, seq22, normalsX, texKeyNE, seq23, seq24, keyNE >= keyNW, colorsSE, normalsZ, rotation, SceneGraph::getTexturedColor(texNW, colorSE, lightSE), triFlags); }();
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
    jvm::JArray<jlong> keys = jvm::JArray<jlong>(tx);
    for (renderLevel = 0; renderLevel < tx; renderLevel++) {
        keys[renderLevel] = result[renderLevel]->key;
    }
    ArrayUtils::sort(keys, jvm::CovariantArray<GlTile>(result));
    return result;
}

// client!ec.a ([[IZILclient!hg;[IIIIZ[[FZI[[FIIIZ[[I[[FBI[Z)V
void SceneGraph::addGlTileVertices(jvm::JArray<jvm::JArray<jint> > waterTileColors, jboolean swInRange, jint colorSW, jvm::Ref<GlTile> glTile, jvm::JArray<jint> vertices, jint y, jint renderLevel, jint x, jboolean neInRange, jvm::JArray<jvm::JArray<jfloat> > normalsY, jboolean nwInRange, jvm::JArray<jvm::JArray<jfloat> > normalsX, jint texScale, jint colorNW, jint colorNE, jboolean seInRange, jvm::JArray<jvm::JArray<jint> > heights, jvm::JArray<jvm::JArray<jfloat> > normalsZ, jbyte rotation, jint colorSE, jvm::JArray<jboolean> triFlags) {
    jint packedSW = (colorSW << 8) + (swInRange ? 255 : 0);
    jint packedNE = (neInRange ? 255 : 0) + (colorNE << 8);
    jvm::JArray<jint> vertIndices = jvm::JArray<jint>(vertices.length() / 2);
    jint packedNW = (nwInRange ? 255 : 0) + (colorNW << 8);
    jint packedSE = (colorSE << 8) + (seInRange ? 255 : 0);
    for (jint i = 0; i < vertIndices.length(); i++) {
        jint vx = vertices[i + i];
        jvm::JArray<jvm::JArray<jint> > heightsToUse = (waterTileColors == nullptr) || (triFlags == nullptr) || !triFlags[i] ? heights : waterTileColors;
        jint vy = vertices[i + i + 1];
        vertIndices[i] = SceneGraph::computeGlTileVertex(packedNW, (jfloat)texScale, packedSW, packedSE, waterTileColors, heightsToUse, x, normalsZ, packedNE, (jint)rotation, false, glTile, normalsY, y, vx, normalsX, vy);
    }
    glTile->addFace(renderLevel, x, y, vertIndices, nullptr, false);
}

// client!ge.a (IIIIIIII)V
void SceneGraph::addLocModel(jint locIndex, jint x, jint plane, jint orientation, jint y, jint locType, jint layer) {
    if ((x < 1) || (y < 1) || (x > 102) || (y > 102)) {
        return;
    }
    jint transformedPlane = 0;
    if (!SceneGraph::allLevelsAreVisible() && (SceneGraph::renderFlags[0][x][y] & 0x2) == 0) {
        transformedPlane = plane;
        if ((SceneGraph::renderFlags[plane][x][y] & 0x8) != 0) {
            transformedPlane = 0;
        }
        if (transformedPlane != SceneGraph::centralPlane) {
            return;
        }
    }
    transformedPlane = plane;
    if (plane < 3 && (SceneGraph::renderFlags[1][x][y] & 0x2) == 2) {
        transformedPlane = plane + 1;
    }
    SceneGraph::addGroundDecorEntity(y, x, plane, layer, transformedPlane, PathFinder::collisionMaps[plane]);
    if (locIndex >= 0) {
        jboolean savedShowGroundDecor = Preferences::showGroundDecorations;
        Preferences::showGroundDecorations = true;
        SceneGraph::addLoc(transformedPlane, false, plane, false, PathFinder::collisionMaps[plane], locIndex, locType, x, y, orientation);
        Preferences::showGroundDecorations = savedShowGroundDecor;
    }
}

// client!af.a (IIIIIILclient!th;IJ)Z
jboolean SceneGraph::addEntity(jint level, jint x, jint y, jint zFine, jint xSize, jint ySize, jvm::Ref<Entity> entity, jlong key) {
    if (entity == nullptr) {
        return true;
    } else {
        jint xFine = x * 128 + xSize * 64;
        jint yFine = y * 128 + ySize * 64;
        return SceneGraph::addSceneryEntity(level, x, y, xSize, ySize, xFine, yFine, zFine, entity, 0, false, key);
    }
}

// client!ac.a (IIII)I
jint SceneGraph::getRenderLevel(jint y, jint x, jint plane) {
    if ((SceneGraph::renderFlags[plane][x][y] & 0x8) == 0) {
        return (plane <= 0) || ((SceneGraph::renderFlags[1][x][y] & 0x2) == 0) ? plane : plane - 1;
    } else {
        return 0;
    }
}

// client!ke.a (Lclient!rh;IIIIIIIZ)V
void SceneGraph::drawPlainTile(jvm::Ref<PlainTile> tile, jint level, jint sinPitch, jint cosPitch, jint cosYaw, jint sinYaw, jint tileX, jint tileY, jboolean glEnabled) {
    jint xSW = 0;
    jint x0 = xSW = (tileX << 7) - SceneGraph::cameraX;
    jint ySW = 0;
    jint y0 = ySW = (tileY << 7) - SceneGraph::cameraY;
    jint xNE = 0;
    jint x1 = xNE = x0 + 128;
    jint yNW = 0;
    jint y1 = yNW = y0 + 128;
    jint heightSW = SceneGraph::tileHeights[level][tileX][tileY] - SceneGraph::cameraZ;
    jint heightSE = SceneGraph::tileHeights[level][tileX + 1][tileY] - SceneGraph::cameraZ;
    jint heightNE = SceneGraph::tileHeights[level][tileX + 1][tileY + 1] - SceneGraph::cameraZ;
    jint heightNW = SceneGraph::tileHeights[level][tileX][tileY + 1] - SceneGraph::cameraZ;
    jint temp = (y0 * cosYaw + x0 * sinYaw) >> 16;
    jint rotYSW = (y0 * sinYaw - x0 * cosYaw) >> 16;
    jint rotXSW = temp;
    jint screenZSW = (heightSW * cosPitch - rotYSW * sinPitch) >> 16;
    jint depthSW = (heightSW * sinPitch + rotYSW * cosPitch) >> 16;
    jint savedZSW = screenZSW;
    if (depthSW < 50) {
        return;
    }
    temp = (ySW * cosYaw + x1 * sinYaw) >> 16;
    jint rotYSE = (ySW * sinYaw - x1 * cosYaw) >> 16;
    x1 = temp;
    temp = (heightSE * cosPitch - rotYSE * sinPitch) >> 16;
    jint depthSE = (heightSE * sinPitch + rotYSE * cosPitch) >> 16;
    heightSE = temp;
    if (depthSE < 50) {
        return;
    }
    temp = (y1 * cosYaw + xNE * sinYaw) >> 16;
    y1 = (y1 * sinYaw - xNE * cosYaw) >> 16;
    jint rotXNE = temp;
    temp = (heightNE * cosPitch - y1 * sinPitch) >> 16;
    y1 = (heightNE * sinPitch + y1 * cosPitch) >> 16;
    heightNE = temp;
    if (y1 < 50) {
        return;
    }
    temp = (yNW * cosYaw + xSW * sinYaw) >> 16;
    jint rotYNW = (yNW * sinYaw - xSW * cosYaw) >> 16;
    jint rotXNW = temp;
    temp = (heightNW * cosPitch - rotYNW * sinPitch) >> 16;
    jint depthNW = (heightNW * sinPitch + rotYNW * cosPitch) >> 16;
    if (depthNW < 50) {
        return;
    }
    jint screenXSW = Rasteriser::centerX + jvm::idiv((rotXSW << 9), depthSW);
    jint screenYSW = Rasteriser::centerY + jvm::idiv((savedZSW << 9), depthSW);
    jint screenXSE = Rasteriser::centerX + jvm::idiv((x1 << 9), depthSE);
    jint screenYSE = Rasteriser::centerY + jvm::idiv((heightSE << 9), depthSE);
    jint screenXNE = Rasteriser::centerX + jvm::idiv((rotXNE << 9), y1);
    jint screenYNE = Rasteriser::centerY + jvm::idiv((heightNE << 9), y1);
    jint screenXNW = Rasteriser::centerX + jvm::idiv((rotXNW << 9), depthNW);
    jint screenYNW = Rasteriser::centerY + jvm::idiv((temp << 9), depthNW);
    Rasteriser::alpha = 0;
    jint avgColor = 0;
    if ((screenXNE - screenXNW) * (screenYSE - screenYNW) - (screenYNE - screenYNW) * (screenXSE - screenXNW) > 0) {
        if (MiniMenu::walkPending && SceneGraph::isRectVisible(MiniMenu::walkDestTileX + Rasteriser::centerX, MiniMenu::walkDestTileY + Rasteriser::centerY, screenYNE, screenYNW, screenYSE, screenXNE, screenXNW, screenXSE)) {
            MiniMenu::clickTileX = tileX;
            MiniMenu::clickTileY = tileY;
        }
        if (false && [&]() -> jboolean { jint seq1 = 0 + Rasteriser::centerX; return SceneGraph::isRectVisible(seq1, 0 + Rasteriser::centerY, screenYNE, screenYNW, screenYSE, screenXNE, screenXNW, screenXSE); }()) {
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
    if (false && [&]() -> jboolean { jint seq2 = 0 + Rasteriser::centerX; return SceneGraph::isRectVisible(seq2, 0 + Rasteriser::centerY, screenYSW, screenYSE, screenYNW, screenXSW, screenXSE, screenXNW); }()) {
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

// client!al.a (III)Z
jboolean SceneGraph::isTileOccluded(jint level, jint x, jint y) {
    jint cachedResult = SceneGraph::occlusionCache[level][x][y];
    if (cachedResult == -SceneGraph::drawCycle) {
        return false;
    } else if (cachedResult == SceneGraph::drawCycle) {
        return true;
    } else {
        jint xFine = x << 7;
        jint yFine = y << 7;
        if (SceneGraph::isOccluded(xFine + 1, SceneGraph::tileHeights[level][x][y], yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, SceneGraph::tileHeights[level][x + 1][y], yFine + 1) && SceneGraph::isOccluded(xFine + 128 - 1, SceneGraph::tileHeights[level][x + 1][y + 1], yFine + 128 - 1) && SceneGraph::isOccluded(xFine + 1, SceneGraph::tileHeights[level][x][y + 1], yFine + 128 - 1)) {
            SceneGraph::occlusionCache[level][x][y] = SceneGraph::drawCycle;
            return true;
        } else {
            SceneGraph::occlusionCache[level][x][y] = -SceneGraph::drawCycle;
            return false;
        }
    }
}

// client!mj.a (IIIII)Z
jboolean SceneGraph::projectToScreen(jint xOffset, jint zNear, jint zFar, jint yOffset, jint maxDepth) {
    jint rotatedX = (yOffset * SceneGraph::sinYaw + xOffset * SceneGraph::cosYaw) >> 16;
    jint rotatedY = (yOffset * SceneGraph::cosYaw - xOffset * SceneGraph::sinYaw) >> 16;
    jint nearDepth = (zNear * SceneGraph::sinPitch + rotatedY * SceneGraph::cosPitch) >> 16;
    jint nearScreenZ = (zNear * SceneGraph::cosPitch - rotatedY * SceneGraph::sinPitch) >> 16;
    if (nearDepth < 1) {
        nearDepth = 1;
    }
    jint nearScreenX = jvm::idiv((rotatedX << 9), nearDepth);
    jint nearScreenY = jvm::idiv((nearScreenZ << 9), nearDepth);
    jint farDepth = (zFar * SceneGraph::sinPitch + rotatedY * SceneGraph::cosPitch) >> 16;
    jint farScreenZ = (zFar * SceneGraph::cosPitch - rotatedY * SceneGraph::sinPitch) >> 16;
    if (farDepth < 1) {
        farDepth = 1;
    }
    jint farScreenX = jvm::idiv((rotatedX << 9), farDepth);
    jint farScreenY = jvm::idiv((farScreenZ << 9), farDepth);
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

// client!kd.a ([[F[[II[[FI[ILclient!fj;BLclient!gi;[[FI)V
void SceneGraph::applyLightToTile(jvm::JArray<jvm::JArray<jfloat> > normalsX, jvm::JArray<jvm::JArray<jint> > heights, jint x, jvm::JArray<jvm::JArray<jfloat> > normalsZ, jint y, jvm::JArray<jint> vertices, jvm::Ref<LightMesh> lightMesh, jvm::Ref<Light> light, jvm::JArray<jvm::JArray<jfloat> > normalsY, jint rotation) {
    jvm::JArray<jint> indices = jvm::JArray<jint>(vertices.length() / 2);
    for (jint i = 0; i < indices.length(); i++) {
        jint vx = vertices[i + i];
        jint vy = vertices[i + i + 1];
        jint tmp = 0;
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
        jfloat normalZ = 0;
        jfloat normalX = 0;
        jfloat normalY = 0;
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
            jfloat xFrac = (jfloat)vx / 128.0f;
            normalZ = normalsZ[x][y];
            jfloat lerpNZ = normalZ + (normalsZ[x + 1][y] - normalZ) * xFrac;
            jfloat lerpNX = normalX + xFrac * (normalsX[x + 1][y] - normalX);
            jfloat lerpNY = normalY + (normalsY[x + 1][y] - normalY) * xFrac;
            jfloat ny01 = normalsY[x][y + 1];
            jfloat lerpNYNext = ny01 + (normalsY[x + 1][y + 1] - ny01) * xFrac;
            jfloat nz01 = normalsZ[x][y + 1];
            jfloat yFrac = (jfloat)vy / 128.0f;
            normalY = lerpNY + (lerpNYNext - lerpNY) * yFrac;
            jfloat nx01 = normalsX[x][y + 1];
            jfloat lerpNXNext = nx01 + (normalsX[x + 1][y + 1] - nx01) * xFrac;
            jfloat lerpNZNext = nz01 + (normalsZ[x + 1][y + 1] - nz01) * xFrac;
            normalZ = lerpNZ + (lerpNZNext - lerpNZ) * yFrac;
            normalX = lerpNX + (lerpNXNext - lerpNX) * yFrac;
        }
        jint xFine = (x << 7) + vx;
        jint yFine = (y << 7) + vy;
        jint height = SceneGraph::interpolateHeight(vx, y, heights, x, vy);
        indices[i] = lightMesh->addVertex(light, xFine, height, yFine, normalY, normalZ, normalX);
    }
    lightMesh->addFan(indices);
}

// client!jj.a ()V
void SceneGraph::buildActiveOccluders() {
    SceneGraph::activeOccluderCount = 0;
    for (jint i = 0; i < SceneGraph::occluderCount; i++) {
        {
            jvm::Ref<Occluder> occluder = SceneGraph::occluders[i];
            jint offset = 0;
            if (SceneGraph::roofGroupMaxHeight != nullptr) {
                for (offset = 0; offset < SceneGraph::roofGroupMaxHeight.length(); offset++) {
                    if (SceneGraph::roofGroupMaxHeight[offset] != -1000000 && ((occluder->minZ <= SceneGraph::roofGroupMaxHeight[offset]) || (occluder->maxZ <= SceneGraph::roofGroupMaxHeight[offset])) && ((occluder->minX <= SceneGraph::roofGroupMaxX[offset]) || (occluder->maxX <= SceneGraph::roofGroupMaxX[offset])) && ((occluder->minX >= SceneGraph::roofGroupMinX[offset]) || (occluder->maxX >= SceneGraph::roofGroupMinX[offset])) && ((occluder->minY <= SceneGraph::roofGroupMaxZ[offset]) || (occluder->maxY <= SceneGraph::roofGroupMaxZ[offset])) && ((occluder->minY >= SceneGraph::roofGroupMinZ[offset]) || (occluder->maxY >= SceneGraph::roofGroupMinZ[offset]))) {
                        goto occluderLoop_continue1;
                    }
                }
            }
            jint rangeMin = 0;
            jint rangeMax = 0;
            jint distance = 0;
            jboolean visible = false;
            if (occluder->type == 1) {
                offset = occluder->minTileX + SceneGraph::visibility - SceneGraph::cameraTileX;
                if (offset >= 0 && offset <= SceneGraph::visibility + SceneGraph::visibility) {
                    rangeMin = occluder->minTileY + SceneGraph::visibility - SceneGraph::cameraTileY;
                    if (rangeMin < 0) {
                        rangeMin = 0;
                    }
                    rangeMax = occluder->maxTileY + SceneGraph::visibility - SceneGraph::cameraTileY;
                    if (rangeMax > SceneGraph::visibility + SceneGraph::visibility) {
                        rangeMax = SceneGraph::visibility + SceneGraph::visibility;
                    }
                    visible = false;
                    while (rangeMin <= rangeMax) {
                        if (SceneGraph::visibleTiles[offset][rangeMin++]) {
                            visible = true;
                            break;
                        }
                    }
                    if (visible) {
                        distance = SceneGraph::cameraX - occluder->minX;
                        if (distance > 32) {
                            occluder->direction = 1;
                        } else {
                            if (distance >= -32) {
                                continue;
                            }
                            occluder->direction = 2;
                            distance = -distance;
                        }
                        occluder->nearYSlope = jvm::idiv(((occluder->minY - SceneGraph::cameraY) << 8), distance);
                        occluder->farYSlope = jvm::idiv(((occluder->maxY - SceneGraph::cameraY) << 8), distance);
                        occluder->nearZSlope = jvm::idiv(((occluder->minZ - SceneGraph::cameraZ) << 8), distance);
                        occluder->farZSlope = jvm::idiv(((occluder->maxZ - SceneGraph::cameraZ) << 8), distance);
                        SceneGraph::activeOccluders[SceneGraph::activeOccluderCount++] = occluder;
                    }
                }
            } else if (occluder->type == 2) {
                offset = occluder->minTileY + SceneGraph::visibility - SceneGraph::cameraTileY;
                if (offset >= 0 && offset <= SceneGraph::visibility + SceneGraph::visibility) {
                    rangeMin = occluder->minTileX + SceneGraph::visibility - SceneGraph::cameraTileX;
                    if (rangeMin < 0) {
                        rangeMin = 0;
                    }
                    rangeMax = occluder->maxTileX + SceneGraph::visibility - SceneGraph::cameraTileX;
                    if (rangeMax > SceneGraph::visibility + SceneGraph::visibility) {
                        rangeMax = SceneGraph::visibility + SceneGraph::visibility;
                    }
                    visible = false;
                    while (rangeMin <= rangeMax) {
                        if (SceneGraph::visibleTiles[rangeMin++][offset]) {
                            visible = true;
                            break;
                        }
                    }
                    if (visible) {
                        distance = SceneGraph::cameraY - occluder->minY;
                        if (distance > 32) {
                            occluder->direction = 3;
                        } else {
                            if (distance >= -32) {
                                continue;
                            }
                            occluder->direction = 4;
                            distance = -distance;
                        }
                        occluder->farXSlope = jvm::idiv(((occluder->minX - SceneGraph::cameraX) << 8), distance);
                        occluder->nearXSlope = jvm::idiv(((occluder->maxX - SceneGraph::cameraX) << 8), distance);
                        occluder->nearZSlope = jvm::idiv(((occluder->minZ - SceneGraph::cameraZ) << 8), distance);
                        occluder->farZSlope = jvm::idiv(((occluder->maxZ - SceneGraph::cameraZ) << 8), distance);
                        SceneGraph::activeOccluders[SceneGraph::activeOccluderCount++] = occluder;
                    }
                }
            } else if (occluder->type == 4) {
                offset = occluder->minZ - SceneGraph::cameraZ;
                if (offset > 128) {
                    rangeMin = occluder->minTileY + SceneGraph::visibility - SceneGraph::cameraTileY;
                    if (rangeMin < 0) {
                        rangeMin = 0;
                    }
                    rangeMax = occluder->maxTileY + SceneGraph::visibility - SceneGraph::cameraTileY;
                    if (rangeMax > SceneGraph::visibility + SceneGraph::visibility) {
                        rangeMax = SceneGraph::visibility + SceneGraph::visibility;
                    }
                    if (rangeMin <= rangeMax) {
                        jint colMin = occluder->minTileX + SceneGraph::visibility - SceneGraph::cameraTileX;
                        if (colMin < 0) {
                            colMin = 0;
                        }
                        distance = occluder->maxTileX + SceneGraph::visibility - SceneGraph::cameraTileX;
                        if (distance > SceneGraph::visibility + SceneGraph::visibility) {
                            distance = SceneGraph::visibility + SceneGraph::visibility;
                        }
                        jboolean found = false;
                        for (jint col = colMin; col <= distance; col++) {
                            for (jint row = rangeMin; row <= rangeMax; row++) {
                                if (SceneGraph::visibleTiles[col][row]) {
                                    found = true;
                                    goto visibilitySearch_break2;
                                }
                            }
                        }
                        visibilitySearch_break2:;
                        if (found) {
                            occluder->direction = 5;
                            occluder->farXSlope = jvm::idiv(((occluder->minX - SceneGraph::cameraX) << 8), offset);
                            occluder->nearXSlope = jvm::idiv(((occluder->maxX - SceneGraph::cameraX) << 8), offset);
                            occluder->nearYSlope = jvm::idiv(((occluder->minY - SceneGraph::cameraY) << 8), offset);
                            occluder->farYSlope = jvm::idiv(((occluder->maxY - SceneGraph::cameraY) << 8), offset);
                            SceneGraph::activeOccluders[SceneGraph::activeOccluderCount++] = occluder;
                        }
                    }
                }
            }
        }
        occluderLoop_continue1:;
    }
}

// client!bi.a (IIIIIIII)Z
jboolean SceneGraph::isRectVisible(jint pointX, jint pointY, jint y0, jint y1, jint y2, jint x0, jint x1, jint x2) {
    if (pointY < y0 && pointY < y1 && pointY < y2) {
        return false;
    } else if (pointY > y0 && pointY > y1 && pointY > y2) {
        return false;
    } else if (pointX < x0 && pointX < x1 && pointX < x2) {
        return false;
    } else if (pointX > x0 && pointX > x1 && pointX > x2) {
        return false;
    } else {
        jint cross0 = (pointY - y0) * (x1 - x0) - (pointX - x0) * (y1 - y0);
        jint cross1 = (pointY - y2) * (x0 - x2) - (pointX - x2) * (y0 - y2);
        jint cross2 = (pointY - y1) * (x2 - x1) - (pointX - x1) * (y2 - y1);
        return cross0 * cross2 > 0 && cross2 * cross1 > 0;
    }
}

// client!lh.a (Lclient!fg;IIIIIIZ)V
void SceneGraph::drawShapedTile(jvm::Ref<ShapedTile> tile, jint sinPitch, jint cosPitch, jint cosYaw, jint sinYaw, jint tileX, jint tileY, jint level, jboolean glEnabled) {
    jint vertexCount = tile->vertexX.length();
    jint i = 0;
    jint dx = 0;
    jint dz = 0;
    jint dy = 0;
    jint rotX = 0;
    for (i = 0; i < vertexCount; i++) {
        dx = tile->vertexX[i] - SceneGraph::cameraX;
        dz = tile->vertexY[i] - SceneGraph::cameraZ;
        dy = tile->vertexZ[i] - SceneGraph::cameraY;
        rotX = (dy * cosYaw + dx * sinYaw) >> 16;
        jint rotY = (dy * sinYaw - dx * cosYaw) >> 16;
        jint scrZ = (dz * cosPitch - rotY * sinPitch) >> 16;
        jint depth = (dz * sinPitch + rotY * cosPitch) >> 16;
        if (depth < 50) {
            return;
        }
        if (tile->triangleTextureId != nullptr) {
            SceneGraph::projectedX[i] = rotX;
            SceneGraph::projectedY[i] = scrZ;
            SceneGraph::projectedZ[i] = depth;
        }
        SceneGraph::screenX[i] = Rasteriser::centerX + jvm::idiv((rotX << 9), depth);
        SceneGraph::screenY[i] = Rasteriser::centerY + jvm::idiv((scrZ << 9), depth);
    }
    Rasteriser::alpha = 0;
    vertexCount = tile->triangleVertexA.length();
    for (i = 0; i < vertexCount; i++) {
        dx = tile->triangleVertexA[i];
        dz = tile->triangleVertexB[i];
        dy = tile->triangleVertexC[i];
        rotX = SceneGraph::screenX[dx];
        jint sx1 = SceneGraph::screenX[dz];
        jint sx2 = SceneGraph::screenX[dy];
        jint sy0 = SceneGraph::screenY[dx];
        jint sy1 = SceneGraph::screenY[dz];
        jint sy2 = SceneGraph::screenY[dy];
        if ((rotX - sx1) * (sy2 - sy1) - (sy0 - sy1) * (sx2 - sx1) > 0) {
            if (MiniMenu::walkPending && SceneGraph::isRectVisible(MiniMenu::walkDestTileX + Rasteriser::centerX, MiniMenu::walkDestTileY + Rasteriser::centerY, sy0, sy1, sy2, rotX, sx1, sx2)) {
                MiniMenu::clickTileX = tileX;
                MiniMenu::clickTileY = tileY;
            }
            if (false && [&]() -> jboolean { jint seq1 = 0 + Rasteriser::centerX; return SceneGraph::isRectVisible(seq1, 0 + Rasteriser::centerY, sy0, sy1, sy2, rotX, sx1, sx2); }()) {
                (void)0;
            }
            if (!GlRenderer::enabled && !glEnabled) {
                Rasteriser::testX = (rotX < 0) || (sx1 < 0) || (sx2 < 0) || (rotX > Rasteriser::width) || (sx1 > Rasteriser::width) || (sx2 > Rasteriser::width);
                if ((tile->triangleTextureId == nullptr) || (tile->triangleTextureId[i] == -1)) {
                    if (tile->triangleColorA[i] != 12345678) {
                        Rasteriser::fillGouraudTriangle(sy0, sy1, sy2, rotX, sx1, sx2, tile->triangleColorA[i], tile->triangleColorB[i], tile->triangleColorC[i]);
                    }
                } else if (!Preferences::manyGroundTextures) {
                    jint avgColor = Rasteriser::textureProvider->getAverageColor(tile->triangleTextureId[i]);
                    Rasteriser::fillGouraudTriangle(sy0, sy1, sy2, rotX, sx1, sx2, ColorUtils::multiplyLightness3(avgColor, tile->triangleColorA[i]), ColorUtils::multiplyLightness3(avgColor, tile->triangleColorB[i]), ColorUtils::multiplyLightness3(avgColor, tile->triangleColorC[i]));
                } else if (tile->flat) {
                    Rasteriser::fillTexturedTriangle(sy0, sy1, sy2, rotX, sx1, sx2, tile->triangleColorA[i], tile->triangleColorB[i], tile->triangleColorC[i], SceneGraph::projectedX[0], SceneGraph::projectedX[1], SceneGraph::projectedX[3], SceneGraph::projectedY[0], SceneGraph::projectedY[1], SceneGraph::projectedY[3], SceneGraph::projectedZ[0], SceneGraph::projectedZ[1], SceneGraph::projectedZ[3], tile->triangleTextureId[i]);
                } else {
                    Rasteriser::fillTexturedTriangle(sy0, sy1, sy2, rotX, sx1, sx2, tile->triangleColorA[i], tile->triangleColorB[i], tile->triangleColorC[i], SceneGraph::projectedX[dx], SceneGraph::projectedX[dz], SceneGraph::projectedX[dy], SceneGraph::projectedY[dx], SceneGraph::projectedY[dz], SceneGraph::projectedY[dy], SceneGraph::projectedZ[dx], SceneGraph::projectedZ[dz], SceneGraph::projectedZ[dy], tile->triangleTextureId[i]);
                }
            }
        }
    }
}

// client!a.a ([[F[[F[[II[[F[[B[[II[[B[[B[[B[[[B)[Lclient!hg;
jvm::JArray<jvm::Ref<GlTile> > SceneGraph::buildGlShapedTiles(jvm::JArray<jvm::JArray<jfloat> > normalsX, jvm::JArray<jvm::JArray<jfloat> > normalsZ, jvm::JArray<jvm::JArray<jint> > heights, jint level, jvm::JArray<jvm::JArray<jfloat> > normalsY, jvm::JArray<jvm::JArray<jbyte> > rotations, jvm::JArray<jvm::JArray<jint> > tileColors, jvm::JArray<jvm::JArray<jbyte> > shapes, jvm::JArray<jvm::JArray<jbyte> > underlays, jvm::JArray<jvm::JArray<jbyte> > overlays, jvm::JArray<jvm::JArray<jvm::JArray<jbyte> > > renderFlags3D) {
    jvm::Ref<HashTable> tileTable = jvm::jnew<HashTable>(128);
    jint x = 0;
    jint y = 0;
    jint underlayId = 0;
    jint overlayId = 0;
    jint edgeS = 0;
    jint idx = 0;
    jint overlayN = 0;
    jint overlayW = 0;
    jint overlayS = 0;
    jint overlayE = 0;
    jint overlayNW = 0;
    jint overlaySW = 0;
    jint overlaySE = 0;
    jint overlayNE = 0;
    jbyte neighborShape = 0;
    jint edgeLookup2 = 0;
    jint k = 0;
    jint neighborCount = 0;
    jint edgeW = 0;
    jint j = 0;
    jint n = 0;
    jvm::JArray<jboolean> blendMaskN;
    jvm::JArray<jboolean> blendMaskS;
    jvm::JArray<jboolean> blendMaskW;
    for (x = 1; x <= 102; x++) {
        for (y = 1; y <= 102; y++) {
            underlayId = underlays[x][y] & 0xFF;
            overlayId = overlays[x][y] & 0xFF;
            if (overlayId != 0) {
                jvm::Ref<FloType> floType = FloTypeList::get(overlayId - 1);
                if (floType->baseColor == -1) {
                    continue;
                }
                jvm::Ref<GlTile> glTile = SceneGraph::getOrCreateGlTile(tileTable, floType);
                jbyte shape = shapes[x][y];
                jvm::JArray<jint> shapeVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[shape];
                glTile->vertexCapacity += shapeVerts.length() / 2;
                glTile->faceCapacity++;
                if (floType->blendTexture && underlayId != 0) {
                    glTile->vertexCapacity += SceneGraph::SHAPE_BLEND_VERTEX_COUNT[shape];
                }
            }
            if (((underlays[x][y] & 0xFF) != 0) || (overlayId != 0 && shapes[x][y] == 0)) {
                neighborCount = 0;
                jint edgeN = 0;
                edgeS = 0;
                edgeW = 0;
                overlayN = overlays[x][y + 1] & 0xFF;
                overlayS = overlays[x][y - 1] & 0xFF;
                overlayW = overlays[x - 1][y] & 0xFF;
                jvm::JArray<jint> neighborIds = jvm::JArray<jint>(8);
                idx = 0;
                overlayNW = overlays[x - 1][y + 1] & 0xFF;
                overlayE = overlays[x + 1][y] & 0xFF;
                overlaySE = overlays[x + 1][y - 1] & 0xFF;
                overlaySW = overlays[x - 1][y - 1] & 0xFF;
                overlayNE = overlays[x + 1][y + 1] & 0xFF;
                jvm::Ref<FloType> neighborFlo;
                jbyte neighborRot = 0;
                jint edgeLookup1 = 0;
                if (overlayNW != 0 && overlayId != overlayNW) {
                    neighborFlo = FloTypeList::get(overlayNW - 1);
                    if (neighborFlo->blendTexture && neighborFlo->baseColor != -1) {
                        neighborRot = rotations[x - 1][y + 1];
                        neighborShape = shapes[x - 1][y + 1];
                        edgeLookup1 = SceneGraph::overlayEdgeLookup[neighborShape * 4 + ((neighborRot + 2) & 0x3)];
                        edgeLookup2 = SceneGraph::overlayEdgeLookup[((neighborRot + 3) & 0x3) + neighborShape * 4];
                        if (!SceneGraph::tileEdgeMasks[edgeLookup2][1] || !SceneGraph::tileEdgeMasks[edgeLookup1][0]) {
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
                        edgeLookup1 = SceneGraph::overlayEdgeLookup[neighborShape * 4 + (neighborRot & 0x3)];
                        edgeLookup2 = SceneGraph::overlayEdgeLookup[((neighborRot + 3) & 0x3) + neighborShape * 4];
                        if (!SceneGraph::tileEdgeMasks[edgeLookup1][1] || !SceneGraph::tileEdgeMasks[edgeLookup2][0]) {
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
                        edgeLookup2 = SceneGraph::overlayEdgeLookup[neighborShape * 4 + ((neighborRot + 1) & 0x3)];
                        edgeLookup1 = SceneGraph::overlayEdgeLookup[neighborShape * 4 + (neighborRot & 0x3)];
                        if (!SceneGraph::tileEdgeMasks[edgeLookup2][1] || !SceneGraph::tileEdgeMasks[edgeLookup1][0]) {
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
                        edgeLookup2 = SceneGraph::overlayEdgeLookup[neighborShape * 4 + ((neighborRot + 1) & 0x3)];
                        edgeLookup1 = SceneGraph::overlayEdgeLookup[neighborShape * 4 + ((neighborRot + 2) & 0x3)];
                        if (!SceneGraph::tileEdgeMasks[edgeLookup1][1] || !SceneGraph::tileEdgeMasks[edgeLookup2][0]) {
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
                        edgeN = SceneGraph::overlayEdgeLookup[shapes[x][y + 1] * 4 + ((rotations[x][y + 1] + 2) & 0x3)];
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
                        edgeW = SceneGraph::overlayEdgeLookup[((rotations[x - 1][y] + 3) & 0x3) + shapes[x - 1][y] * 4];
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
                        edgeS = SceneGraph::overlayEdgeLookup[(rotations[x][y - 1] & 0x3) + shapes[x][y - 1] * 4];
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
                        idx = SceneGraph::overlayEdgeLookup[((rotations[x + 1][y] + 1) & 0x3) + shapes[x + 1][y] * 4];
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
                    blendMaskN = SceneGraph::tileEdgeMasks[overlayW == j ? edgeW : 0];
                    blendMaskS = SceneGraph::tileEdgeMasks[j == overlayS ? edgeS : 0];
                    jvm::JArray<jboolean> edgeMask = SceneGraph::tileEdgeMasks[overlayN == j ? edgeN : 0];
                    blendMaskW = SceneGraph::tileEdgeMasks[overlayE == j ? idx : 0];
                    jvm::Ref<FloType> neighborFlo2 = FloTypeList::get(j - 1);
                    jvm::Ref<GlTile> neighborTile = SceneGraph::getOrCreateGlTile(tileTable, neighborFlo2);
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
                jvm::Ref<GlTile> glTile2 = SceneGraph::getOrCreateGlTile(tileTable, floType2);
                jbyte shape2 = shapes[x][y];
                jbyte rotation2 = rotations[x][y];
                idx = SceneGraph::getTexturedColor(floType2->texture, floType2->baseColor, tileColors[x][y]);
                overlayN = SceneGraph::getTexturedColor(floType2->texture, floType2->baseColor, tileColors[x + 1][y]);
                overlayW = SceneGraph::getTexturedColor(floType2->texture, floType2->baseColor, tileColors[x + 1][y + 1]);
                overlayS = SceneGraph::getTexturedColor(floType2->texture, floType2->baseColor, tileColors[x][y + 1]);
                SceneGraph::addGlPlainTile(idx, heights, normalsZ, x, normalsX, overlayN, rotation2, underlayId, overlayW, overlayId != 0 && floType2->blendTexture, shape2, y, normalsY, overlayS, glTile2);
            }
            if (((underlays[x][y] & 0xFF) != 0) || (neighborCount != 0 && shapes[x][y] == 0)) {
                jvm::JArray<jint> blendIds = jvm::JArray<jint>(8);
                edgeW = 0;
                jint blendCount = 0;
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
                jbyte blendShape = 0;
                jvm::Ref<FloType> blendFlo;
                jint blendEdge = 0;
                if ((overlaySW == 0) || (overlaySW == neighborCount)) {
                    overlaySW = 0;
                } else {
                    blendFlo = FloTypeList::get(overlaySW - 1);
                    if (blendFlo->blendTexture && blendFlo->baseColor != -1) {
                        neighborShape = rotations[x - 1][y + 1];
                        blendShape = shapes[x - 1][y + 1];
                        edgeLookup2 = SceneGraph::overlayEdgeLookup[blendShape * 4 + ((neighborShape + 2) & 0x3)];
                        k = SceneGraph::overlayEdgeLookup[blendShape * 4 + ((neighborShape + 3) & 0x3)];
                        if (SceneGraph::tileEdgeMasks[k][1] && SceneGraph::tileEdgeMasks[edgeLookup2][0]) {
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
                        edgeLookup2 = SceneGraph::overlayEdgeLookup[(neighborShape & 0x3) + blendShape * 4];
                        k = SceneGraph::overlayEdgeLookup[((neighborShape + 3) & 0x3) + blendShape * 4];
                        if (SceneGraph::tileEdgeMasks[edgeLookup2][1] && SceneGraph::tileEdgeMasks[k][0]) {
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
                        k = SceneGraph::overlayEdgeLookup[((neighborShape + 1) & 0x3) + blendShape * 4];
                        edgeLookup2 = SceneGraph::overlayEdgeLookup[blendShape * 4 + (neighborShape & 0x3)];
                        if (SceneGraph::tileEdgeMasks[k][1] && SceneGraph::tileEdgeMasks[edgeLookup2][0]) {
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
                        edgeLookup2 = SceneGraph::overlayEdgeLookup[((neighborShape + 2) & 0x3) + blendShape * 4];
                        k = SceneGraph::overlayEdgeLookup[((neighborShape + 1) & 0x3) + blendShape * 4];
                        if (SceneGraph::tileEdgeMasks[edgeLookup2][1] && SceneGraph::tileEdgeMasks[k][0]) {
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
                jint m = 0;
                if (overlayW != 0 && overlayW != neighborCount) {
                    blendFlo = FloTypeList::get(overlayW - 1);
                    if (blendFlo->blendTexture && blendFlo->baseColor != -1) {
                        edgeW = SceneGraph::overlayEdgeLookup[shapes[x][y + 1] * 4 + ((rotations[x][y + 1] + 2) & 0x3)];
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
                        edgeS = SceneGraph::overlayEdgeLookup[((rotations[x - 1][y] + 3) & 0x3) + shapes[x - 1][y] * 4];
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
                        idx = SceneGraph::overlayEdgeLookup[(rotations[x][y - 1] & 0x3) + shapes[x][y - 1] * 4];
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
                        overlayN = SceneGraph::overlayEdgeLookup[shapes[x + 1][y] * 4 + ((rotations[x + 1][y] + 1) & 0x3)];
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
                    blendMaskN = SceneGraph::tileEdgeMasks[m == overlayW ? edgeW : 0];
                    blendMaskS = SceneGraph::tileEdgeMasks[overlayS == m ? edgeS : 0];
                    blendMaskW = SceneGraph::tileEdgeMasks[m == overlayE ? idx : 0];
                    jvm::JArray<jboolean> blendMaskE = SceneGraph::tileEdgeMasks[m == overlayNW ? overlayN : 0];
                    jvm::Ref<FloType> blendFloType = FloTypeList::get(m - 1);
                    jvm::Ref<GlTile> blendTile = SceneGraph::getOrCreateGlTile(tileTable, blendFloType);
                    jint blendColorSW = (SceneGraph::getTexturedColor(blendFloType->texture, blendFloType->baseColor, tileColors[x][y]) << 8) | 0xFF;
                    jint blendColorSE = (SceneGraph::getTexturedColor(blendFloType->texture, blendFloType->baseColor, tileColors[x + 1][y]) << 8) | 0xFF;
                    jint blendColorNE = (SceneGraph::getTexturedColor(blendFloType->texture, blendFloType->baseColor, tileColors[x + 1][y + 1]) << 8) | 0xFF;
                    jint blendColorNW = (SceneGraph::getTexturedColor(blendFloType->texture, blendFloType->baseColor, tileColors[x][y + 1]) << 8) | 0xFF;
                    jboolean excludeSW = m != overlaySE && blendMaskW[0] && blendMaskS[1];
                    jboolean excludeNE = m != n && blendMaskN[0] && blendMaskE[1];
                    jboolean excludeNW = overlaySW != m && blendMaskS[0] && blendMaskN[1];
                    jint totalVerts1 = blendMaskN.length() + 6 - 2;
                    jboolean excludeSE = m != overlayNE && blendMaskE[0] && blendMaskW[1];
                    jint totalVerts2 = totalVerts1 + blendMaskS.length() - 2;
                    jint totalVerts3 = totalVerts2 + blendMaskW.length() - 2;
                    jint totalVerts = totalVerts3 + blendMaskE.length() - 2;
                    jint centerVtx = SceneGraph::computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, true, blendTile, normalsZ, y, 64, normalsX, 64);
                    jvm::JArray<jint> fanIndices = jvm::JArray<jint>(totalVerts);
                    jbyte pos = (jbyte)0;
                    jint vtxNW = SceneGraph::computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, excludeNW, blendTile, normalsZ, y, 0, normalsX, 128);
                    jint vtxNE = SceneGraph::computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, excludeNE, blendTile, normalsZ, y, 128, normalsX, 128);
                    jint vtxSW = SceneGraph::computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, excludeSW, blendTile, normalsZ, y, 0, normalsX, 0);
                    jint vtxSE = SceneGraph::computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, excludeSE, blendTile, normalsZ, y, 128, normalsX, 0);
                    jint fanIdx = pos + 1;
                    fanIndices[0] = centerVtx;
                    jint fanPos = fanIdx + 1;
                    fanIndices[1] = vtxNE;
                    if (blendMaskN.length() > 2) {
                        fanPos++;
                        fanIndices[2] = SceneGraph::computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, blendMaskN[2], blendTile, normalsZ, y, 64, normalsX, 128);
                    }
                    fanIndices[fanPos++] = vtxNW;
                    if (blendMaskS.length() > 2) {
                        [&]() -> jint { jint seq1 = fanPos++; return fanIndices[seq1] = SceneGraph::computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, blendMaskS[2], blendTile, normalsZ, y, 0, normalsX, 64); }();
                    }
                    fanIndices[fanPos++] = vtxSW;
                    if (blendMaskW.length() > 2) {
                        [&]() -> jint { jint seq2 = fanPos++; return fanIndices[seq2] = SceneGraph::computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, blendMaskW[2], blendTile, normalsZ, y, 64, normalsX, 0); }();
                    }
                    fanIndices[fanPos++] = vtxSE;
                    if (blendMaskE.length() > 2) {
                        [&]() -> jint { jint seq3 = fanPos++; return fanIndices[seq3] = SceneGraph::computeGlTileVertex(blendColorNW, 0.0f, blendColorSW, blendColorSE, nullptr, heights, x, normalsY, blendColorNE, 0, blendMaskE[2], blendTile, normalsZ, y, 128, normalsX, 64); }();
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
    jvm::JArray<jlong> keys = jvm::JArray<jlong>(x);
    tileTable->toArray(jvm::CovariantArray<GlTile, Node>(result));
    for (overlayId = 0; overlayId < x; overlayId++) {
        keys[overlayId] = result[overlayId]->key;
    }
    ArrayUtils::sort(keys, jvm::CovariantArray<GlTile>(result));
    return result;
}

// client!tk.a (Lclient!sc;ZLclient!wl;)Lclient!hg;
jvm::Ref<GlTile> SceneGraph::getOrCreateGlTile(jvm::Ref<HashTable> table, jvm::Ref<FloType> floType) {
    jlong hashKey = (((jlong)floType->texture + 1) << 16) + floType->textureScale + ((jlong)floType->textureBrightness << 56) + ((jlong)floType->waterColor << 32);
    jvm::Ref<GlTile> tile = jvm::jcast<GlTile>(table->get(hashKey));
    if (tile == nullptr) {
        tile = jvm::jnew<GlTile>(floType->texture, (jfloat)floType->textureScale, true, false, floType->waterColor);
        table->put(tile, hashKey);
    }
    return tile;
}

// client!bi.a (IIBI)I
jint SceneGraph::getTexturedColor(jint texture, jint color, jint lightness) {
    jint rgb = Rasteriser::palette[ColorUtils::multiplyLightness2(color, lightness)];
    if (texture > 0) {
        jint brightness = Rasteriser::textureProvider->getTextureBrightness(texture & 0xFFFF);
        jint grayscale = 0;
        jint green = 0;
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
            jint red = ((rgb >> 16) & 0xFF) * grayscale;
            if (red > 65535) {
                red = 65535;
            }
            green = ((rgb >> 8) & 0xFF) * grayscale;
            if (green > 65535) {
                green = 65535;
            }
            jint blue = grayscale * (rgb & 0xFF);
            if (blue > 65535) {
                blue = 65535;
            }
            rgb = (blue >> 8) + (green & 0xFF00) + ((red << 8) & 0xFF001F);
        }
    }
    return rgb;
}

// client!eh.a (I[[I[[FI[[FIBIIBZBI[[FILclient!hg;)V
void SceneGraph::addGlPlainTile(jint colorSW, jvm::JArray<jvm::JArray<jint> > heights, jvm::JArray<jvm::JArray<jfloat> > normalsX, jint x, jvm::JArray<jvm::JArray<jfloat> > normalsZ, jint colorSE, jbyte rotation, jint y, jint colorNE, jboolean blendTexture, jbyte shape, jint colorNW, jvm::JArray<jvm::JArray<jfloat> > normalsY, jint colorBase, jvm::Ref<GlTile> glTile) {
    jint packedSW = (colorSW << 8) + 255;
    jint packedSE = (colorSE << 8) + 255;
    jint packedNE = (colorNE << 8) + 255;
    jint packedNW = (colorBase << 8) + 255;
    jvm::JArray<jint> shapeVerts = SceneGraph::UNDERLAY_SHAPE_VERTICES[shape];
    jvm::JArray<jint> vertIndices = jvm::JArray<jint>(shapeVerts.length() >> 1);
    jint idx = 0;
    for (idx = 0; idx < vertIndices.length(); idx++) {
        vertIndices[idx] = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, false, glTile, normalsX, colorNW, shapeVerts[idx + idx], normalsZ, shapeVerts[idx + idx + 1]);
    }
    jvm::JArray<jint> blendIndices = nullptr;
    if (blendTexture) {
        jint vertex2 = 0;
        if (shape == 1) {
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 64, normalsZ, 128);
            vertex2 = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 64);
            blendIndices = jvm::JArray<jint>{vertex2, idx, vertIndices[2], idx, vertIndices[0], vertIndices[2]};
        } else if (shape == 2) {
            blendIndices = jvm::JArray<jint>(6);
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 128);
            vertex2 = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 64, normalsZ, 0);
            blendIndices[2] = idx;
            blendIndices[0] = vertIndices[0];
            blendIndices[5] = vertIndices[0];
            blendIndices[3] = idx;
            blendIndices[1] = vertex2;
            blendIndices[4] = vertIndices[1];
        } else if (shape == 3) {
            blendIndices = jvm::JArray<jint>(6);
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 128);
            vertex2 = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 64, normalsZ, 0);
            blendIndices[4] = vertex2;
            blendIndices[1] = vertIndices[1];
            blendIndices[0] = vertIndices[2];
            blendIndices[3] = idx;
            blendIndices[2] = idx;
            blendIndices[5] = vertIndices[2];
        } else if (shape == 4) {
            blendIndices = jvm::JArray<jint>(3);
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 128);
            blendIndices[0] = vertIndices[3];
            blendIndices[2] = vertIndices[0];
            blendIndices[1] = idx;
        } else if (shape == 5) {
            blendIndices = jvm::JArray<jint>(3);
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 128);
            blendIndices[1] = idx;
            blendIndices[0] = vertIndices[2];
            blendIndices[2] = vertIndices[3];
        } else if (shape == 6) {
            blendIndices = jvm::JArray<jint>(6);
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 0);
            vertex2 = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 128);
            blendIndices[1] = idx;
            blendIndices[0] = vertIndices[3];
            blendIndices[2] = vertex2;
            blendIndices[4] = vertIndices[0];
            blendIndices[3] = vertex2;
            blendIndices[5] = vertIndices[3];
        } else if (shape == 7) {
            blendIndices = jvm::JArray<jint>(6);
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 128);
            vertex2 = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 0);
            blendIndices[3] = idx;
            blendIndices[2] = idx;
            blendIndices[0] = vertIndices[1];
            blendIndices[4] = vertIndices[2];
            blendIndices[1] = vertex2;
            blendIndices[5] = vertIndices[1];
        } else if (shape == 8) {
            blendIndices = jvm::JArray<jint>(3);
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 0);
            blendIndices[2] = vertIndices[4];
            blendIndices[0] = vertIndices[3];
            blendIndices[1] = idx;
        } else if (shape == 9) {
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 64);
            vertex2 = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 96, normalsZ, 32);
            jint vertex3 = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 64, normalsZ, 0);
            blendIndices = jvm::JArray<jint>{vertex2, idx, vertIndices[4], vertex2, vertIndices[4], vertIndices[3], vertex2, vertIndices[3], vertIndices[2], vertex2, vertIndices[2], vertIndices[1], vertex2, vertIndices[1], vertex3};
        } else if (shape == 10) {
            blendIndices = jvm::JArray<jint>(9);
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 128);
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
            blendIndices = jvm::JArray<jint>(12);
            idx = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 0, normalsZ, 64);
            vertex2 = SceneGraph::computeGlTileVertex(packedNW, 0.0f, packedSW, packedSE, nullptr, heights, x, normalsY, packedNE, (jint)rotation, true, glTile, normalsX, colorNW, 128, normalsZ, 64);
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

// client!ql.a (IFII[[I[[II[[FIBIZLclient!hg;[[FII[[FI)I
jint SceneGraph::computeGlTileVertex(jint colorNW, jfloat depthScale, jint colorSW, jint colorSE, jvm::JArray<jvm::JArray<jint> > underwaterHeights, jvm::JArray<jvm::JArray<jint> > heights, jint x, jvm::JArray<jvm::JArray<jfloat> > normalsY, jint colorNE, jint rotation, jboolean isBlendVertex, jvm::Ref<GlTile> glTile, jvm::JArray<jvm::JArray<jfloat> > normalsX, jint y, jint vx, jvm::JArray<jvm::JArray<jfloat> > normalsZ, jint vy) {
    jint tmp = 0;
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
    jfloat normalZ = 0;
    jfloat normalY = 0;
    jint vertexColor = 0;
    jfloat normalX = 0;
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
        jfloat yFrac = (jfloat)vy / 128.0f;
        jfloat xFrac = (jfloat)vx / 128.0f;
        jfloat lerpNX = normalX + (normalsX[x + 1][y] - normalX) * xFrac;
        jfloat lerpNZ = normalZ + (normalsZ[x + 1][y] - normalZ) * xFrac;
        jfloat nx01 = normalsX[x][y + 1];
        jfloat nz01 = normalsZ[x][y + 1];
        jfloat lerpNZNext = nz01 + (normalsZ[x + 1][y + 1] - nz01) * xFrac;
        normalY = normalsY[x][y];
        normalZ = lerpNZ + yFrac * (lerpNZNext - lerpNZ);
        jfloat ny01 = normalsY[x][y + 1];
        jfloat lerpNXNext = nx01 + (normalsX[x + 1][y + 1] - nx01) * xFrac;
        normalX = lerpNX + yFrac * (lerpNXNext - lerpNX);
        jfloat lerpNYNext = ny01 + (normalsY[x + 1][y + 1] - ny01) * xFrac;
        jfloat lerpNY = normalY + (normalsY[x + 1][y] - normalY) * xFrac;
        normalY = lerpNY + (lerpNYNext - lerpNY) * yFrac;
        jint smoothA = SceneGraph::getSmoothedHeight(vx, colorSW, colorSE);
        jint smoothB = SceneGraph::getSmoothedHeight(vx, colorNW, colorNE);
        vertexColor = SceneGraph::getSmoothedHeight(vy, smoothA, smoothB);
    }
    jint yFine = vy + (y << 7);
    jint height = SceneGraph::interpolateHeight(vx, y, heights, x, vy);
    jint xFine = (x << 7) + vx;
    return glTile->addVertex(xFine, height, yFine, normalX, normalZ, normalY, isBlendVertex ? vertexColor & -256 : vertexColor, underwaterHeights == nullptr ? 0.0f : (jfloat)(height - SceneGraph::interpolateHeight(vx, y, underwaterHeights, x, vy)) / depthScale);
}

// client!oj.a (IBI[[III)I
jint SceneGraph::interpolateHeight(jint xFrac, jint y, jvm::JArray<jvm::JArray<jint> > heights, jint x, jint yFrac) {
    jint xLerp = (xFrac * heights[x + 1][y] + (128 - xFrac) * heights[x][y]) >> 7;
    jint xLerpNext = (heights[x][y + 1] * (128 - xFrac) + heights[x + 1][y + 1] * xFrac) >> 7;
    return (xLerp * (128 - yFrac) + yFrac * xLerpNext) >> 7;
}

// client!fh.a (IIII)I
jint SceneGraph::getSmoothedHeight(jint frac, jint colorA, jint colorB) {
    if (colorA == colorB) {
        return colorA;
    } else {
        jint invFrac = 128 - frac;
        jint highBits = (frac * ((jvm::iushr(colorB, 7)) & 0x1FE01FE) + invFrac * ((jvm::iushr(colorA, 7)) & 0x1FE01FE)) & -16711936;
        jint lowBits = (invFrac * (colorA & 0xFF00FF) + (colorB & 0xFF00FF) * frac) & -16711936;
        return highBits + (lowBits >> 7);
    }
}

// client!bm.a (IBIIII)V
void SceneGraph::clearTerrainRegion(jint level, jint x, jint y, jint width, jint height) {
    jint i = 0;
    jint j = 0;
    for (i = x; i <= width + x; i++) {
        for (j = y; j <= height + y; j++) {
            if (j >= 0 && j < 104 && i >= 0 && i < 104) {
                SceneGraph::shadowmap[level][j][i] = (jbyte)127;
            }
        }
    }
    for (i = x; i < width + x; i++) {
        for (j = y; j < y + height; j++) {
            if (j >= 0 && j < 104 && i >= 0 && i < 104) {
                SceneGraph::tileHeights[level][j][i] = level <= 0 ? 0 : SceneGraph::tileHeights[level - 1][j][i];
            }
        }
    }
    if (y > 0 && y < 104) {
        for (i = x + 1; i < x + width; i++) {
            if (i >= 0 && i < 104) {
                SceneGraph::tileHeights[level][y][i] = SceneGraph::tileHeights[level][y - 1][i];
            }
        }
    }
    if (x > 0 && x < 104) {
        for (i = y + 1; i < y + height; i++) {
            if (i >= 0 && i < 104) {
                SceneGraph::tileHeights[level][i][x] = SceneGraph::tileHeights[level][i][x - 1];
            }
        }
    }
    if ((y < 0) || (x < 0) || (y >= 104) || (x >= 104)) {
        return;
    }
    if (level == 0) {
        if (y > 0 && SceneGraph::tileHeights[level][y - 1][x] != 0) {
            SceneGraph::tileHeights[level][y][x] = SceneGraph::tileHeights[level][y - 1][x];
        } else if (x > 0 && SceneGraph::tileHeights[level][y][x - 1] != 0) {
            SceneGraph::tileHeights[level][y][x] = SceneGraph::tileHeights[level][y][x - 1];
        } else if (y > 0 && x > 0 && SceneGraph::tileHeights[level][y - 1][x - 1] != 0) {
            SceneGraph::tileHeights[level][y][x] = SceneGraph::tileHeights[level][y - 1][x - 1];
        }
    } else if (y > 0 && SceneGraph::tileHeights[level - 1][y - 1][x] != SceneGraph::tileHeights[level][y - 1][x]) {
        SceneGraph::tileHeights[level][y][x] = SceneGraph::tileHeights[level][y - 1][x];
    } else if (x > 0 && SceneGraph::tileHeights[level][y][x - 1] != SceneGraph::tileHeights[level - 1][y][x - 1]) {
        SceneGraph::tileHeights[level][y][x] = SceneGraph::tileHeights[level][y][x - 1];
    } else if (y > 0 && x > 0 && SceneGraph::tileHeights[level][y - 1][x - 1] != SceneGraph::tileHeights[level - 1][y - 1][x - 1]) {
        SceneGraph::tileHeights[level][y][x] = SceneGraph::tileHeights[level][y - 1][x - 1];
    }
}

// client!wa.a ([Lclient!mj;ZIIIII[B)V
void SceneGraph::readTerrain(jvm::JArray<jvm::Ref<CollisionMap> > collisionMaps, jboolean underwater, jint baseX, jint baseY, jint tileX, jint tileY, jvm::JArray<jbyte> src) {
    jint x = 0;
    jint y = 0;
    if (!underwater) {
        for (jint level = 0; level < 4; level++) {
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
    jbyte levelCount = 0;
    if (underwater) {
        levelCount = (jbyte)1;
    } else {
        levelCount = (jbyte)4;
    }
    jint z = 0;
    for (x = 0; x < levelCount; x++) {
        for (y = 0; y < 64; y++) {
            for (z = 0; z < 64; z++) {
                SceneGraph::readTile(baseX, tileY, underwater, buffer, z + baseY, tileX + y, 0, x);
            }
        }
    }
    jboolean hasOcclusion = false;
    jint startX = 0;
    jint endX = 0;
    jint startY = 0;
    jint endY = 0;
    while (buffer->offset < buffer->data.length()) {
        y = buffer->g1();
        if (y != 129) {
            buffer->offset--;
            break;
        }
        for (z = 0; z < 4; z++) {
            jbyte occlusionType = buffer->g1b();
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
                        SceneGraph::occlusionHeights[z][startX][startY] = (jbyte)0;
                        startY++;
                    }
                    startX++;
                }
            } else if (occlusionType == 1) {
                for (startX = 0; startX < 64; startX += 4) {
                    for (endX = 0; endX < 64; endX += 4) {
                        jbyte heightVal = buffer->g1b();
                        for (endY = startX + tileX; endY < tileX + startX + 4; endY++) {
                            for (jint py = baseY + endX; py < baseY + endX + 4; py++) {
                                if (endY >= 0 && endY < 104 && py >= 0 && py < 104) {
                                    SceneGraph::occlusionHeights[z][endY][py] = heightVal;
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
                        SceneGraph::occlusionHeights[z][startX][startY] = SceneGraph::occlusionHeights[z - 1][startX][startY];
                        startY++;
                    }
                    startX++;
                }
            }
        }
        hasOcclusion = true;
    }
    jint count = 0;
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
            jint regionX = (tileX + Camera::originX) >> 6;
            jint regionY = (baseY + Camera::originY) >> 6;
            jint regionId = (regionX << 8) + regionY;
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
                    lightObj->onBridge = (SceneGraph::renderFlags[1][startY][endY] & 0x2) != 0;
                    lightObj->y = SceneGraph::tileHeights[lightObj->level][startY][endY] - lightObj->y;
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
                    SceneGraph::occlusionHeights[y][startX][endX] = (jbyte)0;
                }
            }
        }
    }
}

// client!tm.a (III[Lclient!mj;IB[BIIIZ)V
void SceneGraph::readDynamicTerrain(jint rotation, jint tileX, jint level, jvm::JArray<jvm::Ref<CollisionMap> > collisionMaps, jint tileY, jvm::JArray<jbyte> src, jint srcLevel, jint srcChunkY, jint srcChunkX, jboolean underwater) {
    jint j = 0;
    if (!underwater) {
        for (jint i = 0; i < 8; i++) {
            for (j = 0; j < 8; j++) {
                if (tileX + i > 0 && i + tileX < 103 && j + tileY > 0 && tileY + j < 103) {
                    collisionMaps[level]->flags[i + tileX][j + tileY] &= -16777217;
                }
            }
        }
    }
    jbyte levelCount = 0;
    if (underwater) {
        levelCount = (jbyte)1;
    } else {
        levelCount = (jbyte)4;
    }
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(src);
    jint k = 0;
    jint l = 0;
    for (j = 0; j < levelCount; j++) {
        for (k = 0; k < 64; k++) {
            for (l = 0; l < 64; l++) {
                if (srcLevel == j && srcChunkX <= k && srcChunkX + 8 > k && srcChunkY <= l && l < srcChunkY + 8) {
                    SceneGraph::readTile(0, 0, underwater, buffer, SceneGraph::rotateY(rotation, k & 0x7, l & 0x7) + tileY, SceneGraph::rotateX(rotation, l & 0x7, k & 0x7) + tileX, rotation, level);
                } else {
                    SceneGraph::readTile(0, 0, underwater, buffer, -1, -1, 0, 0);
                }
            }
        }
    }
    jint ix = 0;
    jint tx = 0;
    jint px = 0;
    jint py = 0;
    jint rx = 0;
    while (buffer->data.length() > buffer->offset) {
        k = buffer->g1();
        if (k != 129) {
            buffer->offset--;
            break;
        }
        for (l = 0; l < 4; l++) {
            jbyte occType = buffer->g1b();
            jint endX = 0;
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
                            SceneGraph::occlusionHeights[level][ix][tx] = (jbyte)0;
                            tx++;
                        }
                        ix++;
                    }
                }
            } else if (occType == 1) {
                for (ix = 0; ix < 64; ix += 4) {
                    for (endX = 0; endX < 64; endX += 4) {
                        jbyte occHeight = buffer->g1b();
                        if (l <= srcLevel) {
                            for (px = ix; px < ix + 4; px++) {
                                for (py = endX; py < endX + 4; py++) {
                                    if (px >= srcChunkX && px < srcChunkX + 8 && py >= srcChunkY && srcChunkY + 8 > srcChunkY) {
                                        rx = tileX + SceneGraph::rotateX(rotation, py & 0x7, px & 0x7);
                                        jint ry = SceneGraph::rotateY(rotation, px & 0x7, py & 0x7) + tileY;
                                        if (rx >= 0 && rx < 104 && ry >= 0 && ry < 104) {
                                            SceneGraph::occlusionHeights[level][rx][ry] = occHeight;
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
    jint lightCount = 0;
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
                    py = SceneGraph::rotateXFine(rotation, lightObj->x & 0x3FF, lightObj->y & 0x3FF) + (tileX << 7);
                    rx = SceneGraph::rotateYFine(lightObj->x & 0x3FF, rotation, lightObj->y & 0x3FF) + (tileY << 7);
                    lightObj->x = py;
                    lightObj->y = rx;
                    tx = lightObj->x >> 7;
                    px = lightObj->y >> 7;
                    if (tx >= 0 && px >= 0 && tx < 104 && px < 104) {
                        lightObj->onBridge = (SceneGraph::renderFlags[1][tx][px] & 0x2) != 0;
                        lightObj->y = SceneGraph::tileHeights[lightObj->level][tx][px] - lightObj->y;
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
            SceneGraph::occlusionHeights[level][lightCount][ix] = (jbyte)0;
        }
    }
}

// client!rg.a (IZII)I
jint SceneGraph::rotateX(jint rotation, jint y, jint x) {
    jint angle = rotation & 0x3;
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

// client!qg.a (IBII)I
jint SceneGraph::rotateY(jint rotation, jint x, jint y) {
    jint angle = rotation & 0x3;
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

// client!qi.a (IIBI)I
jint SceneGraph::rotateXFine(jint rotation, jint x, jint y) {
    jint angle = rotation & 0x3;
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

// client!ol.a (IIZI)I
jint SceneGraph::rotateYFine(jint x, jint rotation, jint y) {
    jint angle = rotation & 0x3;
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
    renderFlags = jvm::newArray3D<jbyte>(4, 104, 104);
    objStacks = jvm::newArray3D<jvm::Ref<LinkedList> >(4, 104, 104);
    WALL_DECO_ROT_SIZE_Y_DIR = jvm::JArray<jint>{0, -1, 0, 1};
    WALL_OFFSET_Y = jvm::JArray<jint>{-1, -1, 1, 1};
    WALL_OFFSET_X = jvm::JArray<jint>{1, -1, -1, 1};
    WALL_ROTATION_TYPE1 = jvm::JArray<jint>{1, 2, 4, 8};
    WALL_DRAW_FLAGS = jvm::JArray<jint>{76, 8, 137, 4, 0, 1, 38, 2, 19};
    projectiles = jvm::jnew<LinkedList>();
    spotanims = jvm::jnew<LinkedList>();
    OVERLAY_SHAPE_VERTICES = jvm::JArray<jvm::JArray<jint> >{jvm::JArray<jint>(0), jvm::JArray<jint>{128, 0, 128, 128, 0, 128}, jvm::JArray<jint>{0, 0, 128, 0, 128, 128, 64, 128},
        jvm::JArray<jint>{0, 128, 0, 0, 128, 0, 64, 128}, jvm::JArray<jint>{0, 0, 64, 128, 0, 128}, jvm::JArray<jint>{128, 128, 64, 128, 128, 0},
        jvm::JArray<jint>{64, 0, 128, 0, 128, 128, 64, 128}, jvm::JArray<jint>{128, 0, 128, 128, 0, 128, 0, 64, 64, 0},
        jvm::JArray<jint>{0, 0, 64, 0, 0, 64}, jvm::JArray<jint>{0, 0, 128, 0, 128, 128, 64, 96, 32, 64}, jvm::JArray<jint>{0, 128, 0, 0, 32, 64, 64, 96, 128, 128},
        jvm::JArray<jint>{0, 128, 0, 0, 32, 32, 96, 32, 128, 0, 128, 128}};
    WALL_DECO_ROT_SIZE_X_DIR = jvm::JArray<jint>{1, 0, -1, 0};
    WALL_SCENERY_DIR_TYPE1 = jvm::JArray<jint>{0, 0, 2, 0, 0, 2, 1, 1, 0};
    WALL_SCENERY_DIR_TYPE2 = jvm::JArray<jint>{2, 0, 0, 2, 0, 0, 0, 4, 4};
    WALL_SCENERY_DIR_TYPE3 = jvm::JArray<jint>{0, 4, 4, 8, 0, 0, 8, 0, 0};
    WALL_SCENERY_DIR_TYPE4 = jvm::JArray<jint>{1, 1, 0, 0, 0, 8, 0, 0, 8};
    WALL_UNCULL_FLAGS = jvm::JArray<jint>{160, 192, 80, 96, 0, 144, 80, 48, 160};
    WALL_VISIBILITY_FLAGS = jvm::JArray<jint>{19, 55, 38, 155, 255, 110, 137, 205, 76};
    OVERLAY_TRIANGLE_FLAGS = jvm::JArray<jvm::JArray<jboolean> >{jvm::JArray<jboolean>(0), jvm::JArray<jboolean>{true, false, true}, jvm::JArray<jboolean>{true, false, false, true},
        jvm::JArray<jboolean>{false, false, true, true}, jvm::JArray<jboolean>{true, true, false}, jvm::JArray<jboolean>{false, true, true},
        jvm::JArray<jboolean>{true, false, false, true}, jvm::JArray<jboolean>{false, false, false, true, true},
        jvm::JArray<jboolean>{false, true, true}, jvm::JArray<jboolean>{true, false, true, true, true}, jvm::JArray<jboolean>{false, true, true, true, true},
        jvm::JArray<jboolean>{false, true, true, true, true, false}};
    projectedX = jvm::JArray<jint>(6);
    screenY = jvm::JArray<jint>(6);
    screenX = jvm::JArray<jint>(6);
    projectedZ = jvm::JArray<jint>(6);
    projectedY = jvm::JArray<jint>(6);
    tileQueue = jvm::jnew<LinkedList>();
    UNDERLAY_SHAPE_VERTICES = jvm::JArray<jvm::JArray<jint> >{jvm::JArray<jint>{0, 128, 0, 0, 128, 0, 128, 128}, jvm::JArray<jint>{0, 128, 0, 0, 128, 0}, jvm::JArray<jint>{0, 0, 64, 128, 0, 128},
        jvm::JArray<jint>{128, 128, 64, 128, 128, 0}, jvm::JArray<jint>{0, 0, 128, 0, 128, 128, 64, 128}, jvm::JArray<jint>{0, 128, 0, 0, 128, 0, 64, 128},
        jvm::JArray<jint>{64, 128, 0, 128, 0, 0, 64, 0}, jvm::JArray<jint>{0, 0, 64, 0, 0, 64}, jvm::JArray<jint>{128, 0, 128, 128, 0, 128, 0, 64, 64, 0},
        jvm::JArray<jint>{0, 128, 0, 0, 32, 64, 64, 96, 128, 128}, jvm::JArray<jint>{0, 0, 128, 0, 128, 128, 64, 96, 32, 64},
        jvm::JArray<jint>{0, 0, 128, 0, 96, 32, 32, 32}};
    SHAPE_BLEND_VERTEX_COUNT = jvm::JArray<jint>{0, 2, 2, 2, 1, 1, 2, 2, 1, 3, 1, 1};
    overlayEdgeLookup = jvm::JArray<jint>{1, 1, 1, 1, 4, 1, 1, 5, 6, 1, 5, 0, 7, 0, 4, 1, 7, 2, 1, 1, 6, 1, 1, 3, 6, 1, 7, 0, 0, 6, 7, 0, 1, 7,
        6, 1, 1, 1, 5, 4, 3, 2, 1, 1, 0, 4, 1, 5};
    tileEdgeMasks = jvm::JArray<jvm::JArray<jboolean> >{jvm::JArray<jboolean>{true, true, true}, jvm::JArray<jboolean>{false, false}, jvm::JArray<jboolean>{false, true},
        jvm::JArray<jboolean>{true, false}, jvm::JArray<jboolean>{false, true, true}, jvm::JArray<jboolean>{true, false, true},
        jvm::JArray<jboolean>{false, true, false}, jvm::JArray<jboolean>{true, false, false}};
    lightnessJitter = jvm::d2i((jvm::mathRandom() * 17.0)) - 8;
    hueJitter = jvm::d2i((jvm::mathRandom() * 33.0)) - 16;
}


} // namespace rt4
