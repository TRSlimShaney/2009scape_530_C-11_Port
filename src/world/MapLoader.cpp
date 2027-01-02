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
#include "cache/MediaFiles.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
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
#include "graphics/Rasteriser.h"
#include "graphics/SceneTaker.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/MapList.h"
#include "ui/MapLoadingScreen.h"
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
#include "world/NearModels.h"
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

int MapLoader::Region::tileX(Client& client) const { return x * 64 - client.camera.originX; }
int MapLoader::Region::tileY(Client& client) const { return y * 64 - client.camera.originY; }

namespace {

typedef MapLoader::Region Region;
typedef MapLoader::File File;

const int SIZE = SceneGraph::SIZE;

// How much of the loading each is on a console, for MapLoadingScreen: getting the files; then putting the objects on the map, for
// which most of what is needed is read; and the rest is light and shadow.
const double FILES = 0.15, OBJECTS = 0.7;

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

void findFiles(Client& client, Region& region) {
    const auto find = [&](const char* kind) { return client.archives.all[Archives::MAPS]->getGroupId(nameOf(kind, region.x, region.y)); };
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
        if (!isAlone || !(y == 49 || y == 149 || y == 147 || x == 50 || (x == 49 && y == 47))) findFiles(client_, region);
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
                findFiles(client_, region);
                regions.push_back(region);
            }
        }
    }
}

void MapLoader::loadLoginScreen() {
    const int zoneX = (client_.camera.view.x >> 10) + (client_.camera.originX >> 3), zoneY = (client_.camera.view.y >> 10) + (client_.camera.originY >> 3);
    regions.clear();
    forEachRegionAround(zoneX, zoneY, [&](int x, int y) {
        Region region = makeRegion(x, y);
        region.npcs.group = client_.archives.all[Archives::MAPS]->getGroupId(nameOf("n", x, y));
        if (region.npcs.group != -1) findFiles(client_, region);
        regions.push_back(region);
    });
    moveTo(0, zoneX, zoneY, 8, 8, true);
}

struct MapLoader::Hidden {
    Missing files, models;
    bool isOldGone = false;          // the map before, and the new one isn't made yet
    Text labels;                     // their group in the cache, until they are there
    std::vector<int> npcRegions;     // that had their NPCs put on the map; an NPC's index has the place in this list
};

namespace {

typedef MapLoader::Hidden Hidden;

} // namespace

MapLoader::MapLoader(Client& client) : client_(client), hidden(new Hidden()) {}
MapLoader::~MapLoader() = default;

