#include "world/MapLocs.h"

#include "client/Client.h"
#include <algorithm>

#include "audio/AreaSoundManager.h"
#include "cache/MediaFiles.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "world/Camera.h"
#include "world/CollisionMap.h"
#include "world/Loc.h"
#include "world/LocModels.h"
#include "world/NearModels.h"
#include "world/PathFinder.h"
#include "world/SceneGraph.h"
#include "world/ShadowMap.h"
#include "world/Terrain.h"
#include "world/Tile.h"

namespace rt4 {

namespace {

const int MAP_SIZE = 104;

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

bool hasFlag(Client& client, int level, int x, int y, int flag) { return (client.scene.renderFlags.at(level, x, y) & flag) != 0; }

// The corners of a tile, from the north-west one on clockwise
void shadeCorner(GroundLevel& ground, int x, int y, int corner) {
    corner &= 3;
    ground.shadow[x + (corner == 1 || corner == 2)][y + (corner == 0 || corner == 1)] = 50;
}

// A wall hides what is behind it. Its side: 0 is west, and on clockwise.
void hideBehind(GroundLevel& ground, int x, int y, int side) {
    side &= 3;
    ground.hides[x + (side == 2)][y + (side == 1)] |= side % 2 == 0 ? GroundLevel::WEST_WALL : GroundLevel::SOUTH_WALL;
}

// How thick the wall there is, in 16ths of the usual
int wallThickness(Client& client, int level, int x, int y) {
    const int64_t wall = client.scene.getKey(level, MapLocs::WALL, x, y);
    return wall == 0 ? 16 : client.locTypes.get(idOf(wall))->walloff;
}

// groundLevel: whose ground it is on. A bridge is a level lower than its ground.
// terrain: the map that is being loaded, or null
void place(Client& client, Terrain* terrain, int level, int groundLevel, int x, int y, int id, int shape, int rotation, CollisionMap* collision) {
    const bool underwater = terrain != nullptr && terrain->underwater, loading = terrain != nullptr && !underwater;
    if (loading && !client.scene.isShown(level, x, y)) return;
    client.scene.firstVisibleLevel = std::min(client.scene.firstVisibleLevel, level);
    const Ref<LocType> type = client.locTypes.get(id);
    if (client.gl.enabled && type->render) return;

    const LocSite site(client, *type, groundLevel, x, y, rotation);
    const Grid<int>* const heightsAbove = underwater ? &client.scene.surface.heights[0] : site.heightsAbove;
    const int64_t key = keyOf(*type, id, x, y, shape, rotation, underwater);
    const bool castsShadow = type->castshadow && !underwater;
    if (type->hasAreaSound(client)) client.areaSounds.add(type, rotation, level, x, y);

    const bool blocks = type->blockwalk != 0 && collision != nullptr;
    const auto blockScenery = [&] {
        if (blocks) collision->setScenery(x, y, site.width, site.length, type->blockrange, true);
    };
    const auto blockWall = [&] {
        if (blocks) collision->setWall(x, y, shape, rotation, type->blockrange, true);
    };
    const bool changes = type->anim != -1 || type->variants || type->dynamic;
    const auto build = [&](const Part& part) -> Ref<Entity> {
        if (changes) return makeRef<Loc>(client, id, part.shape, part.rotation, groundLevel, x, y, type->anim, type->allowrandomizedanimation, nullptr);
        const LocModel built = client.locModels.getStill(*type, part.shape, part.rotation, site, heightsAbove, loading, castsShadow, nullptr);
        if (client.gl.enabled && castsShadow) client.shadowMap.addObject(built.shadow, site.fineX - part.offsetX * 8, site.aboveGround, site.fineY - part.offsetY * 8);
        return built.entity;
    };
    // Not in the original: some only get their models when they are near.
    const auto kept = [&](const Ref<Entity>& entity) { return loading && client.nearModels.isOn() ? client.nearModels.withoutModel(entity) : entity; };
    if (terrain == nullptr) client.nearModels.setChanged(level, MapLocs::layerOf(shape), x, y);
    const Parts parts = partsOf(shape, rotation);
    const Part& first = parts.part[0];

    switch (shape) {
        case LocType::GROUNDDECOR:
            if (terrain != nullptr && !client.preferences.showGroundDecorations && type->interactable == 0 && type->blockwalk != 1 && !type->forcedecor) return;
            client.scene.setGroundDecor(level, x, y, site.height, kept(build(first)), key, type->clipped);
            if (type->blockwalk == 1 && collision != nullptr) collision->flags.at(x, y) |= CollisionMap::GROUND_DECOR;
            break;

        case LocType::CENTREPIECE_STRAIGHT:
        case LocType::CENTREPIECE_DIAGONAL: {
            const Ref<Entity> entity = build(first);
            if (entity != nullptr && client.scene.addScenery(level, x, y, site.height, site.width, site.length, kept(entity), key) && type->active && loading) {
                Model* const model = dynamic_cast<Model*>(entity.get());
                const int8_t shade = (int8_t)(model == nullptr ? 15 : std::min(model->bounds().radius / 4, 30));
                for (int cornerX = x; cornerX <= x + site.width; cornerX++) {
                    for (int cornerY = y; cornerY <= y + site.length; cornerY++) {
                        int8_t& at = terrain->levels[level].shadow[cornerX][cornerY];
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
            client.scene.setWall(level, x, y, site.height, kept(primary), kept(secondary), (isCorner ? NORTH_WEST : WEST) << rotation, hasSecond ? WEST << parts.part[1].rotation : 0, key);
            if (loading && type->active && shape != LocType::WALL_L) {
                shadeCorner(terrain->levels[level], x, y, rotation);
                if (!isCorner) shadeCorner(terrain->levels[level], x, y, rotation + 3);
            }
            if (loading && type->occlude && !isCorner) {
                hideBehind(terrain->levels[level], x, y, rotation);
                if (hasSecond) hideBehind(terrain->levels[level], x, y, rotation + 1);
            }
            blockWall();
            if (type->walloff != 16 && !isCorner) client.scene.moveWallDecor(level, x, y, type->walloff);
            break;
        }

        case LocType::WALLDECOR_STRAIGHT_XOFFSET:
        case LocType::WALLDECOR_STRAIGHT_YOFFSET: {
            const int away = wallThickness(client, level, x, y);
            client.scene.setWallDecor(level, x, y, site.height, kept(build(first)), nullptr, WEST << rotation, 0, away * first.offsetX, away * first.offsetY, key);
            break;
        }
        case LocType::WALLDECOR_DIAGONAL_XOFFSET:
        case LocType::WALLDECOR_DIAGONAL_YOFFSET:
        case LocType::WALLDECOR_DIAGONAL_BOTH: {
            const int away = wallThickness(client, level, x, y) / 2;
            const Ref<Entity> primary = build(first);
            const Ref<Entity> secondary = parts.count == 2 ? build(parts.part[1]) : Ref<Entity>();
            const int facing = shape == LocType::WALLDECOR_DIAGONAL_YOFFSET ? (rotation + 2) & 3 : rotation;
            client.scene.setWallDecor(level, x, y, site.height, kept(primary), kept(secondary), WallDecor::DIAGONAL, facing, away * first.offsetX, away * first.offsetY, key);
            break;
        }

        default:  // roofs and diagonal walls
            client.scene.addScenery(level, x, y, site.height, 1, 1, kept(build(first)), key);
            if (loading && level > 0 && shape >= LocType::ROOF_STRAIGHT && shape <= LocType::ROOF_FLAT && shape != LocType::ROOF_DIAGONAL_WITH_ROOFEDGE) {
                terrain->levels[level].hides[x][y] |= GroundLevel::FLOOR;
            }
            blockScenery();
            if (shape == LocType::WALL_DIAGONAL && type->walloff != 16) client.scene.moveWallDecor(level, x, y, type->walloff);
    }
}

void remove(Client& client, int level, int groundLevel, int layer, int x, int y, CollisionMap& collision) {
    const int64_t key = client.scene.getKey(level, layer, x, y);
    if (key == 0) return;
    const int shape = (int)key >> 14 & 0x1F, rotation = (int)key >> 20 & 3;
    const Ref<LocType> type = client.locTypes.get(idOf(key));
    if (type->hasAreaSound(client)) client.areaSounds.remove(type, level, x, y);

    const bool blocks = type->blockwalk != 0;
    Ref<Entity> entities[2];
    if (layer == MapLocs::WALL) {
        if (const Owned<Wall> wall = client.scene.removeWall(level, x, y)) {
            entities[0] = wall->primary;
            entities[1] = wall->secondary;
        }
        if (blocks) collision.setWall(x, y, shape, rotation, type->blockrange, false);
    } else if (layer == MapLocs::WALL_DECOR) {
        if (const Owned<WallDecor> decor = client.scene.removeWallDecor(level, x, y)) {
            entities[0] = decor->primary;
            entities[1] = decor->secondary;
        }
    } else if (layer == MapLocs::SCENERY) {
        if (const Ref<Scenery> scenery = client.scene.removeScenery(level, x, y)) entities[0] = scenery->entity;
        const bool turned = rotation % 2 != 0;
        if (blocks) collision.setScenery(x, y, turned ? type->length : type->width, turned ? type->width : type->length, type->blockrange, false);
    } else {
        if (const Owned<GroundDecor> decor = client.scene.removeGroundDecor(level, x, y)) entities[0] = decor->entity;
        if (type->blockwalk == 1) collision.flags.at(x, y) &= ~CollisionMap::GROUND_DECOR;
    }

    if (!client.gl.enabled || !type->castshadow) return;
    const Parts parts = partsOf(shape, rotation);
    for (int i = 0; i < parts.count; i++) {
        const Part& part = parts.part[i];
        if (Loc* const loc = dynamic_cast<Loc*>(entities[i].get())) loc->removeShadow(client);
        else Loc::removeStaticShadow(client, *type, part.shape, part.rotation, groundLevel, x, y, part.offsetX * 8, part.offsetY * 8);
    }
}

// Whether the ground there is a level higher than what is on it: a bridge
bool isBridge(Client& client, int x, int y) { return hasFlag(client, 1, x, y, 2); }

void loadOne(Client& client, Terrain& terrain, int level, int x, int y, int id, int shape, int rotation) {
    if (x <= 0 || y <= 0 || x >= MAP_SIZE - 1 || y >= MAP_SIZE - 1) return;
    const int walkLevel = isBridge(client, x, y) ? level - 1 : level;
    CollisionMap* const collision = terrain.underwater || walkLevel < 0 ? nullptr : client.pathFinder.collisionMaps.at(walkLevel).get();
    place(client, &terrain, level, level, x, y, id, shape, rotation, collision);
}

// Calls use(id, level, x, y, shape, rotation) for every object in a region's file.
template <typename Use>
void forEach(const Array<int8_t>& data, Use use) {
    Buffer in(data);
    int id = -1;
    while (const int idStep = in.gVarSmart()) {
        id += idStep;
        int position = 0;
        while (const int step = in.gsmarts()) {
            position += step - 1;
            const int form = in.g1();
            use(id, position >> 12, position >> 6 & 63, position & 63, form >> 2, form & 3);
        }
    }
}

} // namespace

LocSite::LocSite(Client& client, const LocType& type, int level, int x, int y, int rotation) {
    const bool turned = rotation % 2 != 0;
    width = turned ? type.length : type.width;
    length = turned ? type.width : type.length;
    fineX = x * 128 + width * 64;
    fineY = y * 128 + length * 64;
    // The four points nearest to the middle, or of its first tile when it sticks out of the map
    const bool fitsX = x + width <= MAP_SIZE, fitsY = y + length <= MAP_SIZE;
    const int west = fitsX ? x + width / 2 : x, east = fitsX ? x + (width + 1) / 2 : x + 1;
    const int south = fitsY ? y + length / 2 : y, north = fitsY ? y + (length + 1) / 2 : y + 1;
    const auto middle = [=](const Grid<int>& of) { return (of.at(west, south) + of.at(east, south) + of.at(west, north) + of.at(east, north)) >> 2; };
    heights = &client.scene.tileHeights()[level];
    height = middle(*heights);
    aboveGround = client.gl.enabled && level != 0 ? height - middle(client.scene.tileHeights()[0]) : 0;
    heightsAbove = level < 3 && level + 1 < client.scene.levels() ? &client.scene.tileHeights()[level + 1] : nullptr;
}

int MapLocs::layerOf(int shape) {
    if (shape <= LocType::WALL_SQUARECORNER) return WALL;
    if (shape <= LocType::WALLDECOR_DIAGONAL_BOTH) return WALL_DECOR;
    return shape < LocType::GROUNDDECOR ? SCENERY : GROUND_DECOR;
}

Ref<Entity> MapLocs::makeModel(Client& client, int64_t key, int groundLevel, bool isSecond) {
    const int x = (int)key & 127, y = (int)key >> 7 & 127, shape = (int)key >> 14 & 31, rotation = (int)key >> 20 & 3;
    const Parts parts = partsOf(shape, rotation);
    if (isSecond && parts.count < 2) return nullptr;
    const Part& part = parts.part[isSecond];
    const Ref<LocType> type = client.locTypes.get(idOf(key));
    const LocSite site(client, *type, groundLevel, x, y, rotation);
    return client.locModels.getStill(*type, part.shape, part.rotation, site, site.heightsAbove, true, false, nullptr).entity;
}

void MapLocs::keepSources(Client& client, int64_t key, bool isSecond) {
    const int id = idOf(key);
    client.locTypes.keepSource(id);
    const Parts parts = partsOf((int)key >> 14 & 31, (int)key >> 20 & 3);
    client.locModels.keepSources(*client.locTypes.get(id), parts.part[isSecond].shape);
}

void MapLocs::load(Client& client, Terrain& terrain, const Array<int8_t>& data, int regionX, int regionY) {
    PlaceFiles& places = client.mediaFiles.places;
    places.begin(terrain.underwater ? PlaceFiles::WATER_TYPES : PlaceFiles::TYPES, client.camera.originX + regionX, client.camera.originY + regionY);
    forEach(data, [&](int id, int level, int x, int y, int shape, int rotation) { loadOne(client, terrain, level, regionX + x, regionY + y, id, shape, rotation); });
    if (places.isActive() && (places.isRead() || places.isNew())) {  // those that were still here, too
        int last = -1;
        forEach(data, [&](int id, int, int, int, int, int) {
            if (id != last) client.locTypes.keepSource(id);
            last = id;
        });
    }
    places.end();
}

void MapLocs::loadChunk(Client& client, Terrain& terrain, const Array<int8_t>& data, const MapPart& chunk) {
    forEach(data, [&](int id, int level, int x, int y, int shape, int rotation) {
        if (!chunk.contains(level, x, y)) return;
        x &= 7;
        y &= 7;
        // Its south-west tile stays that after it is turned.
        const Ref<LocType> type = client.locTypes.get(id);
        const bool turned = rotation % 2 != 0;
        const int lastX = 8 - (turned ? type->length : type->width) - x, lastY = 8 - (turned ? type->width : type->length) - y;
        const int turnedX[] = {x, y, lastX, lastY}, turnedY[] = {y, lastX, lastY, x};
        loadOne(client, terrain, chunk.toLevel, chunk.toX + turnedX[chunk.rotation], chunk.toY + turnedY[chunk.rotation], id, shape, (rotation + chunk.rotation) & 3);
    });
}

void MapLocs::replace(Client& client, int level, int layer, int x, int y, int id, int shape, int rotation) {
    if (x < 1 || y < 1 || x > MAP_SIZE - 2 || y > MAP_SIZE - 2) return;
    if (!client.scene.allLevelsAreVisible() && !hasFlag(client, 0, x, y, 2)) {
        const int drawnLevel = hasFlag(client, level, x, y, 8) ? 0 : level;
        if (drawnLevel != client.scene.centralPlane) return;
    }
    const int groundLevel = level < 3 && isBridge(client, x, y) ? level + 1 : level;
    CollisionMap& collision = *client.pathFinder.collisionMaps.at(level);
    remove(client, level, groundLevel, layer, x, y, collision);
    if (id >= 0) place(client, nullptr, level, groundLevel, x, y, id, shape, rotation, &collision);
}

void MapLocs::animate(Client& client, int level, int layer, int x, int y, int shape, int rotation, int seqId) {
    if (x < 0 || y < 0 || x >= MAP_SIZE - 1 || y >= MAP_SIZE - 1) return;
    const int64_t key = client.scene.getKey(level, layer, x, y);
    const auto restart = [&](int shape, int rotation, bool second) {
        if (Ref<Entity>* const entity = client.scene.getEntity(level, layer, x, y, second)) *entity = makeRef<Loc>(client, idOf(key), shape, rotation, level, x, y, seqId, false, *entity);
    };
    const Parts parts = partsOf(shape, rotation);
    if (layer == WALL || layer == WALL_DECOR) {
        for (int i = 0; i < parts.count; i++) restart(parts.part[i].shape, parts.part[i].rotation, i == 1);
    } else {
        // The original game doesn't turn a diagonal one here.
        restart(layer == GROUND_DECOR ? LocType::GROUNDDECOR : parts.part[0].shape, rotation, false);
    }
}

} // namespace rt4
