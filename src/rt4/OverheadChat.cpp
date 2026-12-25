#include "rt4/OverheadChat.h"

#include "rt4/JagString.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/PathingEntity.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

JArray<int> OverheadChat::COLORS;
constexpr int OverheadChat::CAPACITY;
JArray<int> OverheadChat::textHalfWidths;
JArray<int> OverheadChat::textHeights;
JArray<int> OverheadChat::effects;
JArray<int> OverheadChat::loops;
JArray<int> OverheadChat::colors;
JArray<int> OverheadChat::screenY;
JArray<int> OverheadChat::screenX;
JArray<Ref<JagString>> OverheadChat::messages;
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
        Ref<Player> player = PlayerList::players[id];
        if (player != nullptr && player->chatLoops > 0) {
            player->chatLoops--;
            if (player->chatLoops == 0) {
                player->chatMessage = nullptr;
            }
        }
    }
    for (i = 0; i < NpcList::size; i++) {
        int id = NpcList::ids[i];
        Ref<Npc> npc = NpcList::npcs[id];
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
    COLORS = JArray<int>{16776960, 16711680, 65280, 65535, 16711935, 16777215};
    textHalfWidths = JArray<int>(50);
    textHeights = JArray<int>(50);
    effects = JArray<int>(50);
    loops = JArray<int>(50);
    colors = JArray<int>(50);
    screenY = JArray<int>(50);
    screenX = JArray<int>(50);
    messages = JArray<Ref<JagString>>(50);
}

} // namespace rt4
