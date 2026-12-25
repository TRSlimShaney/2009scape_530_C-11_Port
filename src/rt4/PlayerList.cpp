#include "rt4/PlayerList.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/NpcList.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

JArray<Ref<Buffer>> PlayerList::appearanceCache;
JArray<Ref<Player>> PlayerList::players;
JArray<int> PlayerList::ids;
JArray<int> PlayerList::nameSlotCounts;
Ref<Player> PlayerList::self;
int PlayerList::selfId = -1;
int PlayerList::size = 0;
JArray<Ref<JagString>> PlayerList::playerNames;
JArray<Ref<JagString>> PlayerList::playerNames2;

PlayerList::PlayerList() {
}

PlayerList::~PlayerList() {
}

void PlayerList::processAllPlayers() {
    for (int i = -1; i < size; i++) {
        int playerId = 0;
        if (i == -1) {
            playerId = 2047;
        } else {
            playerId = ids[i];
        }
        Ref<Player> player = players[playerId];
        if (player != nullptr) {
            NpcList::processEntity(player->getSize(), player);
        }
    }
}

// static initializers, in Java's textual order
void PlayerList::clinit() {
    appearanceCache = JArray<Ref<Buffer>>(2048);
    players = JArray<Ref<Player>>(2048);
    ids = JArray<int>(2048);
    nameSlotCounts = JArray<int>{1, 4};
}

} // namespace rt4
