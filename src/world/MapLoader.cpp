#include "world/MapLoader.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include "audio/AreaSoundManager.h"
#include "audio/SoundPlayer.h"
#include "cache/Js5.h"
#include "client/GameShell.h"
#include "client/client.h"
#include "config/GlobalConfig.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/MapElementList.h"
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
#include "ui/Map.h"
#include "ui/MapList.h"
#include "ui/MiniMap.h"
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

namespace rt4 {

std::vector<MapLoader::Region> MapLoader::regions;
int MapLoader::parts[4][13][13];
Ref<MapElementList> MapLoader::labels;

int MapLoader::Region::tileX() const { return x * 64 - Camera::originX; }
int MapLoader::Region::tileY() const { return y * 64 - Camera::originY; }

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
} s_files, s_models;

Ref<Map> s_worldMap;               // with this place
std::vector<int> s_npcRegions;     // that had their NPCs put on the map; an NPC's index has the place in this list

int regionId(const Region& region) { return region.x << 8 | region.y; }

Text nameOf(const char* kind, int x, int y) { return kind + Text::number(x) + "_" + Text::number(y); }

Region makeRegion(int x, int y) {
    Region region;
    region.x = x;
    region.y = y;
    return region;
}

void findFiles(Region& region) {
    const auto find = [&](const char* kind) { return client::js5Archive5->getGroupId(nameOf(kind, region.x, region.y)); };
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

void MapLoader::useRegionsAround(int zoneX, int zoneY, const Array<Array<int>>& keys) {
    regions.clear();
    // Nothing may be seen of what is around the tutorial's islands.
    const int middleX = zoneX / 8, middleY = zoneY / 8;
    const bool isAlone = ((middleX == 48 || middleX == 49) && middleY == 48) || (middleX == 48 && middleY == 148);
    forEachRegionAround(zoneX, zoneY, [&](int x, int y) {
        Region region = makeRegion(x, y);
        region.key = keys[(int)regions.size()];
        if (!isAlone || !(y == 49 || y == 149 || y == 147 || x == 50 || (x == 49 && y == 47))) findFiles(region);
        regions.push_back(region);
    });
}

void MapLoader::useRegionsOfParts(const Array<Array<int>>& keys) {
    regions.clear();
    for (const auto& level : parts) {
        for (const auto& column : level) {
            for (const int part : column) {
                if (part == -1) continue;
                Region region = makeRegion((part >> 14 & 1023) / 8, (part >> 3 & 2047) / 8);
                const auto isSame = [&](const Region& other) { return regionId(other) == regionId(region); };
                if (std::any_of(regions.begin(), regions.end(), isSame)) continue;
                region.key = keys[(int)regions.size()];
                findFiles(region);
                regions.push_back(region);
            }
        }
    }
}

void MapLoader::loadLoginScreen() {
    const int zoneX = (Camera::renderX >> 10) + (Camera::originX >> 3), zoneY = (Camera::renderY >> 10) + (Camera::originY >> 3);
    regions.clear();
    forEachRegionAround(zoneX, zoneY, [&](int x, int y) {
        Region region = makeRegion(x, y);
        region.key = Array<int>(4);
        region.npcs.group = client::js5Archive5->getGroupId(nameOf("n", x, y));
        if (region.npcs.group != -1) findFiles(region);
        regions.push_back(region);
    });
    moveTo(0, zoneX, zoneY, 8, 8, true);
}

void MapLoader::moveTo(int plane, int zoneX, int zoneY, int x, int y, bool isLoginScreen) {
    if (SceneGraph::centralZoneX == zoneX && SceneGraph::centralZoneY == zoneY && (SceneGraph::centralPlane == plane || SceneGraph::allLevelsAreVisible())) return;
    SceneGraph::centralZoneX = zoneX;
    SceneGraph::centralZoneY = zoneY;
    SceneGraph::centralPlane = plane;
    if (SceneGraph::allLevelsAreVisible()) SceneGraph::centralPlane = 0;
    client::setGameState(isLoginScreen ? 28 : 25);
    Fonts::drawTextOnScreen(true, LocalizedText::LOADING);

    // Everything is moved along with the map's origin.
    const int newOriginX = (zoneX - 6) * 8, newOriginY = (zoneY - 6) * 8;
    const int dx = Camera::originX - newOriginX, dy = Camera::originY - newOriginY;
    Camera::originX = newOriginX;
    Camera::originY = newOriginY;
    s_worldMap = MapList::getContainingSource(zoneX * 8, zoneY * 8);
    labels = nullptr;
    if (isLoginScreen) NpcList::size = 0;
    for (int i = 0; i < NpcList::npcs.length(); i++) {
        const Ref<Npc> npc = NpcList::npcs[i];
        if (npc == nullptr) continue;
        npc->shift(dx, dy);
        if (!isLoginScreen) continue;
        const int last = (SIZE - 1) * 128;
        if (npc->xFine >= 0 && npc->xFine <= last && npc->yFine >= 0 && npc->yFine <= last) {
            NpcList::ids[NpcList::size++] = i;
        } else {
            npc->type = nullptr;
            NpcList::npcs[i] = nullptr;
        }
    }
    for (const Ref<Player>& player : PlayerList::players) {
        if (player != nullptr) player->shift(dx, dy);
    }
    Player::plane = plane;
    PlayerList::self->teleport(x, y, false);
    GroundItems::shift(dx, dy);
    LocChanges::shift(dx, dy);
    if (isLoginScreen) {
        Camera::renderX += dx * 128;
        Camera::renderY += dy * 128;
        Camera::lockedTargetX += dx;
        Camera::lockedTargetY += dy;
        Camera::lockedLookAtX += dx;
        Camera::lockedLookAtY += dy;
    } else {
        Camera::cameraType = 1;
    }
    SoundPlayer::clear();
    if (MiniMap::flagX != 0) {
        MiniMap::flagX += dx;
        MiniMap::flagY += dy;
    }
    if (GlRenderer::enabled && isLoginScreen && (std::abs(dx) > SIZE || std::abs(dy) > SIZE)) Atmosphere::finishFade();
    MiniMap::renderedLevel = -1;
    Effects::clear();
}

void MapLoader::updateLevel() {
    if (!SceneGraph::allLevelsAreVisible() && SceneGraph::centralPlane != Player::plane) {
        moveTo(Player::plane, SceneGraph::centralZoneX, SceneGraph::centralZoneY, PlayerList::self->steps[0].x, PlayerList::self->steps[0].y);
    } else if (Player::plane != MiniMap::renderedLevel && MiniMap::renderMap(Player::plane)) {
        MiniMap::renderedLevel = Player::plane;
        Roofs::reset();
    }
}

// ---- Getting the files ----------------------------------------------------------------------

void MapLoader::begin() { s_files = s_models = Missing(); }

int MapLoader::getPercent() {
    if (s_files.now > 0) return s_files.percent();
    return s_models.now > 0 ? s_models.percent() + 50 : -1;
}

namespace {

int countMissingFiles() {
    int missing = 0;
    const auto fetch = [&missing](File& file, const Array<int>& key) {
        if (file.group == -1 || file.data != nullptr) return;
        file.data = key == nullptr ? client::js5Archive5->fetchFile(file.group, 0) : client::js5Archive5->fetchFile(file.group, key, 0);
        if (file.data == nullptr) missing++;
    };
    for (Region& region : MapLoader::regions) {
        fetch(region.ground, nullptr);
        fetch(region.locs, region.key);
        if (GlRenderer::enabled) {
            fetch(region.underwaterGround, nullptr);
            fetch(region.underwaterLocs, nullptr);
        }
        fetch(region.npcs, region.key);
    }
    if (MapLoader::labels != nullptr) return missing;
    const Text name = s_worldMap == nullptr ? Text() : s_worldMap->group + "_labels";
    if (s_worldMap == nullptr || !client::js5Archive23->isGroupNameValid(name)) MapLoader::labels = makeRef<MapElementList>(0);
    else if (client::js5Archive23->isGroupReady(name)) MapLoader::labels = MapElementList::create(name, client::js5Archive23);
    else missing++;
    return missing;
}

int countMissingModels(const Region& region, const Array<int8_t>& locs) {
    if (locs == nullptr) return 0;
    // Any tile of a map that is put together may be used.
    const int fromX = SceneGraph::dynamicMapRegion ? 10 : region.tileX(), fromY = SceneGraph::dynamicMapRegion ? 10 : region.tileY();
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
            const Ref<LocType> type = LocTypeList::get(id);
            if (shape == LocType::GROUNDDECOR && !Preferences::showGroundDecorations && type->interactable == 0 && type->blockwalk != 1 && !type->forcedecor) continue;
            isUsed = true;
            if (!type->isReady()) missing++;
        }
    }
    return missing;
}

