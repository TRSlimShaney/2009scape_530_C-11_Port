#include "ui/OverheadChat.h"

#include "core/Text.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int> OverheadChat::COLORS = JArray<int>{16776960, 16711680, 65280, 65535, 16711935, 16777215};
constexpr int OverheadChat::CAPACITY;
JArray<int> OverheadChat::textHalfWidths = JArray<int>(50);
JArray<int> OverheadChat::textHeights = JArray<int>(50);
JArray<int> OverheadChat::effects = JArray<int>(50);
JArray<int> OverheadChat::loops = JArray<int>(50);
JArray<int> OverheadChat::colors = JArray<int>(50);
JArray<int> OverheadChat::screenY = JArray<int>(50);
JArray<int> OverheadChat::screenX = JArray<int>(50);
JArray<Text> OverheadChat::messages = JArray<Text>(50);
int OverheadChat::size = 0;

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

} // namespace rt4
