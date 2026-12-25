#ifndef RT4_PLAYERLIST_H
#define RT4_PLAYERLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class JagString;
class Player;

class PlayerList : public jvm::JObject {
public:
    static jvm::JArray<jvm::Ref<Buffer> > appearanceCache;
    static jvm::JArray<jvm::Ref<Player> > players;
    static jvm::JArray<int> ids;
    static jvm::JArray<int> nameSlotCounts;
    static jvm::Ref<Player> self;
    static int selfId;
    static int size;
    static jvm::JArray<jvm::Ref<JagString> > playerNames;
    static jvm::JArray<jvm::Ref<JagString> > playerNames2;

    PlayerList();
    virtual ~PlayerList();

    static void processAllPlayers();

    static void clinit();
};

} // namespace rt4

#endif