void MapLoader::moveTo(int plane, int zoneX, int zoneY, int x, int y, bool isLoginScreen) {
    Hidden& my = *hidden;
    if (plane < 0 || plane > 3) throw BoundsError("no level " + std::to_string(plane));
    const bool isOtherKind = client_.scene.isBehindLogin != isLoginScreen;
    client_.scene.isBehindLogin = isLoginScreen;
    const bool levelsHidden = !client_.scene.allLevelsAreVisible();
    if (levelsHidden != client_.scene.levelsHidden) client_.locTypes.clear();  // some have other models then
    client_.scene.levelsHidden = levelsHidden;
    if (!isOtherKind && !my.isOldGone && client_.scene.centralZoneX == zoneX && client_.scene.centralZoneY == zoneY && (client_.scene.centralPlane == plane || client_.scene.allLevelsAreVisible())) return;
    std::vector<int32_t> squares;
    if (!client_.scene.dynamicMapRegion) for (const Region& region : regions) squares.push_back(regionId(region));
    client_.mediaFiles.places.keepSquares(squares);
    client_.scene.centralZoneX = zoneX;
    client_.scene.centralZoneY = zoneY;
    client_.scene.centralPlane = plane;
    if (client_.scene.allLevelsAreVisible()) client_.scene.centralPlane = 0;
    client_.setState(isLoginScreen ? Client::LOADING_TITLE_MAP : Client::LOADING_MAP);
    if (client_.mapLoadingScreen.isUsed()) client_.mapLoadingScreen.draw();
    else client_.fonts.drawTextOnScreen(true, LocalizedText::of(Phrase::LOADING));

    // Everything is moved along with the map's origin.
    const int newOriginX = (zoneX - 6) * 8, newOriginY = (zoneY - 6) * 8;
    const int dx = client_.camera.originX - newOriginX, dy = client_.camera.originY - newOriginY;
    client_.camera.originX = newOriginX;
    client_.camera.originY = newOriginY;
    const MapInfo* const map = client_.maps.findAt(zoneX * 8, zoneY * 8);
    my.labels = map == nullptr ? Text() : map->group + "_labels";
    labels.clear();
    if (isLoginScreen) client_.npcs.size = 0;
    for (int i = 0; i < client_.npcs.npcs.length(); i++) {
        const Ref<Npc> npc = client_.npcs.npcs.at(i);
        if (npc == nullptr) continue;
        npc->shift(dx, dy);
        if (!isLoginScreen) continue;
        const int last = (SIZE - 1) * 128;
        if (npc->xFine >= 0 && npc->xFine <= last && npc->yFine >= 0 && npc->yFine <= last) {
            client_.npcs.ids[client_.npcs.size++] = i;
        } else {
            npc->type = nullptr;
            client_.npcs.npcs.at(i) = nullptr;
        }
    }
    for (const Ref<Player>& player : client_.players.players) {
        if (player != nullptr) player->shift(dx, dy);
    }
    client_.user.plane = plane;
    client_.players.self->teleport(client_, x, y, false);
    client_.groundItems.shift(dx, dy);
    client_.locChanges.shift(dx, dy);
    if (isLoginScreen) {
        client_.camera.shift(dx, dy);
    } else {
        client_.camera.mode = Camera::FOLLOW;
    }
    client_.soundPlayer.clear();
    if (client_.miniMap.flagX != 0) {
        client_.miniMap.flagX += dx;
        client_.miniMap.flagY += dy;
    }
    if (client_.gl.enabled && isLoginScreen && (std::abs(dx) > SIZE || std::abs(dy) > SIZE)) client_.atmosphere.finishFade();
    client_.miniMapPicture.forget();
    client_.effects.clear();
}

void MapLoader::readAhead() {
    const int EDGE = 16, BEFORE = 20;  // tiles: where the server sends the next map, and how long before that it begins
    const int PART = 8192;             // bytes in each cycle: 0.4 MB a second
    PlaceFiles& places = client_.mediaFiles.places;
    if (!places.isOpen() || client_.scene.dynamicMapRegion || client_.players.self == nullptr) return;
    const int x = client_.players.self->steps[0].x, y = client_.players.self->steps[0].y;
    // The next map has the player's zone in its middle.
    const auto nextZone = [&](int at, int now) {
        if (at < EDGE + BEFORE) return now - 6 + (EDGE - 1) / 8;
        if (at >= SIZE - EDGE - BEFORE) return now - 6 + (SIZE - EDGE) / 8;
        return -1;
    };
    const int zoneX = client_.scene.centralZoneX, zoneY = client_.scene.centralZoneY;
    const int nextX = nextZone(x, zoneX), nextY = nextZone(y, zoneY);
    std::vector<int32_t> squares;
    const auto add = [&](int squareX, int squareY) { squares.push_back(squareX << 8 | squareY); };
    if (nextX != -1) forEachRegionAround(nextX, zoneY - 6 + y / 8, add);
    if (nextY != -1) forEachRegionAround(zoneX - 6 + x / 8, nextY, add);
    std::sort(squares.begin(), squares.end());
    squares.erase(std::unique(squares.begin(), squares.end()), squares.end());
    places.keepNext(squares);
    places.readAhead(PART);
}

void MapLoader::updateLevel() {
    if (!client_.scene.allLevelsAreVisible() && client_.scene.centralPlane != client_.user.plane) {
        moveTo(client_.user.plane, client_.scene.centralZoneX, client_.scene.centralZoneY, client_.players.self->steps[0].x, client_.players.self->steps[0].y);
    } else if (client_.miniMapPicture.update(client_.user.plane)) {
        client_.roofs.reset();
    }
}

// ---- Getting the files ----------------------------------------------------------------------

