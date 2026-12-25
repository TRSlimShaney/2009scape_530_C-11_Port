#include "rt4/OverheadChat.h"

#include "rt4/JagString.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> OverheadChat::COLORS;
constexpr int OverheadChat::CAPACITY;
jvm::JArray<int> OverheadChat::textHalfWidths;
jvm::JArray<int> OverheadChat::textHeights;
jvm::JArray<int> OverheadChat::effects;
jvm::JArray<int> OverheadChat::loops;
jvm::JArray<int> OverheadChat::colors;
jvm::JArray<int> OverheadChat::screenY;
jvm::JArray<int> OverheadChat::screenX;
jvm::JArray<jvm::Ref<JagString> > OverheadChat::messages;
int OverheadChat::size = 0;

OverheadChat::OverheadChat() {
}

OverheadChat::~OverheadChat() {
}

void OverheadChat::loop() {
    int i = 0;
    for (i = -1; i < PlayerList::size; i++) {
        int id = 0;
        if (i == -1) {
            id = 2047;
        } else {
            id = PlayerList::ids[i];
        }
        jvm::Ref<Player> player = PlayerList::players[id];
        if (player != nullptr && player->chatLoops > 0) {
            player->chatLoops--;
            if (player->chatLoops == 0) {
                player->chatMessage = nullptr;
            }
        }
    }
    for (i = 0; i < NpcList::size; i++) {
        int id = NpcList::ids[i];
        jvm::Ref<Npc> npc = NpcList::npcs[id];
        if (npc != nullptr && npc->chatLoops > 0) {
            npc->chatLoops--;
            if (npc->chatLoops == 0) {
                npc->chatMessage = nullptr;
            }
        }
    }
}

// static initializers, in Java's textual order
void OverheadChat::clinit() {
    COLORS = jvm::JArray<int>{16776960, 16711680, 65280, 65535, 16711935, 16777215};
    textHalfWidths = jvm::JArray<int>(50);
    textHeights = jvm::JArray<int>(50);
    effects = jvm::JArray<int>(50);
    loops = jvm::JArray<int>(50);
    colors = jvm::JArray<int>(50);
    screenY = jvm::JArray<int>(50);
    screenX = jvm::JArray<int>(50);
    messages = jvm::JArray<jvm::Ref<JagString> >(50);
}

} // namespace rt4
