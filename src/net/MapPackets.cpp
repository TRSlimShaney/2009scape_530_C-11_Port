#include <cstdlib>
#include <vector>

#include "audio/SoundPlayer.h"
#include "client/Client.h"
#include "config/BasType.h"
#include "config/Preferences.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/MathUtils.h"
#include "core/Packet.h"
#include "graphics/GlRenderer.h"
#include "net/ServerPackets.h"
#include "world/Camera.h"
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
#include "world/User.h"

namespace rt4 {

namespace {

// The rest of the packet, but for its end
UniqueArray<MapLoader::Key> readKeys(Packet& in, int length) {
    UniqueArray<MapLoader::Key> keys((length - in.offset) / 16);
    for (MapLoader::Key& key : keys) {
        for (int& part : key) part = in.mg4();
    }
    return keys;
}

struct Place {
    int x, y;
    int size;  // of the map, in the same unit

    bool isOnMap() const { return x >= 0 && y >= 0 && x < size && y < size; }
};

Place tileOf(Client& client, int packed) { return {client.scene.currentChunkX + (packed >> 4 & 7), client.scene.currentChunkY + (packed & 7), SceneGraph::SIZE}; }
Place halfTileOf(Client& client, int packed) { return {client.scene.currentChunkX * 2 + (packed >> 4 & 15), client.scene.currentChunkY * 2 + (packed & 15), SceneGraph::SIZE * 2}; }

// Where it leaves the body of an NPC (from 1) or a player (from -1 down)
void moveToBody(Client& client, Projectile::Path& path, int target) {
    if (target == 0) return;
    const int source = std::abs(target) - 1, id = source & 0x7FF;
    Ref<PathingEntity> entity;
    if (target > 0) entity = client.npcs.npcs.at(id);
    else entity = client.players.withServerId(id);
    if (entity == nullptr) return;
    const BasType::Part& from = entity->getBasType(client)->parts[BasType::partIndex(source >> 11 & 15)];
    if (!from.isPlaced) return;
    const int sin = MathUtils::sin.at(entity->currentAngle), cos = MathUtils::cos.at(entity->currentAngle);
    path.fromX += (from.x * cos + from.z * sin) >> 16;
    path.fromY += (from.z * cos - from.x * sin) >> 16;
    path.height -= from.y;
}

void shoot(Client& client, Packet& in, const Place& from, bool leavesBody) {
    Place to = from;
    to.x += in.g1b();
    to.y += in.g1b();
    const int source = leavesBody ? in.g2b() : 0, target = in.g2b(), spot = in.g2();
    const int height = leavesBody ? in.g1b() : in.g1() * 4, targetHeight = in.g1() * 4;
    const int start = in.g2(), end = in.g2(), angle = in.g1(), offset = in.g1();
    if (!from.isOnMap() || !to.isOnMap() || spot == 65535) return;
    const int unit = SceneGraph::SIZE * 128 / from.size, middle = unit == 128 ? 64 : 0;
    Projectile::Path path = {from.x * unit + middle, from.y * unit + middle, height, offset, angle == 255 ? -1 : angle, target, targetHeight};
    moveToBody(client, path, source);
    client.effects.shoot(spot, start, end, path, to.x * unit + middle, to.y * unit + middle);
}

void shootFromTile(Client& client, Packet& in, int) { shoot(client, in, tileOf(client, in.g1()), false); }
void shootFromHalfTile(Client& client, Packet& in, int) { shoot(client, in, halfTileOf(client, in.g1()), false); }
void shootFromBody(Client& client, Packet& in, int) { shoot(client, in, halfTileOf(client, in.g1()), true); }

void showSpot(Client& client, Packet& in, int) {
    const Place at = tileOf(client, in.g1());
    const int spot = in.g2(), height = in.g1(), delay = in.g2();
    if (at.isOnMap()) client.effects.show(spot, client.user.plane, at.x * 128 + 64, at.y * 128 + 64, height, delay);
}

void changeLoc(Client& client, const Place& at, int id, int packed) {
    const int shape = packed >> 2;
    if (at.isOnMap()) client.locChanges.set(client.user.plane, MapLocs::layerOf(shape), at.x, at.y, {id, shape, packed & 3});
}

void addLoc(Client& client, Packet& in, int) {
    const int packed = in.g1add();
    const Place at = tileOf(client, in.g1());
    changeLoc(client, at, in.g2add(), packed);
}

void removeLoc(Client& client, Packet& in, int) {
    const int packed = in.g1neg();
    changeLoc(client, tileOf(client, in.g1()), -1, packed);
}

void animateLoc(Client& client, Packet& in, int) {
    const Place at = tileOf(client, in.g1sub());
    const int packed = in.g1sub(), seq = in.ig2(), shape = packed >> 2;
    MapLocs::animate(client, client.user.plane, MapLocs::layerOf(shape), at.x, at.y, shape, packed & 3, idOrNone(seq));
}

void attachLoc(Client& client, Packet& in, int) {
    LocChanges::Attachment attachment;
    const int packed = in.g1();
    const Place at = tileOf(client, in.g1());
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
    if (!client.gl.enabled) client.locChanges.attach(attachment);
}

void playSound(Client& client, Packet& in, int) {
    const Place at = tileOf(client, in.g1());
    const int sound = in.g2(), packed = in.g1(), delay = in.g1();
    const int radius = packed >> 4 & 15, loops = packed & 7;
    if (!at.isOnMap() || client.preferences.ambientSoundsVolume == 0 || loops == 0) return;
    const PathingEntity::Step& self = client.players.self->steps[0];
    if (std::abs(self.x - at.x) > radius + 1 || std::abs(self.y - at.y) > radius + 1) return;
    client.soundPlayer.playAt(at.x, at.y, radius, loops, idOrNone(sound), delay);
}

void addItem(Client& client, Packet& in, int) {
    const int owner = in.ig2add();
    const Place at = tileOf(client, in.g1neg());
    const int amount = in.ig2(), obj = in.ig2();
    if (owner != client.players.selfId) client.groundItems.add(at.x, at.y, obj, amount);
}

void revealItem(Client& client, Packet& in, int) {
    const int obj = in.ig2();
    const Place at = tileOf(client, in.g1());
    client.groundItems.add(at.x, at.y, obj, in.g2add());
}

void setItemAmount(Client& client, Packet& in, int) {
    const Place at = tileOf(client, in.g1());
    const int obj = in.g2(), from = in.g2(), to = in.g2();
    client.groundItems.setAmount(at.x, at.y, obj & 0x7FFF, from, to);
}

void removeItem(Client& client, Packet& in, int) {
    const Place at = tileOf(client, in.g1sub());
    client.groundItems.remove(at.x, at.y, in.g2() & 0x7FFF);
}

// Changes in the zone of 8x8 tiles that was named last
const std::vector<ServerPacket> ZONE_CHANGES = {
    {179, 4, addLoc},
    {195, 2, removeLoc},
    {20, 4, animateLoc},
    {202, 14, attachLoc},
    {135, 7, addItem},
    {33, 5, revealItem},
    {14, 7, setItemAmount},
    {240, 3, removeItem},
    {16, 15, shootFromTile},
    {121, 15, shootFromHalfTile},
    {104, 0, shootFromBody},  // only comes in a list
    {17, 6, showSpot},
    {97, 5, playSound},
};

void useZone(Client& client, Packet& in, int) {
    client.scene.currentChunkX = in.g1neg();
    client.scene.currentChunkY = in.g1();
}

void clearZone(Client& client, Packet& in, int) {
    client.scene.currentChunkX = in.g1();
    client.scene.currentChunkY = in.g1neg();
    for (int x = 0; x < 8; x++) {
        for (int y = 0; y < 8; y++) client.groundItems.clear(client.scene.currentChunkX + x, client.scene.currentChunkY + y);
    }
    client.locChanges.undo(client.user.plane, client.scene.currentChunkX, client.scene.currentChunkY, 8);
}

void readZoneChanges(Client& client, Packet& in, int length) {
    client.scene.currentChunkY = in.g1add();
    client.scene.currentChunkX = in.g1sub();
    while (in.offset < length) {
        const int opcode = in.g1();
        for (const ServerPacket& change : ZONE_CHANGES) {
            if (change.opcode == opcode) change.read(client, in, change.length);
        }
    }
}

// Anywhere
void animateLocAt(Client& client, Packet& in, int) {
    const int packed = in.g1sub(), seq = in.g2(), place = in.g4(), shape = packed >> 2;
    MapLocs::animate(client, place >> 28 & 3, MapLocs::layerOf(shape), (place >> 14 & 0x3FFF) - client.camera.originX, (place & 0x3FFF) - client.camera.originY, shape, packed & 3, idOrNone(seq));
}

void readMapOfParts(Client& client, Packet& in, int length) {
    client.scene.dynamicMapRegion = true;
    const int x = in.ig2add(), zoneX = in.ig2add(), level = in.g1sub(), y = in.ig2add();
    in.accessBits();
    for (auto& parts : client.mapLoader.parts) {
        for (auto& column : parts) {
            for (int& part : column) part = in.gBits(1) == 1 ? in.gBits(26) : -1;
        }
    }
    in.accessBytes();
    const UniqueArray<MapLoader::Key> keys = readKeys(in, length);
    const int zoneY = in.g2();
    client.mapLoader.useRegionsOfParts(keys);
    client.mapLoader.moveTo(level, zoneX, zoneY, x, y);
}

} // namespace

void MapPackets::readMap(Client& client, Packet& in, int length) {
    client.scene.dynamicMapRegion = false;
    const int x = in.g2add();
    const UniqueArray<MapLoader::Key> keys = readKeys(in, length);
    const int level = in.g1sub(), zoneX = in.g2(), zoneY = in.g2add(), y = in.g2add();
    client.mapLoader.useRegionsAround(zoneX, zoneY, keys);
    client.mapLoader.moveTo(level, zoneX, zoneY, x, y);
}

const std::vector<ServerPacket> MapPackets::all = [] {
    std::vector<ServerPacket> packets = {
        {162, ServerPacket::SHORT, MapPackets::readMap},
        {214, ServerPacket::SHORT, readMapOfParts},
        {26, 2, useZone},
        {112, 2, clearZone},
        {230, ServerPacket::SHORT, readZoneChanges},
        {235, 7, animateLocAt},
    };
    packets.insert(packets.end(), ZONE_CHANGES.begin(), ZONE_CHANGES.end());
    return packets;
}();

} // namespace rt4
