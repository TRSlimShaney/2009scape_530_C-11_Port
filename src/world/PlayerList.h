#ifndef RT4_PLAYERLIST_H
#define RT4_PLAYERLIST_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Player;

class PlayerList {
public:
    static JArray<Ref<Buffer>> appearanceCache;
    static JArray<Ref<Player>> players;
    static JArray<int> ids;
    static JArray<int> nameSlotCounts;
    static Ref<Player> self;
    static int selfId;
    static int size;
    static JArray<Text> playerNames;
    static JArray<Text> playerNames2;

    static void processAllPlayers();

    static void clinit();
};

} // namespace rt4

#endif
