#include "net/PeoplePackets.h"

#include <vector>

#include "audio/AreaSoundManager.h"
#include "client/client.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/QuickChatPhrase.h"
#include "config/QuickChatPhraseType.h"
#include "core/HuffmanCodec.h"
#include "core/Packet.h"
#include "gamepad/PadControls.h"
#include "graphics/Font.h"
#include "net/LoginManager.h"
#include "ui/Chat.h"
#include "ui/IgnoreList.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

const int SELF = 2047;

int orNone(int id) { return id == 65535 ? -1 : id; }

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
void readKnown(Packet& in, const Array<Ref<T>>& all, Array<int>& ids, int& size, Lists& lists, const char* error) {
    const int count = in.gBits(8);
    for (int i = count; i < size; i++) lists.gone.push_back(ids[i]);
    if (count > size) throw jvm::RuntimeException(jvm::String(error));
    size = 0;
    for (int i = 0; i < count; i++) {
        const int id = ids[i];
        T& entity = *all[id];
        bool hasDetails = false;
        if (in.gBits(1) == 1 && !readSteps(in, entity, hasDetails)) {
            lists.gone.push_back(id);
            continue;
        }
        ids[size++] = id;
        entity.lastSeenLoop = client::loop;
        if (hasDetails) lists.withDetails.push_back(id);
    }
}

int readDistance(Packet& in) {
    const int distance = in.gBits(5);
    return distance > 15 ? distance - 32 : distance;
}

template <typename T>
void checkAll(const Packet& in, int length, const Array<Ref<T>>& all, const Array<int>& ids, int size, const char* packet) {
    if (in.offset != length) throw jvm::RuntimeException(jvm::String(packet) + jvm::String("1 pos:") + jvm::str(in.offset) + jvm::String(" psize:") + jvm::str(length));
    for (int i = 0; i < size; i++) {
        if (all[ids[i]] == nullptr) throw jvm::RuntimeException(jvm::String(packet) + jvm::String("2 pos:") + jvm::str(i) + jvm::String(" size:") + jvm::str(size));
    }
}

void readSelf(Packet& in, Lists& lists) {
    if (in.gBits(1) == 0) return;
    Player& self = *PlayerList::self;
    bool hasDetails = false;
    if (!readSteps(in, self, hasDetails)) {
        const int y = in.gBits(7);
        const bool isJump = in.gBits(1) == 1;
        Player::plane = in.gBits(2);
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
        const bool isNew = PlayerList::players[id] == nullptr;
        if (isNew) {
            PlayerList::players[id] = makeRef<Player>();
            if (PlayerList::appearanceCache[id] != nullptr) PlayerList::players[id]->decodeAppearance(*PlayerList::appearanceCache[id]);
        }
        PlayerList::ids[PlayerList::size++] = id;
        Player& player = *PlayerList::players[id];
        player.lastSeenLoop = client::loop;
        if (in.gBits(1) == 1) lists.withDetails.push_back(id);
        const int dx = readDistance(in), angle = PathingEntity::ANGLES[in.gBits(3)];
        if (isNew) player.targetAngle = player.currentAngle = angle;
        const bool isJump = in.gBits(1) == 1;
        const int dy = readDistance(in);
        player.teleport(PlayerList::self->steps[0].x + dx, PlayerList::self->steps[0].y + dy, isJump);
    }
}

bool isIgnored(const Player& player, bool isQuickChat) {
    if (!isQuickChat && ((LoginManager::playerUnderage && !LoginManager::parentalChatConsent) || LoginManager::mapQuickChat)) return true;
    const int64_t name = player.username.toBase37();
    for (int i = 0; i < IgnoreList::size; i++) {
        if (IgnoreList::encodedUsernames[i] == name) return true;
    }
    return false;
}

