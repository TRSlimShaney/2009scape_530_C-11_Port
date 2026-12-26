#include "world/MapLocs.h"

#include <algorithm>

#include "audio/AreaSoundManager.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "world/CollisionMap.h"
#include "world/GroundDecor.h"
#include "world/Loc.h"
#include "world/LocEntity.h"
#include "world/PathFinder.h"
#include "world/SceneGraph.h"
#include "world/Scenery.h"
#include "world/ShadowManager.h"
#include "world/Wall.h"
#include "world/WallDecor.h"

namespace rt4 {

namespace {

const int MAP_SIZE = 104;

enum Reason { LOADING, LOADING_UNDERWATER, CHANGE };

// One model of an object. Something on a wall can be moved away from it.
struct Part {
    int shape, rotation;
    int offsetX, offsetY;  // in 16ths of the wall's thickness
};

struct Parts {
    Part part[2];
    int count;
};

Parts partsOf(int shape, int rotation) {
    static const int SIDE_X[] = {1, 0, -1, 0}, SIDE_Y[] = {0, -1, 0, 1};
    static const int CORNER_X[] = {1, -1, -1, 1}, CORNER_Y[] = {-1, -1, 1, 1};
    const int decor = LocType::WALLDECOR_STRAIGHT_XOFFSET, opposite = ((rotation + 2) & 3) + 4;
    const int cornerX = CORNER_X[rotation], cornerY = CORNER_Y[rotation];
    switch (shape) {
        case LocType::WALL_L: return {{{shape, rotation + 4, 0, 0}, {shape, (rotation + 1) & 3, 0, 0}}, 2};
        case LocType::WALLDECOR_STRAIGHT_YOFFSET: return {{{decor, rotation, SIDE_X[rotation], SIDE_Y[rotation]}}, 1};
        case LocType::WALLDECOR_DIAGONAL_XOFFSET: return {{{decor, rotation + 4, cornerX, cornerY}}, 1};
        case LocType::WALLDECOR_DIAGONAL_YOFFSET: return {{{decor, opposite, 0, 0}}, 1};
        case LocType::WALLDECOR_DIAGONAL_BOTH: return {{{decor, rotation + 4, cornerX, cornerY}, {decor, opposite, cornerX, cornerY}}, 2};
        case LocType::CENTREPIECE_DIAGONAL: return {{{LocType::CENTREPIECE_STRAIGHT, rotation + 4, 0, 0}}, 1};
        default: return {{{shape, rotation, 0, 0}}, 1};
    }
}

// What an object is called in the scene
int64_t keyOf(const LocType& type, int id, int x, int y, int shape, int rotation, bool underwater) {
    int64_t key = x | y << 7 | shape << 14 | rotation << 20 | 2 << 29;
    if (type.interactable == 0 || underwater) key |= INT64_MIN;
    if (type.supportitems == 1) key |= 1 << 22;
    if (type.hasanimation) key |= INT32_MIN;  // in the original game this covers the id as well
    return key | (int64_t)id << 32;
}

int idOf(int64_t key) { return (int)ushr64(key, 32) & 0x7FFFFFFF; }

bool hasFlag(int level, int x, int y, int flag) { return (SceneGraph::renderFlags[level][x][y] & flag) != 0; }

// The corners of a tile, from the north-west one on clockwise
void shadeCorner(int level, int x, int y, int corner) {
    corner &= 3;
    SceneGraph::shadowmap[level][x + (corner == 1 || corner == 2)][y + (corner == 0 || corner == 1)] = 50;
}

// A wall hides what is behind it. Its side: 0 is west, and on clockwise.
void hideBehind(int level, int x, int y, int side) {
    side &= 3;
    SceneGraph::occludeFlags[level][x + (side == 2)][y + (side == 1)] |= side % 2 == 0 ? 1 : 2;
}

int64_t keyAt(int level, int layer, int x, int y) {
    switch (layer) {
        case MapLocs::WALL: return SceneGraph::getWallKey(level, x, y);
        case MapLocs::WALL_DECOR: return SceneGraph::getWallDecorKey(level, x, y);
        case MapLocs::SCENERY: return SceneGraph::getSceneryKey(level, x, y);
        case MapLocs::GROUND_DECOR: return SceneGraph::getGroundDecorKey(level, x, y);
        default: return 0;
    }
}

// How thick the wall there is, in 16ths of the usual
int wallThickness(int level, int x, int y) {
    const int64_t wall = SceneGraph::getWallKey(level, x, y);
    return wall == 0 ? 16 : LocTypeList::get(idOf(wall))->walloff;
}

// groundLevel: whose ground it is on. A bridge is a level lower than its ground.
void place(Reason reason, int level, int groundLevel, int x, int y, int id, int shape, int rotation, CollisionMap* collision) {
    const bool loading = reason == LOADING, underwater = reason == LOADING_UNDERWATER;
    if (loading && !SceneGraph::allLevelsAreVisible() && !hasFlag(0, x, y, 2)) {
        if (hasFlag(level, x, y, 16) || SceneGraph::getRenderLevel(y, x, level) != SceneGraph::centralPlane) return;
    }
    SceneGraph::firstVisibleLevel = std::min(SceneGraph::firstVisibleLevel, level);
    const Ref<LocType> type = LocTypeList::get(id);
    if (GlRenderer::enabled && type->render) return;

    const LocSite site(*type, groundLevel, x, y, rotation);
    const Array<Array<int>> heightsAbove = underwater ? SceneGraph::surfaceTileHeights[0] : site.heightsAbove;
    const int64_t key = keyOf(*type, id, x, y, shape, rotation, underwater);
    const bool castsShadow = type->castshadow && !underwater;
    if (type->hasAreaSound()) AreaSoundManager::add(type, rotation, level, x, y);

    const bool blocks = type->blockwalk != 0 && collision != nullptr;
    const auto blockScenery = [&] {
        if (blocks) collision->setScenery(x, y, site.width, site.length, type->blockrange, true);
    };
    const auto blockWall = [&] {
        if (blocks) collision->setWall(x, y, shape, rotation, type->blockrange, true);
    };
    const bool changes = type->anim != -1 || type->multiLocs != nullptr || type->dynamic;
    const auto build = [&](const Part& part) -> Ref<Entity> {
        if (changes) return makeRef<Loc>(id, part.shape, part.rotation, groundLevel, x, y, type->anim, type->allowrandomizedanimation, nullptr);
        const Ref<LocEntity> built = type->getStaticEntity(part.rotation, site.fineX, site.heights, part.shape, site.height, heightsAbove, loading, nullptr, castsShadow, site.fineY);
        const Ref<Entity> model = built->model;
        if (GlRenderer::enabled && castsShadow) ShadowManager::addObjectShadow(built->sprite, site.fineX - part.offsetX * 8, site.aboveGround, site.fineY - part.offsetY * 8);
        return model;
    };
    const Parts parts = partsOf(shape, rotation);
    const Part& first = parts.part[0];

    switch (shape) {
        case LocType::GROUNDDECOR:
            if (reason != CHANGE && !Preferences::showGroundDecorations && type->interactable == 0 && type->blockwalk != 1 && !type->forcedecor) return;
            SceneGraph::setGroundDecor(level, x, y, site.height, build(first), key, type->clipped);
            if (type->blockwalk == 1 && collision != nullptr) collision->flags[x][y] |= CollisionMap::GROUND_DECOR;
            break;

        case LocType::CENTREPIECE_STRAIGHT:
        case LocType::CENTREPIECE_DIAGONAL: {
            const Ref<Entity> entity = build(first);
            if (entity != nullptr && SceneGraph::addEntity(level, x, y, site.height, site.width, site.length, entity, key) && type->active && loading) {
                Model* const model = dynamic_cast<Model*>(entity.get());
                const int8_t shade = (int8_t)(model == nullptr ? 15 : std::min(model->bounds().radius / 4, 30));
                for (int cornerX = x; cornerX <= x + site.width; cornerX++) {
                    for (int cornerY = y; cornerY <= y + site.length; cornerY++) {
                        int8_t& at = SceneGraph::shadowmap[level][cornerX][cornerY];
                        at = std::max(at, shade);
                    }
                }
            }
            blockScenery();
            break;
        }

        case LocType::WALL_STRAIGHT:
        case LocType::WALL_DIAGONALCORNER:
        case LocType::WALL_L:
        case LocType::WALL_SQUARECORNER: {
            const bool isCorner = shape == LocType::WALL_DIAGONALCORNER || shape == LocType::WALL_SQUARECORNER;
            const Ref<Entity> primary = build(first);
            const bool hasSecond = parts.count == 2;
            const Ref<Entity> secondary = hasSecond ? build(parts.part[1]) : Ref<Entity>();
            SceneGraph::setWall(level, x, y, site.height, primary, secondary, (isCorner ? 16 : 1) << rotation, hasSecond ? 1 << parts.part[1].rotation : 0, key);
            if (loading && type->active && shape != LocType::WALL_L) {
                shadeCorner(level, x, y, rotation);
                if (!isCorner) shadeCorner(level, x, y, rotation + 3);
            }
            if (loading && type->occlude && !isCorner) {
                hideBehind(level, x, y, rotation);
                if (hasSecond) hideBehind(level, x, y, rotation + 1);
            }
            blockWall();
            if (type->walloff != 16 && !isCorner) SceneGraph::setWallDecoration(level, x, y, type->walloff);
            break;
        }

        case LocType::WALLDECOR_STRAIGHT_XOFFSET:
        case LocType::WALLDECOR_STRAIGHT_YOFFSET: {
            const int away = wallThickness(level, x, y);
            SceneGraph::setWallDecor(level, x, y, site.height, build(first), nullptr, 1 << rotation, 0, away * first.offsetX, away * first.offsetY, key);
            break;
        }
        case LocType::WALLDECOR_DIAGONAL_XOFFSET:
        case LocType::WALLDECOR_DIAGONAL_YOFFSET:
        case LocType::WALLDECOR_DIAGONAL_BOTH: {
            const int away = wallThickness(level, x, y) / 2;
            const Ref<Entity> primary = build(first);
            const Ref<Entity> secondary = parts.count == 2 ? build(parts.part[1]) : Ref<Entity>();
            const int facing = shape == LocType::WALLDECOR_DIAGONAL_YOFFSET ? (rotation + 2) & 3 : rotation;
            SceneGraph::setWallDecor(level, x, y, site.height, primary, secondary, 256, facing, away * first.offsetX, away * first.offsetY, key);
            break;
        }

        default:  // roofs and diagonal walls
            SceneGraph::addEntity(level, x, y, site.height, 1, 1, build(first), key);
            if (loading && level > 0 && shape >= LocType::ROOF_STRAIGHT && shape <= LocType::ROOF_FLAT && shape != LocType::ROOF_DIAGONAL_WITH_ROOFEDGE) {
                SceneGraph::occludeFlags[level][x][y] |= 4;
            }
            blockScenery();
            if (shape == LocType::WALL_DIAGONAL && type->walloff != 16) SceneGraph::setWallDecoration(level, x, y, type->walloff);
    }
}

void remove(int level, int groundLevel, int layer, int x, int y, CollisionMap& collision) {
    const int64_t key = keyAt(level, layer, x, y);
    if (key == 0) return;
    const int shape = (int)key >> 14 & 0x1F, rotation = (int)key >> 20 & 3;
    const Ref<LocType> type = LocTypeList::get(idOf(key));
    if (type->hasAreaSound()) AreaSoundManager::remove(type, level, x, y);

    const bool blocks = type->blockwalk != 0;
    Ref<Entity> entities[2];
    if (layer == MapLocs::WALL) {
        if (const Ref<Wall> wall = SceneGraph::removeWall(level, x, y)) {
            entities[0] = wall->primary;
            entities[1] = wall->secondary;
        }
        if (blocks) collision.setWall(x, y, shape, rotation, type->blockrange, false);
    } else if (layer == MapLocs::WALL_DECOR) {
        if (const Ref<WallDecor> decor = SceneGraph::removeWallDecor(level, x, y)) {
            entities[0] = decor->primary;
            entities[1] = decor->secondary;
        }
    } else if (layer == MapLocs::SCENERY) {
        if (const Ref<Scenery> scenery = SceneGraph::removeScenery(level, x, y)) entities[0] = scenery->entity;
        const bool turned = rotation % 2 != 0;
        if (blocks) collision.setScenery(x, y, turned ? type->length : type->width, turned ? type->width : type->length, type->blockrange, false);
    } else {
        if (const Ref<GroundDecor> decor = SceneGraph::removeGroundDecor(level, x, y)) entities[0] = decor->entity;
        if (type->blockwalk == 1) collision.flags[x][y] &= ~CollisionMap::GROUND_DECOR;
    }

    if (!GlRenderer::enabled || !type->castshadow) return;
    const Parts parts = partsOf(shape, rotation);
    for (int i = 0; i < parts.count; i++) {
        const Part& part = parts.part[i];
        if (Loc* const loc = dynamic_cast<Loc*>(entities[i].get())) loc->removeShadow();
        else Loc::removeStaticShadow(*type, part.shape, part.rotation, groundLevel, x, y, part.offsetX * 8, part.offsetY * 8);
    }
}

// Whether the ground there is a level higher than what is on it: a bridge
bool isBridge(int x, int y) { return hasFlag(1, x, y, 2); }

void loadOne(int level, int x, int y, int id, int shape, int rotation, bool underwater) {
    if (x <= 0 || y <= 0 || x >= MAP_SIZE - 1 || y >= MAP_SIZE - 1) return;
    const int walkLevel = isBridge(x, y) ? level - 1 : level;
    CollisionMap* const collision = underwater || walkLevel < 0 ? nullptr : PathFinder::collisionMaps[walkLevel].get();
    place(underwater ? LOADING_UNDERWATER : LOADING, level, level, x, y, id, shape, rotation, collision);
}

// Calls use(id, level, x, y, shape, rotation) for every object in a region's file.
template <typename Use>
void forEach(const Array<int8_t>& data, Use use) {
    const Ref<Buffer> in = makeRef<Buffer>(data);
    int id = -1;
    while (const int idStep = in->gVarSmart()) {
        id += idStep;
        int position = 0;
        while (const int step = in->gsmarts()) {
            position += step - 1;
            const int form = in->g1();
            use(id, position >> 12, position >> 6 & 63, position & 63, form >> 2, form & 3);
        }
    }
}

} // namespace

LocSite::LocSite(const LocType& type, int level, int x, int y, int rotation) {
    const bool turned = rotation % 2 != 0;
    width = turned ? type.length : type.width;
    length = turned ? type.width : type.length;
    fineX = x * 128 + width * 64;
    fineY = y * 128 + length * 64;
    // The four points nearest to the middle, or of its first tile when it sticks out of the map
    const bool fitsX = x + width <= MAP_SIZE, fitsY = y + length <= MAP_SIZE;
    const int west = fitsX ? x + width / 2 : x, east = fitsX ? x + (width + 1) / 2 : x + 1;
    const int south = fitsY ? y + length / 2 : y, north = fitsY ? y + (length + 1) / 2 : y + 1;
    const auto middle = [=](const Array<Array<int>>& of) { return (of[west][south] + of[east][south] + of[west][north] + of[east][north]) >> 2; };
    heights = SceneGraph::tileHeights[level];
    height = middle(heights);
    aboveGround = GlRenderer::enabled && level != 0 ? height - middle(SceneGraph::tileHeights[0]) : 0;
    if (level < 3 && level + 1 < SceneGraph::tileHeights.length()) heightsAbove = SceneGraph::tileHeights[level + 1];
}

int MapLocs::layerOf(int shape) {
    if (shape <= LocType::WALL_SQUARECORNER) return WALL;
    if (shape <= LocType::WALLDECOR_DIAGONAL_BOTH) return WALL_DECOR;
    return shape < LocType::GROUNDDECOR ? SCENERY : GROUND_DECOR;
}

void MapLocs::load(const Array<int8_t>& data, int regionX, int regionY, bool underwater) {
    forEach(data, [=](int id, int level, int x, int y, int shape, int rotation) { loadOne(level, regionX + x, regionY + y, id, shape, rotation, underwater); });
}

void MapLocs::loadChunk(const Array<int8_t>& data, const Chunk& chunk, bool underwater) {
    forEach(data, [&](int id, int level, int x, int y, int shape, int rotation) {
        if (level != chunk.level || x < chunk.x || x >= chunk.x + 8 || y < chunk.y || y >= chunk.y + 8) return;
        x &= 7;
        y &= 7;
        // Its south-west tile stays that after it is turned.
        const Ref<LocType> type = LocTypeList::get(id);
        const bool turned = rotation % 2 != 0;
        const int lastX = 8 - (turned ? type->length : type->width) - x, lastY = 8 - (turned ? type->width : type->length) - y;
        const int turnedX[] = {x, y, lastX, lastY}, turnedY[] = {y, lastX, lastY, x};
        loadOne(chunk.toLevel, chunk.toX + turnedX[chunk.rotation], chunk.toY + turnedY[chunk.rotation], id, shape, (rotation + chunk.rotation) & 3, underwater);
    });
}

void MapLocs::replace(int level, int layer, int x, int y, int id, int shape, int rotation) {
    if (x < 1 || y < 1 || x > MAP_SIZE - 2 || y > MAP_SIZE - 2) return;
    if (!SceneGraph::allLevelsAreVisible() && !hasFlag(0, x, y, 2)) {
        const int drawnLevel = hasFlag(level, x, y, 8) ? 0 : level;
        if (drawnLevel != SceneGraph::centralPlane) return;
    }
    const int groundLevel = level < 3 && isBridge(x, y) ? level + 1 : level;
    CollisionMap& collision = *PathFinder::collisionMaps[level];
    remove(level, groundLevel, layer, x, y, collision);
    if (id >= 0) place(CHANGE, level, groundLevel, x, y, id, shape, rotation, &collision);
}

void MapLocs::animate(int level, int layer, int x, int y, int shape, int rotation, int seqId) {
    if (x < 0 || y < 0 || x >= MAP_SIZE - 1 || y >= MAP_SIZE - 1) return;
    const auto restart = [&](Ref<Entity>& entity, int64_t key, const Part& part) {
        entity = makeRef<Loc>(idOf(key), part.shape, part.rotation, level, x, y, seqId, false, entity);
    };
    const Parts parts = partsOf(shape, rotation);
    if (layer == WALL) {
        if (const Ref<Wall> wall = SceneGraph::getWall(level, x, y)) {
            restart(wall->primary, wall->key, parts.part[0]);
            if (parts.count == 2) restart(wall->secondary, wall->key, parts.part[1]);
        }
    } else if (layer == WALL_DECOR) {
        if (const Ref<WallDecor> decor = SceneGraph::getWallDecor(level, x, y)) {
            restart(decor->primary, decor->key, parts.part[0]);
            if (parts.count == 2) restart(decor->secondary, decor->key, parts.part[1]);
        }
    } else if (layer == SCENERY) {
        // The original game doesn't turn a diagonal one here.
        const Part part = {parts.part[0].shape, rotation, 0, 0};
        if (const Ref<Scenery> scenery = SceneGraph::getScenery(level, x, y)) restart(scenery->entity, scenery->key, part);
    } else if (layer == GROUND_DECOR) {
        if (const Ref<GroundDecor> decor = SceneGraph::getGroundDecor(level, x, y)) restart(decor->entity, decor->key, {LocType::GROUNDDECOR, rotation, 0, 0});
    }
}

} // namespace rt4
