#include "net/MapPackets.h"

#include <cstdlib>

#include "audio/SoundPlayer.h"
#include "config/BasType.h"
#include "config/Preferences.h"
#include "core/MathUtils.h"
#include "core/Packet.h"
#include "graphics/GlRenderer.h"
#include "net/ServerProt.h"
#include "world/Effects.h"
#include "world/GroundItems.h"
#include "world/LocChanges.h"
#include "world/MapLoader.h"
#include "world/MapLocs.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"

namespace rt4 {

namespace {

// The rest of the packet, but for its end
Array<Array<int>> readKeys(Packet& in, int length) {
    const Array<Array<int>> keys = newArray2D<int>((length - in.offset) / 16, 4);
    for (const Array<int>& key : keys) {
        for (int& part : key) part = in.mg4();
    }
    return keys;
}

struct Place {
    int x, y;
    int size;  // of the map, in the same unit

    bool isOnMap() const { return x >= 0 && y >= 0 && x < size && y < size; }
};

Place tileOf(int packed) { return {SceneGraph::currentChunkX + (packed >> 4 & 7), SceneGraph::currentChunkY + (packed & 7), SceneGraph::SIZE}; }
Place halfTileOf(int packed) { return {SceneGraph::currentChunkX * 2 + (packed >> 4 & 15), SceneGraph::currentChunkY * 2 + (packed & 15), SceneGraph::SIZE * 2}; }

// Where it leaves the body of an NPC (from 1) or a player (from -1 down)
void moveToBody(Projectile::Path& path, int target) {
    if (target == 0) return;
    const int source = std::abs(target) - 1, id = source & 0x7FF;
    Ref<PathingEntity> entity;
    if (target > 0) entity = NpcList::npcs[id];
    else entity = PlayerList::withServerId(id);
    if (entity == nullptr) return;
    const BasType::Part& from = entity->getBasType()->parts[source >> 11 & 15];
    if (!from.isPlaced) return;
    const int sin = MathUtils::sin[entity->currentAngle], cos = MathUtils::cos[entity->currentAngle];
    path.fromX += (from.x * cos + from.z * sin) >> 16;
    path.fromY += (from.z * cos - from.x * sin) >> 16;
    path.height -= from.y;
}

void readProjectile(Packet& in, const Place& from, bool leavesBody) {
    Place to = from;
    to.x += in.g1b();
    to.y += in.g1b();
    const int source = leavesBody ? in.g2b() : 0, target = in.g2b(), spot = in.g2();
    const int height = leavesBody ? in.g1b() : in.g1() * 4, targetHeight = in.g1() * 4;
    const int start = in.g2(), end = in.g2(), angle = in.g1(), offset = in.g1();
    if (!from.isOnMap() || !to.isOnMap() || spot == 65535) return;
    const int unit = SceneGraph::SIZE * 128 / from.size, middle = unit == 128 ? 64 : 0;
    Projectile::Path path = {from.x * unit + middle, from.y * unit + middle, height, offset, angle == 255 ? -1 : angle, target, targetHeight};
    moveToBody(path, source);
    Effects::shoot(spot, start, end, path, to.x * unit + middle, to.y * unit + middle);
}

void changeLoc(const Place& at, int id, int packed) {
    const int shape = packed >> 2;
    if (at.isOnMap()) LocChanges::set(Player::plane, MapLocs::layerOf(shape), at.x, at.y, {id, shape, packed & 3});
}

void readAttachment(Packet& in) {
    LocChanges::Attachment attachment;
    const int packed = in.g1();
    const Place at = tileOf(in.g1());
    attachment.shape = packed >> 2;
    attachment.angle = packed & 3;
    attachment.x = at.x;
    attachment.y = at.y;
    attachment.fromX = in.g1badd();
    attachment.fromY = in.g1badd();
    attachment.toY = in.g1bsub();
    attachment.id = in.g2add();
    attachment.end = in.ig2();
    attachment.toX = in.g1b();
    attachment.start = in.g2();
    attachment.entity = in.ig2badd();
    if (!GlRenderer::enabled) LocChanges::attach(attachment);
}

void readSound(Packet& in) {
    const Place at = tileOf(in.g1());
    const int sound = in.g2(), packed = in.g1(), delay = in.g1();
    const int radius = packed >> 4 & 15, loops = packed & 7;
    if (!at.isOnMap() || Preferences::ambientSoundsVolume == 0 || loops == 0) return;
    const PathingEntity::Step& self = PlayerList::self->steps[0];
    if (std::abs(self.x - at.x) > radius + 1 || std::abs(self.y - at.y) > radius + 1) return;
    SoundPlayer::playAt(at.x, at.y, radius, loops, sound == 65535 ? -1 : sound, delay);
}

} // namespace

void MapPackets::readMap(Packet& in, int length) {
    SceneGraph::dynamicMapRegion = false;
    const int x = in.g2add();
    const Array<Array<int>> keys = readKeys(in, length);
    const int level = in.g1sub(), zoneX = in.g2(), zoneY = in.g2add(), y = in.g2add();
    MapLoader::useRegionsAround(zoneX, zoneY, keys);
    MapLoader::moveTo(level, zoneX, zoneY, x, y);
}

void MapPackets::readMapOfParts(Packet& in, int length) {
    SceneGraph::dynamicMapRegion = true;
    const int x = in.ig2add(), zoneX = in.ig2add(), level = in.g1sub(), y = in.ig2add();
    in.accessBits();
    for (auto& parts : MapLoader::parts) {
        for (auto& column : parts) {
            for (int& part : column) part = in.gBits(1) == 1 ? in.gBits(26) : -1;
        }
    }
    in.accessBytes();
    const Array<Array<int>> keys = readKeys(in, length);
    const int zoneY = in.g2();
    MapLoader::useRegionsOfParts(keys);
    MapLoader::moveTo(level, zoneX, zoneY, x, y);
}

void MapPackets::readZoneChange(int opcode, Packet& in) {
    switch (opcode) {
        case ServerProt::LOC_ADD: {
            const int packed = in.g1add();
            const Place at = tileOf(in.g1());
            changeLoc(at, in.g2add(), packed);
            break;
        }
        case ServerProt::LOC_DEL: {
            const int packed = in.g1neg();
            changeLoc(tileOf(in.g1()), -1, packed);
            break;
        }
        case ServerProt::LOC_ANIM: {
            const Place at = tileOf(in.g1sub());
            const int packed = in.g1sub(), seq = in.ig2(), shape = packed >> 2;
            MapLocs::animate(Player::plane, MapLocs::layerOf(shape), at.x, at.y, shape, packed & 3, seq == 65535 ? -1 : seq);
            break;
        }
        case ServerProt::LOC_ADD_CHANGE: readAttachment(in); break;

        case ServerProt::OBJ_ADD: {
            const int owner = in.ig2add();
            const Place at = tileOf(in.g1neg());
            const int amount = in.ig2(), obj = in.ig2();
            if (owner != PlayerList::selfId) GroundItems::add(at.x, at.y, obj, amount);
            break;
        }
        case ServerProt::OBJ_REVEAL: {
            const int obj = in.ig2();
            const Place at = tileOf(in.g1());
            GroundItems::add(at.x, at.y, obj, in.g2add());
            break;
        }
        case ServerProt::OBJ_COUNT: {
            const Place at = tileOf(in.g1());
            const int obj = in.g2(), from = in.g2(), to = in.g2();
            GroundItems::setAmount(at.x, at.y, obj & 0x7FFF, from, to);
            break;
        }
        case ServerProt::OBJ_DEL: {
            const Place at = tileOf(in.g1sub());
            GroundItems::remove(at.x, at.y, in.g2() & 0x7FFF);
            break;
        }

        case ServerProt::SPOTANIM_SPECIFIC: {
            const Place at = tileOf(in.g1());
            const int spot = in.g2(), height = in.g1(), delay = in.g2();
            if (at.isOnMap()) Effects::show(spot, Player::plane, at.x * 128 + 64, at.y * 128 + 64, height, delay);
            break;
        }
        case ServerProt::MAP_PROJANIM_2: readProjectile(in, tileOf(in.g1()), false); break;
        case ServerProt::MAP_PROJANIM_3: readProjectile(in, halfTileOf(in.g1()), false); break;
        case ServerProt::MAP_PROJANIM: readProjectile(in, halfTileOf(in.g1()), true); break;
        case ServerProt::SOUND_AREA: readSound(in); break;
        default: break;
    }
}

} // namespace rt4