void readChat(Packet& in, Player& player) {
    const int style = in.ig2(), rank = in.g1(), size = in.g1();  // rank: 1 is a player moderator, 2 a Jagex one
    const int end = in.offset + size;
    const bool isQuickChat = (style & 0x8000) != 0;
    if (player.username != nullptr && player.appearance != nullptr && (rank > 1 || !isIgnored(player, isQuickChat)) && Player::inTutorialIsland == 0) {
        const Ref<Buffer> text = makeRef<Buffer>(5000);
        in.igdata(size, text->data);
        int phrase = -1;
        Text message;
        if (isQuickChat) {
            const Ref<QuickChatPhrase> chosen = QuickChatPhraseType::decodePhrase(text);
            phrase = chosen->id;
            message = chosen->type->decodeMessage(text);
        } else {
            message = Font::escape(HuffmanCodec::chat->read(*text).toSentenceCase());
        }
        player.chatMessage = message.trim();
        player.chatEffect = style & 0xFF;
        player.chatColor = (isQuickChat ? style & 0x7FFF : style) >> 8;
        player.chatLoops = 150;
        const bool isModerator = rank == 1 || rank == 2;
        const Text crown = rank == 2 ? "<img=1>" : rank == 1 ? "<img=0>" : "";
        Chat::add(phrase, isQuickChat ? 17 : isModerator ? 1 : 2, message, nullptr, crown + player.getName());
    }
    in.offset = end;
}

void readPlayerDetails(Packet& in, int id) {
    const Ref<Player>& player = PlayerList::players[id];
    int flags = in.g1();
    if ((flags & 0x10) != 0) flags += in.g1() << 8;
    if ((flags & 0x80) != 0) readChat(in, *player);
    if ((flags & 0x1) != 0) {
        const int damage = in.gsmarts(), type = in.g1add();
        player->addHit(type, damage);
        if (player == PlayerList::self) PadControls::hurt(damage);
        player->hitpointsBarVisibleUntil = client::loop + 300;
        player->hitpointsBar = in.g1sub();
    }
    if ((flags & 0x8) != 0) {
        const int seq = in.g2(), delay = in.g1();
        player->act(orNone(seq), delay);
    }
    if ((flags & 0x4) != 0) {
        const int size = in.g1add();
        const Ref<Buffer> appearance = makeRef<Buffer>(size);
        in.gdata(size, appearance->data);
        PlayerList::appearanceCache[id] = appearance;
        player->decodeAppearance(*appearance);
    }
    if ((flags & 0x2) != 0) player->faceEntity = orNone(in.g2add());
    if ((flags & 0x400) != 0) {
        PathingEntity::ForcedMove& forced = player->forced;
        forced.fromX = in.g1neg();
        forced.fromY = in.g1();
        forced.toX = in.g1add();
        forced.toY = in.g1();
        forced.start = in.ig2() + client::loop;
        forced.end = in.ig2() + client::loop;
        forced.direction = in.g1neg();
        player->stepCount = 1;
        player->stepsBeforeAction = 0;
    }
    if ((flags & 0x20) != 0) {
        player->chatMessage = in.gjstr();
        const bool isForAll = player->chatMessage.charAt(0) == '~';
        if (isForAll) player->chatMessage = player->chatMessage.substring(1);
        if (isForAll || player == PlayerList::self) Chat::add(player->getName(), 2, player->chatMessage);
        player->chatEffect = 0;
        player->chatColor = 0;
        player->chatLoops = 150;
    }
    if ((flags & 0x200) != 0) {
        const int damage = in.gsmarts(), type = in.g1sub();
        player->addHit(type, damage);
        if (player == PlayerList::self) PadControls::hurt(damage);
    }
    if ((flags & 0x800) != 0) {
        for (int left = in.g1neg(); left > 0; left--) {
            const int seq = in.ig2(), delay = in.g1add(), parts = in.g2();
            player->act(parts, orNone(seq), delay);
        }
    }
    if ((flags & 0x100) != 0) {
        const int spot = in.ig2(), place = in.mg4();
        player->showSpot(orNone(spot), place >> 16, place & 0xFFFF);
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
        const bool isNew = NpcList::npcs[id] == nullptr;
        if (isNew) NpcList::npcs[id] = makeRef<Npc>();
        const Ref<Npc> npc = NpcList::npcs[id];
        NpcList::ids[NpcList::size++] = id;
        npc->lastSeenLoop = client::loop;
        if (npc->type != nullptr && npc->type->hasAreaSound()) AreaSoundManager::remove(npc);
        const bool isJump = in.gBits(1) == 1;
        const int angle = PathingEntity::ANGLES[in.gBits(3)];
        if (isNew) npc->targetAngle = npc->currentAngle = angle;
        if (in.gBits(1) == 1) lists.withDetails.push_back(id);
        const int dy = readDistance(in);
        npc->setType(NpcTypeList::get(in.gBits(14)));
        const int dx = readDistance(in);
        npc->turnSpeed = npc->type->rotationspeed;
        if (npc->turnSpeed == 0) npc->currentAngle = 0;
        npc->teleport(PlayerList::self->steps[0].x + dx, PlayerList::self->steps[0].y + dy, isJump);
        if (npc->type->hasAreaSound()) AreaSoundManager::add(npc, Player::plane);
    }
}