// Gets the files next to the map, for when the player goes there.
void prefetchAround() {
    const int minX = (SceneGraph::centralZoneX - 6) / 8, maxX = (SceneGraph::centralZoneX + 6) / 8;
    const int minY = (SceneGraph::centralZoneY - 6) / 8, maxY = (SceneGraph::centralZoneY + 6) / 8;
    for (int x = minX - 1; x <= maxX + 1; x++) {
        for (int y = minY - 1; y <= maxY + 1; y++) {
            if (x >= minX && x <= maxX && y >= minY && y <= maxY) continue;
            client::js5Archive5->prefetchGroup(nameOf("m", x, y));
            client::js5Archive5->prefetchGroup(nameOf("l", x, y));
        }
    }
}

// ---- Making the map -------------------------------------------------------------------------

// Those that stand behind the login screen
void addNpcs(const Region& region) {
    if (region.npcs.data == nullptr) return;
    auto known = std::find(s_npcRegions.begin(), s_npcRegions.end(), regionId(region));
    if (known == s_npcRegions.end()) known = s_npcRegions.insert(known, regionId(region));
    const int slot = (int)(known - s_npcRegions.begin());
    if (slot >= 64) return;
    Buffer buffer(region.npcs.data);
    for (int i = 0; buffer.offset < region.npcs.data.length() && i < 511; i++) {
        const int index = i << 6 | slot, place = buffer.g2();
        const int x = region.tileX() + (place >> 7 & 63), y = region.tileY() + (place & 63);
        const Ref<NpcType> type = NpcTypeList::get(buffer.g2());
        if (NpcList::npcs[index] != nullptr || (type->loginscreenproperties & 1) == 0 || place >> 14 != SceneGraph::centralPlane) continue;
        if (x < 0 || y < 0 || x + type->size >= SIZE || y + type->size >= SIZE) continue;
        const Ref<Npc> npc = makeRef<Npc>();
        NpcList::npcs[index] = npc;
        NpcList::ids[NpcList::size++] = index;
        npc->lastSeenLoop = client::loop;
        npc->setType(type);
        npc->turnSpeed = type->rotationspeed;
        npc->targetAngle = PathingEntity::ANGLES[type->spawndirection];
        npc->currentAngle = npc->turnSpeed == 0 ? 0 : npc->targetAngle;
        npc->teleport(x, y, true);
    }
}

