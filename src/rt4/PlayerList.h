#ifndef RT4_PLAYERLIST_H
#define RT4_PLAYERLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class JagString;
class Player;

class PlayerList : public jvm::JObject {
public:
    static JArray<Ref<Buffer>> appearanceCache;
    static JArray<Ref<Player>> players;
    static JArray<int> ids;
    static JArray<int> nameSlotCounts;
    static Ref<Player> self;
    static int selfId;
    static int size;
    static JArray<Ref<JagString>> playerNames;
    static JArray<Ref<JagString>> playerNames2;

    PlayerList();
    virtual ~PlayerList();

    static void processAllPlayers();

    static void clinit();
};

} // namespace rt4

#endif
