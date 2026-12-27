#include "world/MapLoader.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include "audio/AreaSoundManager.h"
#include "audio/SoundPlayer.h"
#include "cache/Js5.h"
#include "client/Archives.h"
#include "client/Caches.h"
#include "client/GameShell.h"
#include "client/Client.h"
#include "config/GlobalConfig.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "graphics/Atmosphere.h"
#include "graphics/Fonts.h"
#include "graphics/GlRenderer.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/MapList.h"
#include "ui/MiniMap.h"
#include "ui/MiniMapPicture.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"
#include "world/CollisionMap.h"
#include "world/Effects.h"
#include "world/GroundItems.h"
#include "world/Lights.h"
#include "world/LocChanges.h"
#include "world/MapLocs.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/Roofs.h"
#include "world/SceneGraph.h"
#include "world/ShadowMap.h"
#include "world/Terrain.h"
#include "world/User.h"

namespace rt4 {

int MapLoader::Region::tileX() const { return x * 64 - theClient().camera.originX; }
int MapLoader::Region::tileY() const { return y * 64 - theClient().camera.originY; }

namespace {

typedef MapLoader::Region Region;
typedef MapLoader::File File;

const int SIZE = SceneGraph::SIZE;

// How much is missing, now and at most. The files come first, then the models.
struct Missing {
    int now = 0, most = 1;
    bool waited = false;