void makeMap() {
    client::unload();
    bool hasUnderwater = false;
    if (GlRenderer::enabled && Preferences::highWaterDetail) {
        for (const Region& region : MapLoader::regions) hasUnderwater |= region.underwaterLocs.data != nullptr || region.underwaterGround.data != nullptr;
    }
    SceneGraph::init(GlRenderer::enabled ? GlobalConfig::TILE_DISTANCE : 25, hasUnderwater);
    for (int level = 0; level < 4; level++) {
        PathFinder::collisionMaps[level]->clear();
        for (int x = 0; x < SIZE; x++) {
            for (int y = 0; y < SIZE; y++) SceneGraph::renderFlags[level][x][y] = 0;
        }
    }
    AreaSoundManager::clear(false);
    if (GlRenderer::enabled) {
        ShadowMap::clear();
        Lights::clear();
        Atmosphere::clearEnvironments();
    }
    ClientProt::ping(true);
    {
        Terrain terrain(false);
        MapLoader::readGround(terrain);
        ClientProt::ping(true);
        if (GlRenderer::enabled) Atmosphere::setLightPosition(PlayerList::self->steps[0].x >> 3, PlayerList::self->steps[0].y >> 3);
        MapLoader::readLocs(terrain);
        if (!SceneGraph::dynamicMapRegion) {
            for (const Region& region : MapLoader::regions) addNpcs(region);
        }
        client::unload();
        ClientProt::ping(true);
        terrain.build();
    }
    if (GlRenderer::enabled) Lights::build();
    ClientProt::ping(true);
    SceneGraph::setBaseLevel(SceneGraph::allLevelsAreVisible() ? 0 : SceneGraph::firstVisibleLevel);
    if (hasUnderwater) {
        SceneGraph::setUnderwater(true);
        Terrain terrain(true);
        MapLoader::readGround(terrain);
        ClientProt::ping(true);
        MapLoader::readLocs(terrain);
        client::unload();
        ClientProt::ping(true);
        terrain.build();
        ClientProt::ping(true);
        SceneGraph::setUnderwater(false);
    }
    if (GlRenderer::enabled) ShadowMap::setGround(SceneGraph::tileHeights[0]);
    for (int x = 0; x < SIZE; x++) {
        for (int y = 0; y < SIZE; y++) GroundItems::show(x, y);
    }
    Roofs::reset();
    LocChanges::redo();
    client::unload();
}

} // namespace