void MapLoader::beginTypes() {
    PlaceFiles& places = client_.mediaFiles.places;
    if (client_.scene.dynamicMapRegion) return;
    for (const Region& region : regions) {
        if (region.locs.group == -1) continue;
        if (places.isActive()) places.beginWith(PlaceFiles::TYPES, region.x * 64, region.y * 64);
        else places.begin(PlaceFiles::TYPES, region.x * 64, region.y * 64);
    }
}

void MapLoader::begin() { Hidden& my = *hidden; my.files = my.models = Missing(); my.isOldGone = false; }

int MapLoader::getPercent() {
    Hidden& my = *hidden;
    if (my.files.now > 0) return my.files.percent();
    return my.models.now > 0 ? my.models.percent() + 50 : -1;
}

namespace {

int countMissingFiles(Client& client, Hidden& my) {
    int missing = 0;
    const auto fetch = [&missing, &client](File& file, ArrayView<const int> key) {
        if (file.group == -1 || file.data != nullptr) return;
        file.data = client.archives.all[Archives::MAPS]->fetchFile(file.group, 0, key);
        if (file.data == nullptr) missing++;
    };
    for (Region& region : client.mapLoader.regions) {
        fetch(region.ground, {});
        fetch(region.locs, region.key);
        if (client.gl.enabled) {
            fetch(region.underwaterGround, {});
            fetch(region.underwaterLocs, {});
        }
        fetch(region.npcs, region.key);
    }
    if (my.labels.isMissing()) return missing;
    Js5& archive = *client.archives.all[Archives::WORLD_MAPS];
    if (archive.getGroupId(my.labels) != -1) {
        if (!archive.isGroupReady(my.labels)) return missing + 1;
        client.mapLoader.labels = MapLabel::load(my.labels, archive);
    }
    my.labels = Text();
    return missing;
}

int countMissingModels(Client& client, const Region& region, const Array<int8_t>& locs) {
    if (locs == nullptr) return 0;
    PlaceFiles& places = client.mediaFiles.places;
    if (!client.scene.dynamicMapRegion) places.begin(locs == region.underwaterLocs.data ? PlaceFiles::WATER_SQUARE : PlaceFiles::TYPES, region.x * 64, region.y * 64);
    // Any tile of a map that is put together may be used.
    const int fromX = client.scene.dynamicMapRegion ? 10 : region.tileX(client), fromY = client.scene.dynamicMapRegion ? 10 : region.tileY(client);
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
            const Ref<LocType> type = client.locTypes.get(id);
            if (shape == LocType::GROUNDDECOR && !client.preferences.showGroundDecorations && type->interactable == 0 && type->blockwalk != 1 && !type->forcedecor) continue;
            isUsed = true;
            if (!type->isReady(client)) missing++;
        }
    }
    places.end();
    return missing;
}

// Gets the files next to the map, for when the player goes there.
void prefetchAround(Client& client) {
    const int minX = (client.scene.centralZoneX - 6) / 8, maxX = (client.scene.centralZoneX + 6) / 8;
    const int minY = (client.scene.centralZoneY - 6) / 8, maxY = (client.scene.centralZoneY + 6) / 8;
    for (int x = minX - 1; x <= maxX + 1; x++) {
        for (int y = minY - 1; y <= maxY + 1; y++) {
            if (x >= minX && x <= maxX && y >= minY && y <= maxY) continue;
            client.archives.all[Archives::MAPS]->prefetchGroup(nameOf("m", x, y));
            client.archives.all[Archives::MAPS]->prefetchGroup(nameOf("l", x, y));
        }
    }
}

// ---- Making the map -------------------------------------------------------------------------

