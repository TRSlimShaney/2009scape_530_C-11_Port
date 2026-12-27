#include <string>
#include <vector>

#include "audio/AreaSoundManager.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Errors.h"
#include "client/Client.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/QuickChatPhraseType.h"
#include "config/QuickChatPhraseTypeList.h"
#include "core/HuffmanCodec.h"
#include "core/Packet.h"
#include "gamepad/PadControls.h"
#include "graphics/Font.h"
#include "net/ServerPackets.h"
#include "ui/Chat.h"
#include "world/Camera.h"
#include "world/Effects.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/User.h"

namespace rt4 {

namespace {

const int SELF = 2047;

struct Lists {
    std::vector<int> withDetails;  // more about them follows, in this order
    std::vector<int> gone;
};

// Their new steps. False if they went away or somewhere else.
bool readSteps(Packet& in, PathingEntity& entity, bool& hasDetails) {
    switch (in.gBits(2)) {
        case 0:
            hasDetails = true;
            return true;
        case 1:
            entity.step(PathingEntity::WALK, in.gBits(3));
            break;
        case 2:
            if (in.gBits(1) == 1) {
                entity.step(PathingEntity::RUN, in.gBits(3));
                entity.step(PathingEntity::RUN, in.gBits(3));
            } else {
                entity.step(PathingEntity::SLOW, in.gBits(3));
            }
            break;
        default: return false;
    }
    hasDetails = in.gBits(1) == 1;
    return true;
}

// Those that were around before
template <typename T>
void readKnown(Packet& in, const UniqueArray<Ref<T>>& all, UniqueArray<int>& ids, int& size, Lists& lists, const char* error) {
    const int count = in.gBits(8);
    for (int i = count; i < size; i++) lists.gone.push_back(ids.at(i));
    if (count > size) throw Error(std::string(error));
    size = 0;
    for (int i = 0; i < count; i++) {
        const int id = ids.at(i);
        T& entity = need(all.at(id));
        bool hasDetails = false;
        if (in.gBits(1) == 1 && !readSteps(in, entity, hasDetails)) {
            lists.gone.push_back(id);
            continue;
        }
        ids[size++] = id;
        entity.lastSeenLoop = theClient().cycle;
        if (hasDetails) lists.withDetails.push_back(id);
    }
}

int readDistance(Packet& in) {
    const int distance = in.gBits(5);
    return distance > 15 ? distance - 32 : distance;
}

template <typename T>
void checkAll(const Packet& in, int length, const UniqueArray<Ref<T>>& all, ArrayView<const int> ids, int size, const char* packet) {
    if (in.offset != length) throw Error(std::string(packet) + std::string("1 pos:") + std::to_string(in.offset) + std::string(" psize:") + std::to_string(length));
    for (int i = 0; i < size; i++) {
        if (all.at(ids.at(i)) == nullptr) throw Error(std::string(packet) + std::string("2 pos:") + std::to_string(i) + std::string(" size:") + std::to_string(size));
    }
}

void readSelf(Packet& in, Lists& lists) {
    if (in.gBits(1) == 0) return;
    Player& self = *theClient().players.self;
    bool hasDetails = false;
    if (!readSteps(in, self, hasDetails)) {
        const int y = in.gBits(7);
        const bool isJump = in.gBits(1) == 1;
        theClient().user.plane = in.gBits(2);
        hasDetails = in.gBits(1) == 1;
        const int x = in.gBits(7);
        self.teleport(x, y, isJump);
    }
    if (hasDetails) lists.withDetails.push_back(SELF);
}

void readNewPlayers(Packet& in, int length, Lists& lists) {
    while (in.availableBits(length) >= 11) {
        const int id = in.gBits(11);
        if (id == SELF) return;
        const bool isNew = theClient().players.players.at(id) == nullptr;
        if (isNew) {
            theClient().players.players.at(id) = makeRef<Player>();
            if (theClient().players.appearanceCache.at(id) != nullptr) theClient().players.players.at(id)->decodeAppearance(*theClient().players.appearanceCache.at(id));
        }
        theClient().players.ids[theClient().players.size++] = id;
        Player& player = *theClient().players.players.at(id);
        player.lastSeenLoop = theClient().cycle;
        if (in.gBits(1) == 1) lists.withDetails.push_back(id);
        const int dx = readDistance(in), angle = PathingEntity::ANGLES[in.gBits(3)];
        if (isNew) player.targetAngle = player.currentAngle = angle;
        const bool isJump = in.gBits(1) == 1;
        const int dy = readDistance(in);
        player.teleport(theClient().players.self->steps[0].x + dx, theClient().players.self->steps[0].y + dy, isJump);
    }
}

void readChat(Packet& in, Player& player) {
    const int style = in.ig2(), rank = in.g1(), size = in.g1();  // rank: 1 is a player moderator, 2 a Jagex one
    const int end = in.offset + size;
    const bool isQuickChat = (style & 0x8000) != 0;
    if (player.username != nullptr && player.appearance != nullptr && !theClient().chat.isHidden(player.username.toBase37(), rank, isQuickChat) && theClient().user.inTutorialIsland == 0) {
        Buffer text(5000);
        in.igdata(size, text.data);
        int phrase = -1;
        Text message;
        if (isQuickChat) {
            phrase = text.g2();
            message = theClient().quickChatPhrases.get(phrase)->decodeMessage(text);
        } else {
            message = Font::escape(theClient().chatCodec->read(text).toSentenceCase());
        }
        player.chatMessage = message.trim();
        player.chatEffect = style & 0xFF;
        player.chatColor = (isQuickChat ? style & 0x7FFF : style) >> 8;
        player.chatLoops = 150;
        const bool isModerator = rank == 1 || rank == 2;
        theClient().chat.add(phrase, isQuickChat ? 17 : isModerator ? 1 : 2, message, nullptr, (isModerator ? Chat::crownOf(rank) : Text("")) + player.getName());
    }
    in.offset = end;
}

void readPlayerDetails(Packet& in, int id) {
    const Ref<Player>& player = theClient().players.players.at(id);
    need(player);
    int flags = in.g1();
    if ((flags & 0x10) != 0) flags += in.g1() << 8;
    if ((flags & 0x80) != 0) readChat(in, *player);
    if ((flags & 0x1) != 0) {
        const int damage = in.gsmarts(), type = in.g1add();
        player->addHit(type, damage);
        if (player == theClient().players.self) theClient().padControls.hurt(damage);
        player->hitpointsBarVisibleUntil = theClient().cycle + 300;
        player->hitpointsBar = in.g1sub();
    }
    if ((flags & 0x8) != 0) {
        const int seq = in.g2(), delay = in.g1();
        player->act(idOrNone(seq), delay);
    }
    if ((flags & 0x4) != 0) {
        const int size = in.g1add();
        Owned<Buffer>& appearance = theClient().players.appearanceCache.at(id);
        appearance = makeOwned<Buffer>(size);
        in.gdata(size, appearance->data);
        player->decodeAppearance(*appearance);
    }
    if ((flags & 0x2) != 0) player->faceEntity = idOrNone(in.g2add());
    if ((flags & 0x400) != 0) {
        PathingEntity::ForcedMove& forced = player->forced;
        forced.fromX = in.g1neg();
        forced.fromY = in.g1();
        forced.toX = in.g1add();
        forced.toY = in.g1();
        forced.start = in.ig2() + theClient().cycle;
        forced.end = in.ig2() + theClient().cycle;
        forced.direction = in.g1neg();
        player->stepCount = 1;
        player->stepsBeforeAction = 0;
    }
    if ((flags & 0x20) != 0) {
        player->chatMessage = in.gjstr();
        const bool isForAll = player->chatMessage.charAt(0) == '~';
        if (isForAll) player->chatMessage = player->chatMessage.substring(1);
        if (isForAll || player == theClient().players.self) theClient().chat.add(player->getName(), 2, player->chatMessage);
        player->chatEffect = 0;
        player->chatColor = 0;
        player->chatLoops = 150;
    }
    if ((flags & 0x200) != 0) {
        const int damage = in.gsmarts(), type = in.g1sub();
        player->addHit(type, damage);
        if (player == theClient().players.self) theClient().padControls.hurt(damage);
    }
    if ((flags & 0x800) != 0) {
        for (int left = in.g1neg(); left > 0; left--) {
            const int seq = in.ig2(), delay = in.g1add(), parts = in.g2();
            player->act(parts, idOrNone(seq), delay);
        }
    }
    if ((flags & 0x100) != 0) {
        const int spot = in.ig2(), place = in.mg4();
        player->showSpot(idOrNone(spot), place >> 16, place & 0xFFFF);
    }
    if ((flags & 0x40) != 0) {
        player->faceX = in.g2();
        player->faceY = in.ig2add();
    }
}

void readNewNpcs(Packet& in, int length, Lists& lists) {
    while (in.availableBits(length) >= 27) {
        const int id = in.gBits(15);
        if (id == 32767) return;
        const bool isNew = theClient().npcs.npcs.at(id) == nullptr;
        if (isNew) theClient().npcs.npcs.at(id) = makeRef<Npc>();
        const Ref<Npc> npc = theClient().npcs.npcs.at(id);
        theClient().npcs.ids[theClient().npcs.size++] = id;
        npc->lastSeenLoop = theClient().cycle;
        if (npc->type != nullptr && npc->type->hasAreaSound()) theClient().areaSounds.remove(npc);
        const bool isJump = in.gBits(1) == 1;
        const int angle = PathingEntity::ANGLES[in.gBits(3)];
        if (isNew) npc->targetAngle = npc->currentAngle = angle;
        if (in.gBits(1) == 1) lists.withDetails.push_back(id);
        const int dy = readDistance(in);
        npc->setType(theClient().npcTypes.get(in.gBits(14)));
        const int dx = readDistance(in);
        npc->turnSpeed = npc->type->rotationspeed;
        if (npc->turnSpeed == 0) npc->currentAngle = 0;
        npc->teleport(theClient().players.self->steps[0].x + dx, theClient().players.self->steps[0].y + dy, isJump);
        if (npc->type->hasAreaSound()) theClient().areaSounds.add(npc, theClient().user.plane);
    }
}

void readNpcDetails(Packet& in, const Ref<Npc>& npc) {
    need(npc);
    int flags = in.g1();
    if ((flags & 0x8) != 0) flags += in.g1() << 8;
    if ((flags & 0x40) != 0) {
        const int damage = in.g1(), type = in.g1neg();
        npc->addHit(type, damage);
        npc->hitpointsBarVisibleUntil = theClient().cycle + 300;
        npc->hitpointsBar = in.g1sub();
    }
    if ((flags & 0x2) != 0) {
        const int damage = in.g1neg(), type = in.g1sub();
        npc->addHit(type, damage);
    }
    if ((flags & 0x10) != 0) {
        const int seq = in.g2(), delay = in.g1();
        npc->act(idOrNone(seq), delay);
    }
    if ((flags & 0x4) != 0) npc->faceEntity = idOrNone(in.g2add());
    if ((flags & 0x80) != 0) {
        const int spot = in.g2add(), place = in.ig4();
        npc->showSpot(idOrNone(spot), place >> 16, place & 0xFFFF);
    }
    if ((flags & 0x1) != 0) {
        if (npc->type->hasAreaSound()) theClient().areaSounds.remove(npc);
        npc->setType(theClient().npcTypes.get(in.ig2()));
        if (npc->type->hasAreaSound()) theClient().areaSounds.add(npc, theClient().user.plane);
    }
    if ((flags & 0x20) != 0) {
        npc->chatMessage = in.gjstr();
        npc->chatLoops = 100;
    }
    if ((flags & 0x100) != 0) {
        for (int left = in.g1neg(); left > 0; left--) {
            const int seq = in.ig2(), delay = in.g1sub(), parts = in.g2();
            npc->act(parts, idOrNone(seq), delay);
        }
    }
    if ((flags & 0x200) != 0) {
        npc->faceX = in.g2add();
        npc->faceY = in.g2();
    }
}

void readPlayers(Packet& in, int length) {
    Lists lists;
    in.accessBits();
    readSelf(in, lists);
    readKnown(in, theClient().players.players, theClient().players.ids, theClient().players.size, lists, "gppov1");
    readNewPlayers(in, length, lists);
    in.accessBytes();
    for (const int id : lists.withDetails) readPlayerDetails(in, id);
    for (const int id : lists.gone) {
        Ref<Player>& player = theClient().players.players.at(id);
        if (need(player).lastSeenLoop == theClient().cycle) continue;  // came again
        if (player->soundRadius > 0) theClient().areaSounds.remove(player);
        player = nullptr;
    }
    checkAll(in, length, theClient().players.players, theClient().players.ids, theClient().players.size, "gpp");
}

void readNpcs(Packet& in, int length) {
    Lists lists;
    in.accessBits();
    readKnown(in, theClient().npcs.npcs, theClient().npcs.ids, theClient().npcs.size, lists, "gnpov1");
    readNewNpcs(in, length, lists);
    in.accessBytes();
    for (const int id : lists.withDetails) readNpcDetails(in, theClient().npcs.npcs.at(id));
    for (const int id : lists.gone) {
        Ref<Npc>& npc = theClient().npcs.npcs.at(id);
        if (need(npc).lastSeenLoop == theClient().cycle) continue;  // came again
        if (npc->type->hasAreaSound()) theClient().areaSounds.remove(npc);
        npc->type = nullptr;
        npc = nullptr;
    }
    checkAll(in, length, theClient().npcs.npcs, theClient().npcs.ids, theClient().npcs.size, "gnp");
}

// Something that one of them does, without the rest

void moveSelf(Packet& in, int) {
    const int x = in.g1sub(), packed = in.g1add(), y = in.g1();
    if (packed >> 1 > 3) throw BoundsError("no level " + std::to_string(packed >> 1));
    theClient().user.plane = packed >> 1;
    theClient().players.self->teleport(x, y, (packed & 1) == 1);
}

void animateNpc(Packet& in, int) {
    const Ref<Npc> npc = theClient().npcs.npcs.at(in.ig2());
    const int delay = in.g1sub(), seq = in.g2();
    if (npc != nullptr) npc->act(seq, delay);
}

void stopActions(Packet&, int) {
    for (const Ref<Player>& player : theClient().players.players) {
        if (player != nullptr) player->action.id = -1;
    }
    for (const Ref<Npc>& npc : theClient().npcs.npcs) {
        if (npc != nullptr) npc->action.id = -1;
    }
}

// Around someone, or on a tile of the world
void showSpot(Packet& in, int) {
    const int delay = in.g2(), height = in.ig2(), target = in.img4(), spot = in.ig2add();
    if (target >> 30 != 0) {
        const int x = (target >> 14 & 0x3FFF) - theClient().camera.originX, y = (target & 0x3FFF) - theClient().camera.originY;
        if (x >= 0 && y >= 0 && x < SceneGraph::SIZE && y < SceneGraph::SIZE) theClient().effects.show(spot, target >> 28 & 3, x * 128 + 64, y * 128 + 64, height, delay);
        return;
    }
    Ref<PathingEntity> entity;
    if (target >> 29 != 0) entity = theClient().npcs.npcs.at(target & 0xFFFF);
    else if (target >> 28 != 0) entity = theClient().players.withServerId(target & 0xFFFF);
    if (entity != nullptr) entity->showSpot(idOrNone(spot), height, delay);
}

} // namespace

const std::vector<ServerPacket> PeoplePackets::all = {
    {225, ServerPacket::SHORT, readPlayers},
    {32, ServerPacket::SHORT, readNpcs},
    {13, 3, moveSelf},
    {102, 5, animateNpc},
    {131, 0, stopActions},
    {56, 10, showSpot},
};

} // namespace rt4