    void set(int count) {
        now = count;
        waited |= count > 0;
        most = std::max(most, count);
    }
    int percent() const { return (most - now) * 50 / most; }
};

int regionId(const Region& region) { return region.x << 8 | region.y; }

Text nameOf(const char* kind, int x, int y) { return kind + Text::number(x) + "_" + Text::number(y); }

Region makeRegion(int x, int y) {
    Region region;
    region.x = x;
    region.y = y;
    return region;
}

void findFiles(Region& region) {
    const auto find = [&](const char* kind) { return theClient().archives.all[Archives::MAPS]->getGroupId(nameOf(kind, region.x, region.y)); };
    region.ground.group = find("m");
    region.locs.group = find("l");
    region.underwaterGround.group = find("um");
    region.underwaterLocs.group = find("ul");
}

template <typename Use>
void forEachRegionAround(int zoneX, int zoneY, Use use) {
    for (int x = (zoneX - 6) / 8; x <= (zoneX + 6) / 8; x++) {
        for (int y = (zoneY - 6) / 8; y <= (zoneY + 6) / 8; y++) use(x, y);
    }
}

} // namespace

// ---- What to load ---------------------------------------------------------------------------

void MapLoader::useRegionsAround(int zoneX, int zoneY, ArrayView<const Key> keys) {
    regions.clear();
    // Nothing may be seen of what is around the tutorial's islands.
    const int middleX = zoneX / 8, middleY = zoneY / 8;
    const bool isAlone = ((middleX == 48 || middleX == 49) && middleY == 48) || (middleX == 48 && middleY == 148);
    forEachRegionAround(zoneX, zoneY, [&](int x, int y) {
        Region region = makeRegion(x, y);
        region.key = keys.at((int)regions.size());
        if (!isAlone || !(y == 49 || y == 149 || y == 147 || x == 50 || (x == 49 && y == 47))) findFiles(region);
        regions.push_back(region);
    });
}

void MapLoader::useRegionsOfParts(ArrayView<const Key> keys) {
    regions.clear();
    for (const auto& level : parts) {
        for (const auto& column : level) {
            for (const int part : column) {
                if (part == -1) continue;
                Region region = makeRegion((part >> 14 & 1023) / 8, (part >> 3 & 2047) / 8);
                const auto isSame = [&](const Region& other) { return regionId(other) == regionId(region); };
                if (std::any_of(regions.begin(), regions.end(), isSame)) continue;
                region.key = keys.at((int)regions.size());
                findFiles(region);
                regions.push_back(region);
            }
        }
    }
}

void MapLoader::loadLoginScreen() {
    const int zoneX = (theClient().camera.view.x >> 10) + (theClient().camera.originX >> 3), zoneY = (theClient().camera.view.y >> 10) + (theClient().camera.originY >> 3);
    regions.clear();
    forEachRegionAround(zoneX, zoneY, [&](int x, int y) {
        Region region = makeRegion(x, y);
        region.npcs.group = theClient().archives.all[Archives::MAPS]->getGroupId(nameOf("n", x, y));
        if (region.npcs.group != -1) findFiles(region);
        regions.push_back(region);
    });
    moveTo(0, zoneX, zoneY, 8, 8, true);
}

struct MapLoader::Hidden {
    Missing files, models;
    Text labels;                     // their group in the cache, until they are there
    std::vector<int> npcRegions;     // that had their NPCs put on the map; an NPC's index has the place in this list
};

namespace {

typedef MapLoader::Hidden Hidden;

} // namespace

MapLoader::MapLoader() : hidden(new Hidden()) {}
MapLoader::~MapLoader() = default;

void MapLoader::moveTo(int plane, int zoneX, int zoneY, int x, int y, bool isLoginScreen) {
    Hidden& my = *hidden;
    if (plane < 0 || plane > 3) throw BoundsError("no level " + std::to_string(plane));
    if (theClient().scene.centralZoneX == zoneX && theClient().scene.centralZoneY == zoneY && (theClient().scene.centralPlane == plane || theClient().scene.allLevelsAreVisible())) return;
    theClient().scene.centralZoneX = zoneX;
    theClient().scene.centralZoneY = zoneY;
    theClient().scene.centralPlane = plane;
    if (theClient().scene.allLevelsAreVisible()) theClient().scene.centralPlane = 0;
    theClient().setState(isLoginScreen ? Client::LOADING_TITLE_MAP : Client::LOADING_MAP);
    theClient().fonts.drawTextOnScreen(true, LocalizedText::of(Phrase::LOADING));

    // Everything is moved along with the map's origin.
    const int newOriginX = (zoneX - 6) * 8, newOriginY = (zoneY - 6) * 8;
    const int dx = theClient().camera.originX - newOriginX, dy = theClient().camera.originY - newOriginY;
    theClient().camera.originX = newOriginX;
    theClient().camera.originY = newOriginY;
    const MapInfo* const map = theClient().maps.findAt(zoneX * 8, zoneY * 8);
    my.labels = map == nullptr ? Text() : map->group + "_labels";
    labels.clear();
    if (isLoginScreen) theClient().npcs.size = 0;
    for (int i = 0; i < theClient().npcs.npcs.length(); i++) {
        const Ref<Npc> npc = theClient().npcs.npcs.at(i);
        if (npc == nullptr) continue;
        npc->shift(dx, dy);
        if (!isLoginScreen) continue;
        const int last = (SIZE - 1) * 128;
        if (npc->xFine >= 0 && npc->xFine <= last && npc->yFine >= 0 && npc->yFine <= last) {
            theClient().npcs.ids[theClient().npcs.size++] = i;
        } else {
            npc->type = nullptr;
            theClient().npcs.npcs.at(i) = nullptr;
        }
    }
    for (const Ref<Player>& player : theClient().players.players) {
        if (player != nullptr) player->shift(dx, dy);
    }
    theClient().user.plane = plane;
    theClient().players.self->teleport(x, y, false);
    theClient().groundItems.shift(dx, dy);
    theClient().locChanges.shift(dx, dy);
    if (isLoginScreen) {
        theClient().camera.shift(dx, dy);
    } else {
        theClient().camera.mode = Camera::FOLLOW;
    }
    theClient().soundPlayer.clear();
    if (theClient().miniMap.flagX != 0) {
        theClient().miniMap.flagX += dx;
        theClient().miniMap.flagY += dy;
    }
    if (theClient().gl.enabled && isLoginScreen && (std::abs(dx) > SIZE || std::abs(dy) > SIZE)) theClient().atmosphere.finishFade();
    theClient().miniMapPicture.forget();
    theClient().effects.clear();
}

void MapLoader::updateLevel() {
    if (!theClient().scene.allLevelsAreVisible() && theClient().scene.centralPlane != theClient().user.plane) {
        moveTo(theClient().user.plane, theClient().scene.centralZoneX, theClient().scene.centralZoneY, theClient().players.self->steps[0].x, theClient().players.self->steps[0].y);
    } else if (theClient().miniMapPicture.update(theClient().user.plane)) {
        theClient().roofs.reset();
    }
}

// ---- Getting the files ----------------------------------------------------------------------

void MapLoader::begin() { Hidden& my = *hidden; my.files = my.models = Missing(); }

int MapLoader::getPercent() {
    Hidden& my = *hidden;
    if (my.files.now > 0) return my.files.percent();
    return my.models.now > 0 ? my.models.percent() + 50 : -1;
}

namespace {

int countMissingFiles(Hidden& my) {
    int missing = 0;
    const auto fetch = [&missing](File& file, ArrayView<const int> key) {
        if (file.group == -1 || file.data != nullptr) return;
        file.data = theClient().archives.all[Archives::MAPS]->fetchFile(file.group, 0, key);
        if (file.data == nullptr) missing++;
    };
    for (Region& region : theClient().mapLoader.regions) {
        fetch(region.ground, {});
        fetch(region.locs, region.key);
        if (theClient().gl.enabled) {
            fetch(region.underwaterGround, {});
            fetch(region.underwaterLocs, {});
        }
        fetch(region.npcs, region.key);
    }
    if (my.labels.isMissing()) return missing;
    Js5& archive = *theClient().archives.all[Archives::WORLD_MAPS];
    if (archive.getGroupId(my.labels) != -1) {
        if (!archive.isGroupReady(my.labels)) return missing + 1;
        theClient().mapLoader.labels = MapLabel::load(my.labels, archive);
    }
    my.labels = Text();
    return missing;
}

int countMissingModels(const Region& region, const Array<int8_t>& locs) {
    if (locs == nullptr) return 0;
    // Any tile of a map that is put together may be used.
    const int fromX = theClient().scene.dynamicMapRegion ? 10 : region.tileX(), fromY = theClient().scene.dynamicMapRegion ? 10 : region.tileY();
    int missing = 0, id = -1;
    Buffer buffer(locs);
    while (const int idStep = buffer.gVarSmart()) {
        id += idStep;
        int place = 0;
        bool isUsed = false;
        while (const int step = buffer.gsmarts()) {
            const int shape = buffer.g1() >> 2;
            if (isUsed) continue;
            place += step - 1;
            const int x = fromX + (place >> 6 & 63), y = fromY + (place & 63);
            if (x <= 0 || y <= 0 || x >= SIZE - 1 || y >= SIZE - 1) continue;
            const Ref<LocType> type = theClient().locTypes.get(id);
            if (shape == LocType::GROUNDDECOR && !theClient().preferences.showGroundDecorations && type->interactable == 0 && type->blockwalk != 1 && !type->forcedecor) continue;
            isUsed = true;
            if (!type->isReady()) missing++;
        }
    }
    return missing;
}

// Gets the files next to the map, for when the player goes there.
void prefetchAround() {
    const int minX = (theClient().scene.centralZoneX - 6) / 8, maxX = (theClient().scene.centralZoneX + 6) / 8;
    const int minY = (theClient().scene.centralZoneY - 6) / 8, maxY = (theClient().scene.centralZoneY + 6) / 8;
    for (int x = minX - 1; x <= maxX + 1; x++) {
        for (int y = minY - 1; y <= maxY + 1; y++) {
            if (x >= minX && x <= maxX && y >= minY && y <= maxY) continue;
            theClient().archives.all[Archives::MAPS]->prefetchGroup(nameOf("m", x, y));
            theClient().archives.all[Archives::MAPS]->prefetchGroup(nameOf("l", x, y));
        }
    }
}

// ---- Making the map -------------------------------------------------------------------------

// Those that stand behind the login screen
void addNpcs(Hidden& my, const Region& region) {
    if (region.npcs.data == nullptr) return;
    auto known = std::find(my.npcRegions.begin(), my.npcRegions.end(), regionId(region));
    if (known == my.npcRegions.end()) known = my.npcRegions.insert(known, regionId(region));
    const int slot = (int)(known - my.npcRegions.begin());
    if (slot >= 64) return;
    Buffer buffer(region.npcs.data);
    for (int i = 0; buffer.offset < region.npcs.data.length() && i < 511; i++) {
        const int index = i << 6 | slot, place = buffer.g2();
        const int x = region.tileX() + (place >> 7 & 63), y = region.tileY() + (place & 63);
        const Ref<NpcType> type = theClient().npcTypes.get(buffer.g2());
        if (theClient().npcs.npcs.at(index) != nullptr || (type->loginscreenproperties & 1) == 0 || place >> 14 != theClient().scene.centralPlane) continue;
        if (x < 0 || y < 0 || x + type->size >= SIZE || y + type->size >= SIZE) continue;
        const Ref<Npc> npc = makeRef<Npc>();
        theClient().npcs.npcs.at(index) = npc;
        theClient().npcs.ids[theClient().npcs.size++] = index;
        npc->lastSeenLoop = theClient().cycle;
        npc->setType(type);
        npc->turnSpeed = type->rotationspeed;
        npc->targetAngle = PathingEntity::ANGLES[type->spawndirection];
        npc->currentAngle = npc->turnSpeed == 0 ? 0 : npc->targetAngle;
        npc->teleport(x, y, true);
    }
}

void makeMap(Hidden& my) {
    Caches::clear();
    bool hasUnderwater = false;
    if (theClient().gl.enabled && theClient().preferences.highWaterDetail) {
        for (const Region& region : theClient().mapLoader.regions) hasUnderwater |= region.underwaterLocs.data != nullptr || region.underwaterGround.data != nullptr;
    }
    theClient().scene.init(theClient().gl.enabled ? GlobalConfig::TILE_DISTANCE : 25, hasUnderwater);
    for (int level = 0; level < 4; level++) {
        theClient().pathFinder.collisionMaps.at(level)->clear();
        for (int x = 0; x < SIZE; x++) {
            for (int y = 0; y < SIZE; y++) theClient().scene.renderFlags.at(level, x, y) = 0;
        }
    }
    theClient().areaSounds.clear(false);
    if (theClient().gl.enabled) {
        theClient().shadowMap.clear();
        theClient().lights.clear();
        theClient().atmosphere.clearEnvironments();
    }
    ClientProt::ping(true);
    {
        Terrain terrain(false);
        theClient().mapLoader.readGround(terrain);
        ClientProt::ping(true);
        if (theClient().gl.enabled) theClient().atmosphere.setLightPosition(theClient().players.self->steps[0].x >> 3, theClient().players.self->steps[0].y >> 3);
        theClient().mapLoader.readLocs(terrain);
        if (!theClient().scene.dynamicMapRegion) {
            for (const Region& region : theClient().mapLoader.regions) addNpcs(my, region);
        }
        Caches::clear();
        ClientProt::ping(true);
        terrain.build();
    }
    if (theClient().gl.enabled) theClient().lights.build();
    ClientProt::ping(true);
    theClient().scene.setBaseLevel(theClient().scene.allLevelsAreVisible() ? 0 : theClient().scene.firstVisibleLevel);
    if (hasUnderwater) {
        theClient().scene.setUnderwater(true);
        Terrain terrain(true);
        theClient().mapLoader.readGround(terrain);
        ClientProt::ping(true);
        theClient().mapLoader.readLocs(terrain);
        Caches::clear();
        ClientProt::ping(true);
        terrain.build();
        ClientProt::ping(true);
        theClient().scene.setUnderwater(false);
    }
    if (theClient().gl.enabled) theClient().shadowMap.setGround(theClient().scene.tileHeights()[0]);
    for (int x = 0; x < SIZE; x++) {
        for (int y = 0; y < SIZE; y++) theClient().groundItems.show(x, y);
    }
    theClient().roofs.reset();
    theClient().locChanges.redo();
    Caches::clear();
}

} // namespace

void MapLoader::update() {
    Hidden& my = *hidden;
    ClientProt::ping(false);
    my.files.set(countMissingFiles(my));
    if (my.files.now > 0) return;
    int models = 0;
    for (const Region& region : regions) {
        models += countMissingModels(region, region.locs.data);
        if (theClient().gl.enabled) models += countMissingModels(region, region.underwaterLocs.data);
    }
    my.models.set(models);
    if (models > 0) return;
    if (my.files.waited || my.models.waited) theClient().fonts.drawTextOnScreen(true, LocalizedText::of(Phrase::LOADING) + "<br>(100%)");
    makeMap(my);
    if (theClient().mainWindow != nullptr && theClient().protocol.socket != nullptr && theClient().state == Client::LOADING_MAP) {
        theClient().protocol.outboundBuffer.p1isaac(20);
        theClient().protocol.outboundBuffer.p4(1057001181);
    }
    if (!theClient().scene.dynamicMapRegion) prefetchAround();
    if (theClient().state == Client::LOADING_TITLE_MAP) {
        theClient().setState(Client::TITLE);
    } else {
        theClient().setState(Client::PLAYING);
        if (theClient().protocol.socket != nullptr) theClient().protocol.outboundBuffer.p1isaac(110);
    }
    theClient().worldMap.comeBack();
    theClient().resetTimer();
}

namespace {

// Calls use(part, data) for each zone of a map that is put together, with the region's file; it is null
// if there is nothing.
template <typename Use>
void forEachPart(const Terrain& terrain, File Region::* file, Use use) {
    for (int level = 0; level < (int)terrain.levels.size(); level++) {
        for (int x = 0; x < 13; x++) {
            for (int y = 0; y < 13; y++) {
                const int from = theClient().mapLoader.parts[level][x][y];
                const int fromLevel = from >> 24 & 3, fromX = from >> 14 & 1023, fromY = from >> 3 & 2047;
                Array<int8_t> data;
                if (from != -1 && (!terrain.underwater || fromLevel == 0)) {
                    for (const Region& region : theClient().mapLoader.regions) {
                        if (region.x == fromX / 8 && region.y == fromY / 8) data = (region.*file).data;
                    }
                }
                use(MapPart{fromLevel, (fromX & 7) * 8, (fromY & 7) * 8, from >> 1 & 3, level, x * 8, y * 8}, data);
            }
        }
    }
}

} // namespace

void MapLoader::readGround(Terrain& terrain) {
    File Region::* const file = terrain.underwater ? &Region::underwaterGround : &Region::ground;
    if (theClient().scene.dynamicMapRegion) {
        forEachPart(terrain, file, [&](const MapPart& part, const Array<int8_t>& data) {
            if (data != nullptr) terrain.readChunk(data, part);
            else terrain.setEmpty(part.toLevel, part.toX, part.toY, 8);
        });
        return;
    }
    for (const Region& region : regions) {
        if ((region.*file).data != nullptr) terrain.read((region.*file).data, region.tileX(), region.tileY());
    }
    if (theClient().scene.centralZoneY >= 800) return;
    for (const Region& region : regions) {
        if ((region.*file).data != nullptr) continue;
        for (int level = 0; level < (int)terrain.levels.size(); level++) terrain.setEmpty(level, region.tileX(), region.tileY(), 64);
    }
}

void MapLoader::readLocs(Terrain& terrain) {
    File Region::* const file = terrain.underwater ? &Region::underwaterLocs : &Region::locs;
    if (theClient().scene.dynamicMapRegion) {
        forEachPart(terrain, file, [&](const MapPart& part, const Array<int8_t>& data) {
            if (data != nullptr) MapLocs::loadChunk(terrain, data, part);
        });
        return;
    }
    for (const Region& region : regions) {
        if ((region.*file).data != nullptr) MapLocs::load(terrain, (region.*file).data, region.tileX(), region.tileY());
    }
}

} // namespace rt4