// Those that stand behind the login screen
void addNpcs(Client& client, Hidden& my, const Region& region) {
    if (region.npcs.data == nullptr) return;
    auto known = std::find(my.npcRegions.begin(), my.npcRegions.end(), regionId(region));
    if (known == my.npcRegions.end()) known = my.npcRegions.insert(known, regionId(region));
    const int slot = (int)(known - my.npcRegions.begin());
    if (slot >= 64) return;
    Buffer buffer(region.npcs.data);
    for (int i = 0; buffer.offset < region.npcs.data.length() && i < 511; i++) {
        const int index = i << 6 | slot, place = buffer.g2();
        const int x = region.tileX(client) + (place >> 7 & 63), y = region.tileY(client) + (place & 63);
        const Ref<NpcType> type = client.npcTypes.get(buffer.g2());
        if (client.npcs.npcs.at(index) != nullptr || (type->loginscreenproperties & 1) == 0 || place >> 14 != client.scene.centralPlane) continue;
        if (x < 0 || y < 0 || x + type->size >= SIZE || y + type->size >= SIZE) continue;
        const Ref<Npc> npc = makeRef<Npc>();
        client.npcs.npcs.at(index) = npc;
        client.npcs.ids[client.npcs.size++] = index;
        npc->lastSeenLoop = client.cycle;
        npc->setType(type);
        npc->turnSpeed = type->rotationspeed;
        npc->targetAngle = PathingEntity::ANGLES[type->spawndirection];
        npc->currentAngle = npc->turnSpeed == 0 ? 0 : npc->targetAngle;
        npc->teleport(client, x, y, true);
    }
}

void makeMap(Client& client, Hidden& my) {
    Caches::clear(client);
    bool hasUnderwater = false;
    if (client.gl.enabled && client.preferences.highWaterDetail) {
        for (const Region& region : client.mapLoader.regions) hasUnderwater |= region.underwaterLocs.data != nullptr || region.underwaterGround.data != nullptr;
    }
    client.scene.init(client.gl.enabled ? client.preferences.viewTiles() : client.preferences.sdViewTiles(), hasUnderwater);
    for (int level = 0; level < 4; level++) {
        client.pathFinder.collisionMaps.at(level)->clear();
        for (int x = 0; x < SIZE; x++) {
            for (int y = 0; y < SIZE; y++) client.scene.renderFlags.at(level, x, y) = 0;
        }
    }
    client.areaSounds.clear(false);
    if (client.gl.enabled) {
        client.shadowMap.clear();
        client.lights.clear();
        client.atmosphere.clearEnvironments();
    }
    ClientProt::ping(client, true);
    {
        Terrain terrain(client, false);
        client.mapLoader.readGround(terrain);
        ClientProt::ping(client, true);
        if (client.gl.enabled) client.atmosphere.setLightPosition(client.players.self->steps[0].x >> 3, client.players.self->steps[0].y >> 3);
        client.mapLoader.readLocs(terrain);
        if (!client.scene.dynamicMapRegion) {
            for (const Region& region : client.mapLoader.regions) addNpcs(client, my, region);
        }
        Caches::clear(client);
        ClientProt::ping(client, true);
        terrain.build();
    }
    if (client.gl.enabled) client.lights.build();
    ClientProt::ping(client, true);
    client.scene.setBaseLevel(client.scene.allLevelsAreVisible() ? 0 : client.scene.firstVisibleLevel);
    if (hasUnderwater) {
        client.scene.setUnderwater(true);
        Terrain terrain(client, true);
        client.mapLoader.readGround(terrain);
        ClientProt::ping(client, true);
        client.mapLoader.readLocs(terrain);
        Caches::clear(client);
        ClientProt::ping(client, true);
        terrain.build();
        ClientProt::ping(client, true);
        client.scene.setUnderwater(false);
    }
    if (client.gl.enabled) client.shadowMap.setGround(client.scene.tileHeights()[0]);
    for (int x = 0; x < SIZE; x++) {
        for (int y = 0; y < SIZE; y++) client.groundItems.show(x, y);
    }
    client.roofs.reset();
    client.locChanges.redo();
    client.mapLoadingScreen.progress(1);
    Caches::clear(client);  // so that no model is still to be changed
    if (!client.gl.enabled) client.scene.packModels();
}

} // namespace

