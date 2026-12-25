#include "world/PlayerList.h"

#include "core/Buffer.h"
#include "core/Text.h"
#include "world/NpcList.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<Ref<Buffer>> PlayerList::appearanceCache = JArray<Ref<Buffer>>(2048);
JArray<Ref<Player>> PlayerList::players = JArray<Ref<Player>>(2048);
JArray<int> PlayerList::ids = JArray<int>(2048);
JArray<int> PlayerList::nameSlotCounts = JArray<int>{1, 4};
Ref<Player> PlayerList::self;
int PlayerList::selfId = -1;
int PlayerList::size = 0;
JArray<Text> PlayerList::playerNames;
JArray<Text> PlayerList::playerNames2;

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

} // namespace rt4
