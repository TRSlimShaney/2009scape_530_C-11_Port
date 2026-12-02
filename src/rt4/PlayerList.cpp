// rt4/PlayerList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- PlayerList ------------------------------------------------------------

jvm::JArray<jvm::Ref<Buffer> > PlayerList::appearanceCache;
jvm::JArray<jvm::Ref<Player> > PlayerList::players;
jvm::JArray<jint> PlayerList::ids;
jvm::JArray<jint> PlayerList::nameSlotCounts;
jvm::Ref<Player> PlayerList::self;
jint PlayerList::selfId = -1;
jint PlayerList::size = 0;
jvm::JArray<jvm::Ref<JagString> > PlayerList::playerNames;
jvm::JArray<jvm::Ref<JagString> > PlayerList::playerNames2;

PlayerList::PlayerList() {
}

PlayerList::~PlayerList() {
}

// client!fk.b (I)V
void PlayerList::processAllPlayers() {
    for (jint i = -1; i < PlayerList::size; i++) {
        jint playerId = 0;
        if (i == -1) {
            playerId = 2047;
        } else {
            playerId = PlayerList::ids[i];
        }
        jvm::Ref<Player> player = PlayerList::players[playerId];
        if (player != nullptr) {
            NpcList::processEntity(player->getSize(), player);
        }
    }
}

// static initializers, in Java's textual order
void PlayerList::clinit() {
    appearanceCache = jvm::JArray<jvm::Ref<Buffer> >(2048);
    players = jvm::JArray<jvm::Ref<Player> >(2048);
    ids = jvm::JArray<jint>(2048);
    nameSlotCounts = jvm::JArray<jint>{1, 4};
}


} // namespace rt4