void MapLoader::update() {
    Hidden& my = *hidden;
    ClientProt::ping(client_, false);
    my.files.set(countMissingFiles(client_, my));
    client_.mapLoadingScreen.progress(FILES * my.files.percent() / 100);
    if (my.files.now > 0) return;
    if (ConsoleProfile::isOn() && !my.isOldGone) {  // not in the original, where the old map is there until the new one is made: what that is made from needs the room
        my.isOldGone = true;
        client_.scene.clear();
        client_.nearModels.clear();
        Caches::clear(client_);
        if (client_.rasteriser.taker != nullptr) client_.rasteriser.taker->forget();
    }
    int models = 0;
    for (const Region& region : regions) {
        models += countMissingModels(client_, region, region.locs.data);
        if (client_.gl.enabled) models += countMissingModels(client_, region, region.underwaterLocs.data);
    }
    my.models.set(models);
    client_.mapLoadingScreen.progress(FILES * (50 + my.models.percent()) / 100);
    if (models > 0) return;
    if (client_.mapLoadingScreen.isUsed()) client_.mapLoadingScreen.progress(FILES);
    else if (my.files.waited || my.models.waited) client_.fonts.drawTextOnScreen(true, LocalizedText::of(Phrase::LOADING) + "<br>(100%)");
    makeMap(client_, my);
    my.isOldGone = false;
    if (client_.mainWindow != nullptr && client_.protocol.socket != nullptr && client_.state == Client::LOADING_MAP) {
        client_.protocol.outboundBuffer.p1isaac(20);
        client_.protocol.outboundBuffer.p4(1057001181);
    }
    if (!client_.scene.dynamicMapRegion) prefetchAround(client_);
    if (client_.state == Client::LOADING_TITLE_MAP) {
        client_.setState(Client::TITLE);
    } else {
        client_.mapLoadingScreen.end();
        client_.setState(Client::PLAYING);
        if (client_.protocol.socket != nullptr) client_.protocol.outboundBuffer.p1isaac(110);
    }
    client_.worldMap.comeBack();
    client_.resetTimer();
}

namespace {

// Calls use(part, data) for each zone of a map that is put together, with the region's file; it is null
// if there is nothing.
template <typename Use>
void forEachPart(Client& client, const Terrain& terrain, File Region::* file, Use use) {
    for (int level = 0; level < (int)terrain.levels.size(); level++) {
        for (int x = 0; x < 13; x++) {
            for (int y = 0; y < 13; y++) {
                const int from = client.mapLoader.parts[level][x][y];
                const int fromLevel = from >> 24 & 3, fromX = from >> 14 & 1023, fromY = from >> 3 & 2047;
                Array<int8_t> data;
                if (from != -1 && (!terrain.underwater || fromLevel == 0)) {
                    for (const Region& region : client.mapLoader.regions) {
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
    if (client_.scene.dynamicMapRegion) {
        forEachPart(client_, terrain, file, [&](const MapPart& part, const Array<int8_t>& data) {
            if (data != nullptr) terrain.readChunk(data, part);
            else terrain.setEmpty(part.toLevel, part.toX, part.toY, 8);
        });
        return;
    }
    for (const Region& region : regions) {
        if ((region.*file).data != nullptr) terrain.read((region.*file).data, region.tileX(client_), region.tileY(client_));
    }
    if (client_.scene.centralZoneY >= 800) return;
    for (const Region& region : regions) {
        if ((region.*file).data != nullptr) continue;
        for (int level = 0; level < (int)terrain.levels.size(); level++) terrain.setEmpty(level, region.tileX(client_), region.tileY(client_), 64);
    }
}

void MapLoader::readLocs(Terrain& terrain) {
    File Region::* const file = terrain.underwater ? &Region::underwaterLocs : &Region::locs;
    if (client_.scene.dynamicMapRegion) {
        forEachPart(client_, terrain, file, [&](const MapPart& part, const Array<int8_t>& data) {
            if (data != nullptr) MapLocs::loadChunk(client_, terrain, data, part);
        });
        return;
    }
    PlaceFiles& places = client_.mediaFiles.places;
    int number = 0;
    const auto progress = [&](double ofRegion) { client_.mapLoadingScreen.progress(FILES + OBJECTS * (number + ofRegion) / (double)regions.size()); };
    const struct Restore {
        PlaceFiles& places;
        ~Restore() { places.onPart = nullptr; }
    } restore = {places};
    if (client_.mapLoadingScreen.isUsed()) places.onPart = [&](int done, int length) { progress(0.8 * done / length); };
    for (const Region& region : regions) {
        if ((region.*file).data != nullptr) MapLocs::load(client_, terrain, (region.*file).data, region.tileX(client_), region.tileY(client_));
        progress(1);
        number++;
    }
}

} // namespace rt4
