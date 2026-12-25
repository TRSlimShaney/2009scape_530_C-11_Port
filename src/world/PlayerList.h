#ifndef RT4_PLAYERLIST_H
#define RT4_PLAYERLIST_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Player;

class PlayerList {
public:
    static Array<Ref<Buffer>> appearanceCache;
    static Array<Ref<Player>> players;
    static Array<int> ids;
    static Array<int> nameSlotCounts;
    static Ref<Player> self;
    static int selfId;
    static int size;
    static Array<Text> playerNames;
    static Array<Text> playerNames2;

    static void processAllPlayers();
};

} // namespace rt4

#endif