void readNpcDetails(Packet& in, const Ref<Npc>& npc) {
    int flags = in.g1();
    if ((flags & 0x8) != 0) flags += in.g1() << 8;
    if ((flags & 0x40) != 0) {
        const int damage = in.g1(), type = in.g1neg();
        npc->addHit(type, damage);
        npc->hitpointsBarVisibleUntil = client::loop + 300;
        npc->hitpointsBar = in.g1sub();
    }
    if ((flags & 0x2) != 0) {
        const int damage = in.g1neg(), type = in.g1sub();
        npc->addHit(type, damage);
    }
    if ((flags & 0x10) != 0) {
        const int seq = in.g2(), delay = in.g1();
        npc->act(orNone(seq), delay);
    }
    if ((flags & 0x4) != 0) npc->faceEntity = orNone(in.g2add());
    if ((flags & 0x80) != 0) {
        const int spot = in.g2add(), place = in.ig4();
        npc->showSpot(orNone(spot), place >> 16, place & 0xFFFF);
    }
    if ((flags & 0x1) != 0) {
        if (npc->type->hasAreaSound()) AreaSoundManager::remove(npc);
        npc->setType(NpcTypeList::get(in.ig2()));
        if (npc->type->hasAreaSound()) AreaSoundManager::add(npc, Player::plane);
    }
    if ((flags & 0x20) != 0) {
        npc->chatMessage = in.gjstr();
        npc->chatLoops = 100;
    }
    if ((flags & 0x100) != 0) {
        for (int left = in.g1neg(); left > 0; left--) {
            const int seq = in.ig2(), delay = in.g1sub(), parts = in.g2();
            npc->act(parts, orNone(seq), delay);
        }
    }
    if ((flags & 0x200) != 0) {
        npc->faceX = in.g2add();
        npc->faceY = in.g2();
    }
}

} // namespace

void PeoplePackets::readPlayers(Packet& in, int length) {
    Lists lists;
    in.accessBits();
    readSelf(in, lists);
    readKnown(in, PlayerList::players, PlayerList::ids, PlayerList::size, lists, "gppov1");
    readNewPlayers(in, length, lists);
    in.accessBytes();
    for (const int id : lists.withDetails) readPlayerDetails(in, id);
    for (const int id : lists.gone) {
        Ref<Player>& player = PlayerList::players[id];
        if (player->lastSeenLoop == client::loop) continue;  // came again
        if (player->soundRadius > 0) AreaSoundManager::remove(player);
        player = nullptr;
    }
    checkAll(in, length, PlayerList::players, PlayerList::ids, PlayerList::size, "gpp");
}

void PeoplePackets::readNpcs(Packet& in, int length) {
    Lists lists;
    in.accessBits();
    readKnown(in, NpcList::npcs, NpcList::ids, NpcList::size, lists, "gnpov1");
    readNewNpcs(in, length, lists);
    in.accessBytes();
    for (const int id : lists.withDetails) readNpcDetails(in, NpcList::npcs[id]);
    for (const int id : lists.gone) {
        Ref<Npc>& npc = NpcList::npcs[id];
        if (npc->lastSeenLoop == client::loop) continue;  // came again
        if (npc->type->hasAreaSound()) AreaSoundManager::remove(npc);
        npc->type = nullptr;
        npc = nullptr;
    }
    checkAll(in, length, NpcList::npcs, NpcList::ids, NpcList::size, "gnp");
}

} // namespace rt4