void MapLoader::update() {
    ClientProt::ping(false);
    s_files.set(countMissingFiles());
    if (s_files.now > 0) return;
    int models = 0;
    for (const Region& region : regions) {
        models += countMissingModels(region, region.locs.data);
        if (GlRenderer::enabled) models += countMissingModels(region, region.underwaterLocs.data);
    }
    s_models.set(models);
    if (models > 0) return;
    if (s_files.waited || s_models.waited) Fonts::drawTextOnScreen(true, LocalizedText::LOADING + "<br>(100%)");
    makeMap();
    if (GameShell::frame != nullptr && Protocol::socket != nullptr && client::gameState == 25) {
        Protocol::outboundBuffer->p1isaac(20);
        Protocol::outboundBuffer->p4(1057001181);
    }
    if (!SceneGraph::dynamicMapRegion) prefetchAround();
    if (client::gameState == 28) {
        client::setGameState(10);
    } else {
        client::setGameState(30);
        if (Protocol::socket != nullptr) Protocol::outboundBuffer->p1isaac(110);
    }
    WorldMap::restorePreviousMap();
    GameShell::resetTimer();
}

namespace {

// Calls use(part, data) for each zone of a map that is put together, with the region's file; it is null
// if there is nothing.
template <typename Use>
void forEachPart(const Terrain& terrain, File Region::* file, Use use) {
    for (int level = 0; level < (int)terrain.levels.size(); level++) {
        for (int x = 0; x < 13; x++) {
            for (int y = 0; y < 13; y++) {
                const int from = MapLoader::parts[level][x][y];
                const int fromLevel = from >> 24 & 3, fromX = from >> 14 & 1023, fromY = from >> 3 & 2047;
                Array<int8_t> data;
                if (from != -1 && (!terrain.underwater || fromLevel == 0)) {
                    for (const Region& region : MapLoader::regions) {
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
    if (SceneGraph::dynamicMapRegion) {
        forEachPart(terrain, file, [&](const MapPart& part, const Array<int8_t>& data) {
            if (data != nullptr) terrain.readChunk(data, part);
            else terrain.setEmpty(part.toLevel, part.toX, part.toY, 8);
        });
        return;
    }
    for (const Region& region : regions) {
        if ((region.*file).data != nullptr) terrain.read((region.*file).data, region.tileX(), region.tileY());
    }
    if (SceneGraph::centralZoneY >= 800) return;
    for (const Region& region : regions) {
        if ((region.*file).data != nullptr) continue;
        for (int level = 0; level < (int)terrain.levels.size(); level++) terrain.setEmpty(level, region.tileX(), region.tileY(), 64);
    }
}

void MapLoader::readLocs(Terrain& terrain) {
    File Region::* const file = terrain.underwater ? &Region::underwaterLocs : &Region::locs;
    if (SceneGraph::dynamicMapRegion) {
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
