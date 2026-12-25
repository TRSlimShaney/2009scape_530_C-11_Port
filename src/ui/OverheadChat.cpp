#include "ui/OverheadChat.h"

#include "core/Text.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathingEntity.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Array<int> OverheadChat::COLORS = Array<int>{16776960, 16711680, 65280, 65535, 16711935, 16777215};
constexpr int OverheadChat::CAPACITY;
Array<int> OverheadChat::textHalfWidths = Array<int>(50);
Array<int> OverheadChat::textHeights = Array<int>(50);
Array<int> OverheadChat::effects = Array<int>(50);
Array<int> OverheadChat::loops = Array<int>(50);
Array<int> OverheadChat::colors = Array<int>(50);
Array<int> OverheadChat::screenY = Array<int>(50);
Array<int> OverheadChat::screenX = Array<int>(50);
Array<Text> OverheadChat::messages = Array<Text>(50);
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
