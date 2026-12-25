#include "rt4/PlayerList.h"

#include "rt4/Buffer.h"
#include "rt4/JagString.h"
#include "rt4/NpcList.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::Ref<Buffer> > PlayerList::appearanceCache;
jvm::JArray<jvm::Ref<Player> > PlayerList::players;
jvm::JArray<int> PlayerList::ids;
jvm::JArray<int> PlayerList::nameSlotCounts;
jvm::Ref<Player> PlayerList::self;
int PlayerList::selfId = -1;
int PlayerList::size = 0;
jvm::JArray<jvm::Ref<JagString> > PlayerList::playerNames;
jvm::JArray<jvm::Ref<JagString> > PlayerList::playerNames2;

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
        jvm::Ref<Player> player = players[playerId];
        if (player != nullptr) {
            NpcList::processEntity(player->getSize(), player);
        }
    }
}

// static initializers, in Java's textual order
void PlayerList::clinit() {
    appearanceCache = jvm::JArray<jvm::Ref<Buffer> >(2048);
    players = jvm::JArray<jvm::Ref<Player> >(2048);
    ids = jvm::JArray<int>(2048);
    nameSlotCounts = jvm::JArray<int>{1, 4};
}

} // namespace rt4
