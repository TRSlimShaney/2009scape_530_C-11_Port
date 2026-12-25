#include "world/PlayerList.h"

#include "core/Buffer.h"
#include "core/JagString.h"
#include "world/NpcList.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "jvm/JavaExternals.h"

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

void PlayerList::clinit() {
    appearanceCache = JArray<Ref<Buffer>>(2048);
    players = JArray<Ref<Player>>(2048);
    ids = JArray<int>(2048);
    nameSlotCounts = JArray<int>{1, 4};
}

} // namespace rt4
