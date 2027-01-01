#include "world/SceneGraph.h"

#include "client/Client.h"
#include <algorithm>
#include <utility>

#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/Random.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlTile.h"
#include "world/MapLocs.h"
#include "world/Occlusion.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareModel.h"
#include "world/NearModels.h"
#include "world/Tile.h"

namespace rt4 {

namespace {

const int SIZE = SceneGraph::SIZE;

bool isOnMap(int x, int y) { return x >= 0 && y >= 0 && x < SIZE && y < SIZE; }

Tile* tileAt(Client& client, int level, int x, int y) { return client.scene.tiles().at(level, x, y).get(); }

// The object of the scenery layer that starts on a tile
Ref<Scenery> locAt(Client& client, int level, int x, int y) {
    if (const Tile* const tile = tileAt(client, level, x, y)) {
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

void takeOff(Client& client, const Ref<Scenery>& scenery) {
    for (int x = scenery->xMin; x <= scenery->xMax; x++) {
        for (int y = scenery->yMin; y <= scenery->yMax; y++) {
            if (Tile* const tile = tileAt(client, scenery->level, x, y)) takeOff(*tile, *scenery);
        }
    }
}

// Under water, scenery makes the water of its tiles the same.
void spreadWater(Client& client, const Scenery& scenery) {
    int water = 0;
    for (int x = scenery.xMin; x <= scenery.xMax; x++) {
        for (int y = scenery.yMin; y <= scenery.yMax; y++) {
            if (const int here = client.scene.tileWaterData.at(x, y)) water = here;
        }
    }
    for (int x = scenery.xMin; x <= scenery.xMax; x++) {
        for (int y = scenery.yMin; y <= scenery.yMax; y++) {
            int& here = client.scene.tileWaterData.at(x, y);
            if (here == 0) here = water;
        }
    }
}

// Puts it on its tiles. False if they aren't all on the map, or one is full.
bool putOn(Client& client, const Ref<Scenery>& scenery) {
    const Scenery& it = *scenery;
    for (int x = it.xMin; x <= it.xMax; x++) {
        for (int y = it.yMin; y <= it.yMax; y++) {
            if (!isOnMap(x, y)) return false;
            const Tile* const tile = tileAt(client, it.level, x, y);
            if (tile != nullptr && tile->sceneryLen >= Tile::MAX_SCENERY) return false;
        }
    }
    for (int x = it.xMin; x <= it.xMax; x++) {
        for (int y = it.yMin; y <= it.yMax; y++) {
            const int sides = (x > it.xMin ? WEST : 0) | (x < it.xMax ? EAST : 0) | (y > it.yMin ? SOUTH : 0) | (y < it.yMax ? NORTH : 0);
            Tile& tile = client.scene.makeTile(it.level, x, y);
            tile.scenery.makeRoom(tile.sceneryLen + 1);
            tile.scenery[tile.sceneryLen] = scenery;
            tile.scenerySides[tile.sceneryLen++] = (uint8_t)sides;
            tile.allScenerySides |= (uint8_t)sides;
        }
    }
    if (client.scene.isUnderwater()) spreadWater(client, it);
    return true;
}

Ref<Scenery> makeScenery(int level, int xFine, int yFine, int zFine, const Ref<Entity>& entity, int64_t key) {
    const Ref<Scenery> scenery = makeRef<Scenery>();
    scenery->entity = entity;
    scenery->level = (int8_t)level;
    scenery->xFine = xFine;
    scenery->yFine = yFine;
    scenery->zFine = zFine;
    scenery->key = key;
    return scenery;
}

template <typename Thing>
Owned<Thing> makeInMiddle(int x, int y, int zFine, int64_t key) {
    Owned<Thing> thing = makeOwned<Thing>();
    thing->xFine = x * 128 + 64;
    thing->yFine = y * 128 + 64;
    thing->zFine = zFine;
    thing->key = key;
    return thing;
}

int middleHeight(Client& client, int level, int x, int y) {
    const Grid<int>& heights = client.scene.tileHeights()[level];
    return (heights.at(x, y) + heights.at(x + 1, y) + heights.at(x, y + 1) + heights.at(x + 1, y + 1)) / 4;
}

bool canMerge(const Ref<Entity>& entity) { return entity != nullptr && entity->canMerge(); }

// Smooths the light where an object touches those on the next tiles and on the level above. Those
// before it have been done with the others.
template <typename Find>
void mergeNormals(Client& client, Find find, const Ref<Entity>& entity, int level, int x, int y, int width, int length) {
    for (int above = 0; above < 2 && level + above < client.scene.levels(); above++) {
        const bool isSameLevel = above == 0;
        const int fromX = x - above, toX = x + width, fromY = y - 1, toY = y + length;
        for (int atX = std::max(fromX, 0); atX <= std::min(toX, SIZE - 1); atX++) {
            for (int atY = std::max(fromY, 0); atY <= std::min(toY, SIZE - 1); atY++) {
                if (isSameLevel && atX < toX && atY < toY && (atY >= y || atX == x)) continue;
                const Tile* const tile = find(level + above, atX, atY);
                if (tile == nullptr) continue;
                const int down = middleHeight(client, level + above, atX, atY) - middleHeight(client, level, x, y);
                const auto merge = [&](const Ref<Entity>& other, int otherX, int otherY, int otherWidth, int otherLength) {
                    if (canMerge(other)) entity->mergeNormals(client, other, (otherX - x) * 128 + (otherWidth - width) * 64, down, (otherY - y) * 128 + (otherLength - length) * 64, isSameLevel);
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

template <typename Find>
void mergeDecorNormals(Client& client, Find find, const Ref<Entity>& entity, int level, int x, int y) {
    static const int STEPS[][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    for (const auto& step : STEPS) {
        if (!isOnMap(x + step[0], y + step[1])) continue;
        const Tile* const tile = find(level, x + step[0], y + step[1]);
        if (tile != nullptr && tile->groundDecor() != nullptr && canMerge(tile->groundDecor()->entity)) {
            entity->mergeNormals(client, tile->groundDecor()->entity, step[0] * 128, 0, step[1] * 128, true);
        }
    }
}

} // namespace

struct SceneGraph::Hidden {
    std::vector<Ref<Scenery>> moving;
};

namespace {

typedef SceneGraph::Hidden Hidden;

} // namespace

SceneGraph::SceneGraph(Client& client) : client_(client), hidden(new Hidden()) {}
SceneGraph::~SceneGraph() = default;

void SceneGraph::clear() {
    Hidden& my = *hidden;
    for (Map* const map : {&surface, &underwater}) {
        map->tiles.clear();
        for (std::vector<Owned<GlTile>>& level : map->meshes) level.clear();
    }
    my.moving.clear();
    client_.occlusion.clear();
}

void SceneGraph::init(int tileVisibility, bool withUnderwater) {
    clear();
    client_.nearModels.clear();
    visibility = tileVisibility;
    surface.tiles = LevelGrids<Owned<Tile>>(4, SIZE, SIZE);
    surface.heights = LevelGrids<int>(4, SIZE + 1, SIZE + 1);
    underwater = Map();
    tileWaterData = Grid<int>();
    if (withUnderwater) {
        underwater.tiles = LevelGrids<Owned<Tile>>(1, SIZE, SIZE);
        underwater.heights = LevelGrids<int>(1, SIZE + 1, SIZE + 1);
        tileWaterData = Grid<int>(SIZE, SIZE);
    }
    setUnderwater(false);
}

void SceneGraph::setUnderwater(bool isUnderwater) { shown = isUnderwater ? &underwater : &surface; }

bool SceneGraph::hasUnderwater() { return !underwater.tiles.empty(); }

int SceneGraph::levels() { return tiles().levels(); }

void SceneGraph::setBaseLevel(int level) {
    startLevel = level;
    for (int x = 0; x < SIZE; x++) {
        for (int y = 0; y < SIZE; y++) {
            if (tiles().at(level, x, y) == nullptr) tiles().at(level, x, y) = makeOwned<Tile>(level, x, y);
        }
    }
}

bool SceneGraph::allLevelsAreVisible() { return client_.gl.enabled || client_.preferences.allLevelsVisible || isBehindLogin; }

int SceneGraph::getRenderLevel(int y, int x, int plane) {
    if ((renderFlags.at(plane, x, y) & 8) != 0) return 0;
    return plane > 0 && (renderFlags.at(1, x, y) & 2) != 0 ? plane - 1 : plane;
}

bool SceneGraph::isShown(int level, int x, int y) {
    if (allLevelsAreVisible() || (renderFlags.at(0, x, y) & 2) != 0) return true;
    return (renderFlags.at(level, x, y) & 16) == 0 && getRenderLevel(y, x, level) == centralPlane;
}

int SceneGraph::getTileHeight(int level, int xFine, int yFine) {
    const int x = xFine >> 7, y = yFine >> 7;
    if (tileHeights().empty() || !isOnMap(x, y)) return 0;
    const int partX = xFine & 127, partY = yFine & 127;
    const bool isBridge = level < 3 && (renderFlags.at(1, x, y) & 2) != 0;
    const Grid<int>& heights = tileHeights()[isBridge ? level + 1 : level];
    const int south = (partX * heights.at(x + 1, y) + (128 - partX) * heights.at(x, y)) >> 7;
    const int north = (partX * heights.at(x + 1, y + 1) + (128 - partX) * heights.at(x, y + 1)) >> 7;
    return (partY * north + (128 - partY) * south) >> 7;
}

Tile& SceneGraph::makeTile(int level, int x, int y) {
    for (int l = level; l >= 0; l--) {
        if (tiles().at(l, x, y) == nullptr) tiles().at(l, x, y) = makeOwned<Tile>(l, x, y);
    }
    return *tiles().at(level, x, y);
}

void SceneGraph::bridgeTile(int x, int y) {
    Owned<Tile> below = std::move(tiles().at(0, x, y));
    for (int level = 0; level < 3; level++) {
        tiles().at(level, x, y) = std::move(tiles().at(level + 1, x, y));
        Tile* const tile = tileAt(client_, level, x, y);
        if (tile == nullptr) continue;
        tile->drawLevel--;
        for (int i = 0; i < tile->sceneryLen; i++) {
            Scenery& scenery = *tile->scenery[i];
            if (scenery.isLoc() && scenery.xMin == x && scenery.yMin == y) scenery.level--;
        }
    }
    tiles().at(3, x, y) = nullptr;
    makeTile(0, x, y).extras().underBridge = std::move(below);
}

void SceneGraph::packModels() {
    SoftwareModel::Packing packing;
    const auto pack = [&](const Ref<Entity>& entity) {
        if (SoftwareModel* const model = dynamic_cast<SoftwareModel*>(entity.get())) model->pack(packing);
    };
    for (Grid<Owned<Tile>>& level : tiles()) {
        for (int x = 0; x < SIZE; x++) {
            for (int y = 0; y < SIZE; y++) {
                for (const Tile* tile = level.at(x, y).get(); tile != nullptr; tile = tile->underBridge()) {
                    if (tile->wall != nullptr) {
                        pack(tile->wall->primary);
                        pack(tile->wall->secondary);
                    }
                    if (tile->wallDecor() != nullptr) {
                        pack(tile->wallDecor()->primary);
                        pack(tile->wallDecor()->secondary);
                    }
                    if (tile->groundDecor() != nullptr) pack(tile->groundDecor()->entity);
                    for (int i = 0; i < tile->sceneryLen; i++) if (tile->scenery[i]->isLoc()) pack(tile->scenery[i]->entity);
                }
            }
        }
    }
}

Tile* SceneGraph::tileOfGround(int level, int x, int y) {
    if (!isBridge(x, y)) return tileAt(client_, level, x, y);
    if (level > 0) return tileAt(client_, level - 1, x, y);
    const Tile* const bridge = tileAt(client_, 0, x, y);
    return bridge == nullptr ? nullptr : bridge->underBridge();
}

void SceneGraph::mergeNormals(int level, int x, int y, bool areBridged, const std::function<void(Ref<Entity>&)>& finish) {
    const auto find = [&](int level, int x, int y) { return areBridged ? tileOfGround(level, x, y) : tileAt(client_, level, x, y); };
    Tile* const tile = find(level, x, y);
    if (tile == nullptr) return;
    if (Wall* const wall = tile->wall.get()) {
        if (canMerge(wall->primary)) {
            rt4::mergeNormals(client_, find, wall->primary, level, x, y, 1, 1);
            if (canMerge(wall->secondary)) {
                rt4::mergeNormals(client_, find, wall->secondary, level, x, y, 1, 1);
                wall->primary->mergeNormals(client_, wall->secondary, 0, 0, 0, false);
                finish(wall->secondary);
            }
            finish(wall->primary);
        }
    }
    for (int i = 0; i < tile->sceneryLen; i++) {
        Scenery& scenery = *tile->scenery[i];
        if (scenery.xMin != x || scenery.yMin != y || !canMerge(scenery.entity)) continue;  // the others were done there
        rt4::mergeNormals(client_, find, scenery.entity, level, x, y, scenery.xMax + 1 - scenery.xMin, scenery.yMax + 1 - scenery.yMin);
        finish(scenery.entity);
    }
    GroundDecor* const decor = tile->groundDecor();
    if (decor == nullptr || !canMerge(decor->entity)) return;
    mergeDecorNormals(client_, find, decor->entity, level, x, y);
    finish(decor->entity);
}

void SceneGraph::mergeNormals() {
    for (int level = 0; level < levels(); level++) {
        for (int x = 0; x < SIZE; x++) {
            for (int y = 0; y < SIZE; y++) mergeNormals(level, x, y, false, [this](Ref<Entity>& entity) { entity = entity->createModel(client_); });
        }
    }
}

int64_t SceneGraph::getKey(int level, int layer, int x, int y) {
    const Tile* const tile = tileAt(client_, level, x, y);
    if (tile == nullptr) return 0;
    switch (layer) {
        case MapLocs::WALL: return tile->wall == nullptr ? 0 : tile->wall->key;
        case MapLocs::WALL_DECOR: return tile->wallDecor() == nullptr ? 0 : tile->wallDecor()->key;
        case MapLocs::GROUND_DECOR: return tile->groundDecor() == nullptr ? 0 : tile->groundDecor()->key;
        case MapLocs::SCENERY: {
            const Ref<Scenery> scenery = locAt(client_, level, x, y);
            return scenery == nullptr ? 0 : scenery->key;
        }
        default: return 0;
    }
}

Ref<Entity>* SceneGraph::getEntity(int level, int layer, int x, int y, bool second) {
    Tile* const tile = tileAt(client_, level, x, y);
    if (tile == nullptr) return nullptr;
    switch (layer) {
        case MapLocs::WALL: return tile->wall == nullptr ? nullptr : second ? &tile->wall->secondary : &tile->wall->primary;
        case MapLocs::WALL_DECOR: return tile->wallDecor() == nullptr ? nullptr : second ? &tile->wallDecor()->secondary : &tile->wallDecor()->primary;
        case MapLocs::GROUND_DECOR: return tile->groundDecor() == nullptr ? nullptr : &tile->groundDecor()->entity;
        case MapLocs::SCENERY: {
            Scenery* const scenery = locAt(client_, level, x, y).get();
            return scenery == nullptr ? nullptr : &scenery->entity;
        }
        default: return nullptr;
    }
}

bool SceneGraph::hasKey(int level, int x, int y, int64_t key) {
    const Tile* const tile = tileAt(client_, level, x, y);
    if (tile == nullptr) return false;
    if (tile->wall != nullptr && tile->wall->key == key) return true;
    if (tile->wallDecor() != nullptr && tile->wallDecor()->key == key) return true;
    if (tile->groundDecor() != nullptr && tile->groundDecor()->key == key) return true;
    for (int i = 0; i < tile->sceneryLen; i++) {
        if (tile->scenery[i]->key == key) return true;
    }
    return false;
}

void SceneGraph::setWall(int level, int x, int y, int zFine, const Ref<Entity>& primary, const Ref<Entity>& secondary, int primaryFlags, int secondaryFlags, int64_t key) {
    if (primary == nullptr && secondary == nullptr) return;
    Owned<Wall> wall = makeInMiddle<Wall>(x, y, zFine, key);
    wall->primary = primary;
    wall->secondary = secondary;
    wall->primaryFlags = (int16_t)primaryFlags;
    wall->secondaryFlags = (int16_t)secondaryFlags;
    makeTile(level, x, y).wall = std::move(wall);
}

void SceneGraph::setWallDecor(int level, int x, int y, int zFine, const Ref<Entity>& primary, const Ref<Entity>& secondary, int flags, int rotation, int xOffset, int yOffset, int64_t key) {
    if (primary == nullptr) return;
    Owned<WallDecor> decor = makeInMiddle<WallDecor>(x, y, zFine, key);
    decor->primary = primary;
    decor->secondary = secondary;
    decor->flags = (int16_t)flags;
    decor->rotation = (int16_t)rotation;
    decor->xOffset = (int16_t)xOffset;
    decor->yOffset = (int16_t)yOffset;
    makeTile(level, x, y).extras().wallDecor = std::move(decor);
}

void SceneGraph::moveWallDecor(int level, int x, int y, int wallThickness) {
    const Tile* const tile = tileAt(client_, level, x, y);
    if (tile == nullptr || tile->wallDecor() == nullptr) return;
    WallDecor& decor = *tile->wallDecor();
    decor.xOffset = (int16_t)(decor.xOffset * wallThickness / 16);
    decor.yOffset = (int16_t)(decor.yOffset * wallThickness / 16);
}

void SceneGraph::setGroundDecor(int level, int x, int y, int zFine, const Ref<Entity>& entity, int64_t key, bool flat) {
    if (entity == nullptr) return;
    Owned<GroundDecor> decor = makeInMiddle<GroundDecor>(x, y, zFine, key);
    decor->entity = entity;
    decor->flat = flat;
    if (tiles().at(level, x, y) == nullptr) tiles().at(level, x, y) = makeOwned<Tile>(level, x, y);
    tiles().at(level, x, y)->extras().groundDecor = std::move(decor);
}

bool SceneGraph::addScenery(int level, int x, int y, int zFine, int width, int length, const Ref<Entity>& entity, int64_t key) {
    if (entity == nullptr) return true;
    const Ref<Scenery> scenery = makeScenery(level, x * 128 + width * 64, y * 128 + length * 64, zFine, entity, key);
    scenery->xMin = (int16_t)x;
    scenery->yMin = (int16_t)y;
    scenery->xMax = (int16_t)(x + width - 1);
    scenery->yMax = (int16_t)(y + length - 1);
    return putOn(client_, scenery);
}

Owned<Wall> SceneGraph::removeWall(int level, int x, int y) {
    Tile* const tile = tileAt(client_, level, x, y);
    return tile == nullptr ? Owned<Wall>() : std::move(tile->wall);
}

Owned<WallDecor> SceneGraph::removeWallDecor(int level, int x, int y) {
    Tile* const tile = tileAt(client_, level, x, y);
    return tile == nullptr || tile->wallDecor() == nullptr ? Owned<WallDecor>() : std::move(tile->extras().wallDecor);
}

Owned<GroundDecor> SceneGraph::removeGroundDecor(int level, int x, int y) {
    Tile* const tile = tileAt(client_, level, x, y);
    return tile == nullptr || tile->groundDecor() == nullptr ? Owned<GroundDecor>() : std::move(tile->extras().groundDecor);
}

Ref<Scenery> SceneGraph::removeScenery(int level, int x, int y) {
    const Ref<Scenery> scenery = locAt(client_, level, x, y);
    if (scenery != nullptr) takeOff(client_, scenery);
    return scenery;
}

void SceneGraph::setObjStack(int level, int x, int y, int zFine, const Ref<Entity>& primary, int64_t key, const Ref<Entity>& secondary, const Ref<Entity>& tertiary) {
    Owned<ObjStackEntity> items = makeInMiddle<ObjStackEntity>(x, y, zFine, key);
    items->primary = primary;
    items->secondary = secondary;
    items->tertiary = tertiary;
    if (tiles().at(level, x, y) == nullptr) tiles().at(level, x, y) = makeOwned<Tile>(level, x, y);
    Tile& tile = *tiles().at(level, x, y);
    int top = 0;  // of the highest thing there that items can lie on
    for (int i = 0; i < tile.sceneryLen; i++) {
        if ((tile.scenery[i]->key >> 22 & 1) == 0) continue;
        const int minY = tile.scenery[i]->entity->getMinY();
        if (minY != -32768) top = std::min(top, minY);
    }
    items->heightOffset = -top;
    tile.extras().objStack = std::move(items);
}

void SceneGraph::removeObjStack(int level, int x, int y) {
    Tile* const tile = tileAt(client_, level, x, y);
    if (tile != nullptr && tile->objStack() != nullptr) tile->extras().objStack = nullptr;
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
    Hidden& my = *hidden;
    if (entity == nullptr) return;
    const Ref<Scenery> scenery = makeScenery(level, xFine, yFine, zFine, entity, key);
    scenery->orientation = (int16_t)angle;
    scenery->xMin = (int16_t)xMin;
    scenery->yMin = (int16_t)yMin;
    scenery->xMax = (int16_t)xMax;
    scenery->yMax = (int16_t)yMax;
    if (putOn(client_, scenery)) my.moving.push_back(scenery);
}

void SceneGraph::removeMoving() {
    Hidden& my = *hidden;
    for (const Ref<Scenery>& scenery : my.moving) takeOff(client_, scenery);
    my.moving.clear();
}

int SceneGraph::movingCount() { Hidden& my = *hidden; return (int)my.moving.size(); }

void SceneGraph::pickTint() {
    hueJitter = truncToInt(randomDouble() * 17.0) - 8;
    lightnessJitter = truncToInt(randomDouble() * 33.0) - 16;
}

} // namespace rt4
