#include "world/SceneGraph.h"

#include <algorithm>
#include <utility>

#include "config/Preferences.h"
#include "core/LinkedList.h"
#include "core/Random.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlTile.h"
#include "world/MapLocs.h"
#include "world/ObjStackNode.h"
#include "world/Occlusion.h"
#include "world/ProjAnimNode.h"
#include "world/SpotAnimNode.h"
#include "world/Tile.h"

namespace rt4 {

Array<Array<Array<int8_t>>> SceneGraph::renderFlags = newArray3D<int8_t>(4, SIZE, SIZE);
Array<Array<Array<Ref<LinkedList<ObjStackNode>>>>> SceneGraph::objStacks = newArray3D<Ref<LinkedList<ObjStackNode>>>(4, SIZE, SIZE);
Ref<LinkedList<ProjAnimNode>> SceneGraph::projectiles = makeRef<LinkedList<ProjAnimNode>>();
Ref<LinkedList<SpotAnimNode>> SceneGraph::spotanims = makeRef<LinkedList<SpotAnimNode>>();
Array<Array<Array<Ref<Tile>>>> SceneGraph::tiles;
Array<Array<Array<int>>> SceneGraph::tileHeights, SceneGraph::surfaceTileHeights, SceneGraph::underwaterTileHeights;
Array<Array<Ref<GlTile>>> SceneGraph::meshes, SceneGraph::surfaceMeshes;
Array<Array<int>> SceneGraph::tileWaterData;
int SceneGraph::visibility = 0;
int SceneGraph::startLevel = 0;
int SceneGraph::firstVisibleLevel = 99;
int SceneGraph::hueJitter = 0;
int SceneGraph::lightnessJitter = 0;
int SceneGraph::currentChunkX = 0;
int SceneGraph::currentChunkY = 0;
bool SceneGraph::levelsHidden = false;
bool SceneGraph::dynamicMapRegion = false;
int SceneGraph::centralZoneX = 0;
int SceneGraph::centralZoneY = 0;
int SceneGraph::centralPlane = 0;

namespace {

const int SIZE = SceneGraph::SIZE;

Array<Array<Array<Ref<Tile>>>> s_surface, s_underwater;
Array<Array<Ref<GlTile>>> s_underwaterMeshes;
std::vector<Ref<Scenery>> s_moving;

bool isOnMap(int x, int y) { return x >= 0 && y >= 0 && x < SIZE && y < SIZE; }

Tile* tileAt(int level, int x, int y) { return SceneGraph::tiles[level][x][y].get(); }

// The object of the scenery layer that starts on a tile
Ref<Scenery> locAt(int level, int x, int y) {
    if (const Tile* const tile = tileAt(level, x, y)) {
        for (int i = 0; i < tile->sceneryLen; i++) {
            const Ref<Scenery>& scenery = tile->scenery[i];
            if (scenery->isLoc() && scenery->xMin == x && scenery->yMin == y) return scenery;
        }
    }
    return Ref<Scenery>();
}

void takeOff(Tile& tile, const Scenery& scenery) {
    for (int i = 0; i < tile.sceneryLen; i++) {
        if (tile.scenery[i] != &scenery) continue;
        tile.sceneryLen--;
        for (int j = i; j < tile.sceneryLen; j++) {
            tile.scenery[j] = tile.scenery[j + 1];
            tile.scenerySides[j] = tile.scenerySides[j + 1];
        }
        tile.scenery[tile.sceneryLen] = nullptr;
        break;
    }
    tile.allScenerySides = 0;
    for (int i = 0; i < tile.sceneryLen; i++) tile.allScenerySides |= tile.scenerySides[i];
}

void takeOff(const Ref<Scenery>& scenery) {
    for (int x = scenery->xMin; x <= scenery->xMax; x++) {
        for (int y = scenery->yMin; y <= scenery->yMax; y++) {
            if (Tile* const tile = tileAt(scenery->level, x, y)) takeOff(*tile, *scenery);
        }
    }
}

// Under water, scenery makes the water of its tiles the same.
void spreadWater(const Scenery& scenery) {
    int water = 0;
    for (int x = scenery.xMin; x <= scenery.xMax; x++) {
        for (int y = scenery.yMin; y <= scenery.yMax; y++) {
            if (const int here = SceneGraph::tileWaterData[x][y]) water = here;
        }
    }
    for (int x = scenery.xMin; x <= scenery.xMax; x++) {
        for (int y = scenery.yMin; y <= scenery.yMax; y++) {
            int& here = SceneGraph::tileWaterData[x][y];
            if (here == 0) here = water;
        }
    }
}

// Puts it on its tiles. False if they aren't all on the map, or one is full.
bool putOn(const Ref<Scenery>& scenery) {
    const Scenery& it = *scenery;
    for (int x = it.xMin; x <= it.xMax; x++) {
        for (int y = it.yMin; y <= it.yMax; y++) {
            if (!isOnMap(x, y)) return false;
            const Tile* const tile = tileAt(it.level, x, y);
            if (tile != nullptr && tile->sceneryLen >= Tile::MAX_SCENERY) return false;
        }
    }
    for (int x = it.xMin; x <= it.xMax; x++) {
        for (int y = it.yMin; y <= it.yMax; y++) {
            const int sides = (x > it.xMin ? WEST : 0) | (x < it.xMax ? EAST : 0) | (y > it.yMin ? SOUTH : 0) | (y < it.yMax ? NORTH : 0);
            Tile& tile = SceneGraph::makeTile(it.level, x, y);
            tile.scenery[tile.sceneryLen] = scenery;
            tile.scenerySides[tile.sceneryLen++] = sides;
            tile.allScenerySides |= sides;
        }
    }
    if (SceneGraph::tileHeights == SceneGraph::underwaterTileHeights) spreadWater(it);
    return true;
}

Ref<Scenery> makeScenery(int level, int xFine, int yFine, int zFine, const Ref<Entity>& entity, int64_t key) {
    const Ref<Scenery> scenery = makeRef<Scenery>();
    scenery->entity = entity;
    scenery->level = level;
    scenery->xFine = xFine;
    scenery->yFine = yFine;
    scenery->zFine = zFine;
    scenery->key = key;
    return scenery;
}

template <typename Thing>
Ref<Thing> makeInMiddle(int x, int y, int zFine, int64_t key) {
    const Ref<Thing> thing = makeRef<Thing>();
    thing->xFine = x * 128 + 64;
    thing->yFine = y * 128 + 64;
    thing->zFine = zFine;
    thing->key = key;
    return thing;
}

int middleHeight(int level, int x, int y) {
    const Array<Array<int>>& heights = SceneGraph::tileHeights[level];
    return (heights[x][y] + heights[x + 1][y] + heights[x][y + 1] + heights[x + 1][y + 1]) / 4;
}

bool canMerge(const Ref<Entity>& entity) { return entity != nullptr && entity->canMerge(); }

// Smooths the light where an object touches those on the next tiles and on the level above. Those
// before it have been done with the others.
void mergeNormals(const Ref<Entity>& entity, int level, int x, int y, int width, int length) {
    for (int above = 0; above < 2 && level + above < SceneGraph::levels(); above++) {
        const bool isSameLevel = above == 0;
        const int fromX = x - above, toX = x + width, fromY = y - 1, toY = y + length;
        for (int atX = std::max(fromX, 0); atX <= std::min(toX, SIZE - 1); atX++) {
            for (int atY = std::max(fromY, 0); atY <= std::min(toY, SIZE - 1); atY++) {
                if (isSameLevel && atX < toX && atY < toY && (atY >= y || atX == x)) continue;
                const Tile* const tile = tileAt(level + above, atX, atY);
                if (tile == nullptr) continue;
                const int down = middleHeight(level + above, atX, atY) - middleHeight(level, x, y);
                const auto merge = [&](const Ref<Entity>& other, int otherX, int otherY, int otherWidth, int otherLength) {
                    if (canMerge(other)) entity->mergeNormals(other, (otherX - x) * 128 + (otherWidth - width) * 64, down, (otherY - y) * 128 + (otherLength - length) * 64, isSameLevel);
                };
                if (tile->wall != nullptr) {
                    merge(tile->wall->primary, atX, atY, 1, 1);
                    merge(tile->wall->secondary, atX, atY, 1, 1);
                }
                for (int i = 0; i < tile->sceneryLen; i++) {
                    const Scenery& other = *tile->scenery[i];
                    if ((atX != other.xMin && atX != fromX) || (atY != other.yMin && atY != fromY)) continue;
                    merge(other.entity, other.xMin, other.yMin, other.xMax + 1 - other.xMin, other.yMax + 1 - other.yMin);
                }
            }
        }
    }
}

void mergeDecorNormals(const Ref<Entity>& entity, int level, int x, int y) {
    static const int STEPS[][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    for (const auto& step : STEPS) {
        if (!isOnMap(x + step[0], y + step[1])) continue;
        const Tile* const tile = tileAt(level, x + step[0], y + step[1]);
        if (tile != nullptr && tile->groundDecor != nullptr && canMerge(tile->groundDecor->entity)) {
            entity->mergeNormals(tile->groundDecor->entity, step[0] * 128, 0, step[1] * 128, true);
        }
    }
}

} // namespace

void SceneGraph::clear() {
    for (const Array<Array<Array<Ref<Tile>>>>* all : {&s_surface, &s_underwater}) {
        if (*all == nullptr) continue;
        for (const Array<Array<Ref<Tile>>>& level : *all) {
            for (const Array<Ref<Tile>>& column : level) std::fill(column.begin(), column.end(), nullptr);
        }
    }
    surfaceMeshes = s_underwaterMeshes = nullptr;
    s_moving.clear();
    Occlusion::clear();
}

void SceneGraph::init(int tileVisibility, bool withUnderwater) {
    clear();
    visibility = tileVisibility;
    s_underwater = nullptr;
    s_surface = newArray3D<Ref<Tile>>(4, SIZE, SIZE);
    surfaceTileHeights = newArray3D<int>(4, SIZE + 1, SIZE + 1);
    if (GlRenderer::enabled) surfaceMeshes = Array<Array<Ref<GlTile>>>(4);
    tileWaterData = nullptr;
    underwaterTileHeights = nullptr;
    if (withUnderwater) {
        s_underwater = newArray3D<Ref<Tile>>(1, SIZE, SIZE);
        tileWaterData = newArray2D<int>(SIZE, SIZE);
        underwaterTileHeights = newArray3D<int>(1, SIZE + 1, SIZE + 1);
        if (GlRenderer::enabled) s_underwaterMeshes = Array<Array<Ref<GlTile>>>(1);
    }
    setUnderwater(false);
}

void SceneGraph::setUnderwater(bool underwater) {
    tiles = underwater ? s_underwater : s_surface;
    tileHeights = underwater ? underwaterTileHeights : surfaceTileHeights;
    meshes = underwater ? s_underwaterMeshes : surfaceMeshes;
}

bool SceneGraph::hasUnderwater() { return s_underwater != nullptr; }

int SceneGraph::levels() { return tiles.length(); }

void SceneGraph::setBaseLevel(int level) {
    startLevel = level;
    for (int x = 0; x < SIZE; x++) {
        for (int y = 0; y < SIZE; y++) {
            if (tiles[level][x][y] == nullptr) tiles[level][x][y] = makeRef<Tile>(level, x, y);
        }
    }
}

bool SceneGraph::allLevelsAreVisible() { return GlRenderer::enabled || Preferences::allLevelsVisible; }

int SceneGraph::getRenderLevel(int y, int x, int plane) {
    if ((renderFlags[plane][x][y] & 8) != 0) return 0;
    return plane > 0 && (renderFlags[1][x][y] & 2) != 0 ? plane - 1 : plane;
}

bool SceneGraph::isShown(int level, int x, int y) {
    if (allLevelsAreVisible() || (renderFlags[0][x][y] & 2) != 0) return true;
    return (renderFlags[level][x][y] & 16) == 0 && getRenderLevel(y, x, level) == centralPlane;
}

int SceneGraph::getTileHeight(int level, int xFine, int yFine) {
    const int x = xFine >> 7, y = yFine >> 7;
    if (!tileHeights || !isOnMap(x, y)) return 0;
    const int partX = xFine & 127, partY = yFine & 127;
    const bool isBridge = level < 3 && (renderFlags[1][x][y] & 2) != 0;
    const Array<Array<int>>& heights = tileHeights[isBridge ? level + 1 : level];
    const int south = (partX * heights[x + 1][y] + (128 - partX) * heights[x][y]) >> 7;
    const int north = (partX * heights[x + 1][y + 1] + (128 - partX) * heights[x][y + 1]) >> 7;
    return (partY * north + (128 - partY) * south) >> 7;
}

Tile& SceneGraph::makeTile(int level, int x, int y) {
    for (int l = level; l >= 0; l--) {
        if (tiles[l][x][y] == nullptr) tiles[l][x][y] = makeRef<Tile>(l, x, y);
    }
    return *tiles[level][x][y];
}

void SceneGraph::bridgeTile(int x, int y) {
    const Ref<Tile> below = tiles[0][x][y];
    for (int level = 0; level < 3; level++) {
        tiles[level][x][y] = tiles[level + 1][x][y];
        Tile* const tile = tileAt(level, x, y);
        if (tile == nullptr) continue;
        tile->drawLevel--;
        for (int i = 0; i < tile->sceneryLen; i++) {
            Scenery& scenery = *tile->scenery[i];
            if (scenery.isLoc() && scenery.xMin == x && scenery.yMin == y) scenery.level--;
        }
    }
    tiles[3][x][y] = nullptr;
    makeTile(0, x, y).underBridge = below;
}

void SceneGraph::mergeNormals() {
    for (int level = 0; level < levels(); level++) {
        for (int x = 0; x < SIZE; x++) {
            for (int y = 0; y < SIZE; y++) {
                Tile* const tile = tileAt(level, x, y);
                if (tile == nullptr) continue;
                if (Wall* const wall = tile->wall.get()) {
                    if (canMerge(wall->primary)) {
                        rt4::mergeNormals(wall->primary, level, x, y, 1, 1);
                        if (canMerge(wall->secondary)) {
                            rt4::mergeNormals(wall->secondary, level, x, y, 1, 1);
                            wall->primary->mergeNormals(wall->secondary, 0, 0, 0, false);
                            wall->secondary = wall->secondary->createModel();
                        }
                        wall->primary = wall->primary->createModel();
                    }
                }
                for (int i = 0; i < tile->sceneryLen; i++) {
                    Scenery& scenery = *tile->scenery[i];
                    if (!canMerge(scenery.entity)) continue;
                    rt4::mergeNormals(scenery.entity, level, x, y, scenery.xMax + 1 - scenery.xMin, scenery.yMax + 1 - scenery.yMin);
                    scenery.entity = scenery.entity->createModel();
                }
                if (GroundDecor* const decor = tile->groundDecor.get()) {
                    if (!canMerge(decor->entity)) continue;
                    mergeDecorNormals(decor->entity, level, x, y);
                    decor->entity = decor->entity->createModel();
                }
            }
        }
    }
}

int64_t SceneGraph::getKey(int level, int layer, int x, int y) {
    const Tile* const tile = tileAt(level, x, y);
    if (tile == nullptr) return 0;
    switch (layer) {
        case MapLocs::WALL: return tile->wall == nullptr ? 0 : tile->wall->key;
        case MapLocs::WALL_DECOR: return tile->wallDecor == nullptr ? 0 : tile->wallDecor->key;
        case MapLocs::GROUND_DECOR: return tile->groundDecor == nullptr ? 0 : tile->groundDecor->key;
        case MapLocs::SCENERY: {
            const Ref<Scenery> scenery = locAt(level, x, y);
            return scenery == nullptr ? 0 : scenery->key;
        }
        default: return 0;
    }
}

Ref<Entity>* SceneGraph::getEntity(int level, int layer, int x, int y, bool second) {
    Tile* const tile = tileAt(level, x, y);
    if (tile == nullptr) return nullptr;
    switch (layer) {
        case MapLocs::WALL: return tile->wall == nullptr ? nullptr : second ? &tile->wall->secondary : &tile->wall->primary;
        case MapLocs::WALL_DECOR: return tile->wallDecor == nullptr ? nullptr : second ? &tile->wallDecor->secondary : &tile->wallDecor->primary;
        case MapLocs::GROUND_DECOR: return tile->groundDecor == nullptr ? nullptr : &tile->groundDecor->entity;
        case MapLocs::SCENERY: {
            Scenery* const scenery = locAt(level, x, y).get();
            return scenery == nullptr ? nullptr : &scenery->entity;
        }
        default: return nullptr;
    }
}

bool SceneGraph::hasKey(int level, int x, int y, int64_t key) {
    const Tile* const tile = tileAt(level, x, y);
    if (tile == nullptr) return false;
    if (tile->wall != nullptr && tile->wall->key == key) return true;
    if (tile->wallDecor != nullptr && tile->wallDecor->key == key) return true;
    if (tile->groundDecor != nullptr && tile->groundDecor->key == key) return true;
    return std::any_of(tile->scenery, tile->scenery + tile->sceneryLen, [&](const Ref<Scenery>& scenery) { return scenery->key == key; });
}

void SceneGraph::setWall(int level, int x, int y, int zFine, const Ref<Entity>& primary, const Ref<Entity>& secondary, int primaryFlags, int secondaryFlags, int64_t key) {
    if (primary == nullptr && secondary == nullptr) return;
    const Ref<Wall> wall = makeInMiddle<Wall>(x, y, zFine, key);
    wall->primary = primary;
    wall->secondary = secondary;
    wall->primaryFlags = primaryFlags;
    wall->secondaryFlags = secondaryFlags;
    makeTile(level, x, y).wall = wall;
}

void SceneGraph::setWallDecor(int level, int x, int y, int zFine, const Ref<Entity>& primary, const Ref<Entity>& secondary, int flags, int rotation, int xOffset, int yOffset, int64_t key) {
    if (primary == nullptr) return;
    const Ref<WallDecor> decor = makeInMiddle<WallDecor>(x, y, zFine, key);
    decor->primary = primary;
    decor->secondary = secondary;
    decor->flags = flags;
    decor->rotation = rotation;
    decor->xOffset = xOffset;
    decor->yOffset = yOffset;
    makeTile(level, x, y).wallDecor = decor;
}

void SceneGraph::moveWallDecor(int level, int x, int y, int wallThickness) {
    const Tile* const tile = tileAt(level, x, y);
    if (tile == nullptr || tile->wallDecor == nullptr) return;
    tile->wallDecor->xOffset = tile->wallDecor->xOffset * wallThickness / 16;
    tile->wallDecor->yOffset = tile->wallDecor->yOffset * wallThickness / 16;
}

void SceneGraph::setGroundDecor(int level, int x, int y, int zFine, const Ref<Entity>& entity, int64_t key, bool flat) {
    if (entity == nullptr) return;
    const Ref<GroundDecor> decor = makeInMiddle<GroundDecor>(x, y, zFine, key);
    decor->entity = entity;
    decor->flat = flat;
    if (tiles[level][x][y] == nullptr) tiles[level][x][y] = makeRef<Tile>(level, x, y);
    tiles[level][x][y]->groundDecor = decor;
}

bool SceneGraph::addScenery(int level, int x, int y, int zFine, int width, int length, const Ref<Entity>& entity, int64_t key) {
    if (entity == nullptr) return true;
    const Ref<Scenery> scenery = makeScenery(level, x * 128 + width * 64, y * 128 + length * 64, zFine, entity, key);
    scenery->xMin = x;
    scenery->yMin = y;
    scenery->xMax = x + width - 1;
    scenery->yMax = y + length - 1;
    return putOn(scenery);
}

Ref<Wall> SceneGraph::removeWall(int level, int x, int y) {
    Tile* const tile = tileAt(level, x, y);
    return tile == nullptr ? Ref<Wall>() : std::move(tile->wall);
}

Ref<WallDecor> SceneGraph::removeWallDecor(int level, int x, int y) {
    Tile* const tile = tileAt(level, x, y);
    return tile == nullptr ? Ref<WallDecor>() : std::move(tile->wallDecor);
}

Ref<GroundDecor> SceneGraph::removeGroundDecor(int level, int x, int y) {
    Tile* const tile = tileAt(level, x, y);
    return tile == nullptr ? Ref<GroundDecor>() : std::move(tile->groundDecor);
}

Ref<Scenery> SceneGraph::removeScenery(int level, int x, int y) {
    const Ref<Scenery> scenery = locAt(level, x, y);
    if (scenery != nullptr) takeOff(scenery);
    return scenery;
}

void SceneGraph::setObjStack(int level, int x, int y, int zFine, const Ref<Entity>& primary, int64_t key, const Ref<Entity>& secondary, const Ref<Entity>& tertiary) {
    const Ref<ObjStackEntity> items = makeInMiddle<ObjStackEntity>(x, y, zFine, key);
    items->primary = primary;
    items->secondary = secondary;
    items->tertiary = tertiary;
    if (tiles[level][x][y] == nullptr) tiles[level][x][y] = makeRef<Tile>(level, x, y);
    Tile& tile = *tiles[level][x][y];
    int top = 0;  // of the highest thing there that items can lie on
    for (int i = 0; i < tile.sceneryLen; i++) {
        if ((tile.scenery[i]->key >> 22 & 1) == 0) continue;
        const int minY = tile.scenery[i]->entity->getMinY();
        if (minY != -32768) top = std::min(top, minY);
    }
    items->heightOffset = -top;
    tile.objStack = items;
}

void SceneGraph::removeObjStack(int level, int x, int y) {
    if (Tile* const tile = tileAt(level, x, y)) tile->objStack = nullptr;
}

void SceneGraph::addMoving(int level, int xFine, int yFine, int zFine, int radius, const Ref<Entity>& entity, int angle, int64_t key, bool isLong) {
    if (entity == nullptr) return;
    int xMin = xFine - radius, yMin = yFine - radius, xMax = xFine + radius, yMax = yFine + radius;
    if (isLong) {
        if (angle > 640 && angle < 1408) yMax += 128;
        if (angle > 1152 && angle < 1920) xMax += 128;
        if (angle > 1664 || angle < 384) yMin -= 128;
        if (angle > 128 && angle < 896) xMin -= 128;
    }
    addMovingOn(level, xFine, yFine, zFine, entity, angle, key, xMin / 128, yMin / 128, xMax / 128, yMax / 128);
}

void SceneGraph::addMovingOn(int level, int xFine, int yFine, int zFine, const Ref<Entity>& entity, int angle, int64_t key, int xMin, int yMin, int xMax, int yMax) {
    if (entity == nullptr) return;
    const Ref<Scenery> scenery = makeScenery(level, xFine, yFine, zFine, entity, key);
    scenery->orientation = angle;
    scenery->xMin = xMin;
    scenery->yMin = yMin;
    scenery->xMax = xMax;
    scenery->yMax = yMax;
    if (putOn(scenery)) s_moving.push_back(scenery);
}

void SceneGraph::removeMoving() {
    for (const Ref<Scenery>& scenery : s_moving) takeOff(scenery);
    s_moving.clear();
}

int SceneGraph::movingCount() { return (int)s_moving.size(); }

void SceneGraph::clinit() {
    lightnessJitter = truncToInt(randomDouble() * 17.0) - 8;
    hueJitter = truncToInt(randomDouble() * 33.0) - 16;
}

} // namespace rt4
