#ifndef RT4_PLAYERLIST_H
#define RT4_PLAYERLIST_H

#include "core/Array.h"
#include "core/Owned.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Buffer;
class Player;

class PlayerList {
public:
    static UniqueArray<Owned<Buffer>> appearanceCache;  // what the server told of each last
    static UniqueArray<Ref<Player>> players;          // the user is at 2047
    static UniqueArray<int> ids;                      // of the others around; the first "size"
    static Ref<Player> self;
    static int selfId;  // the server's
    static int size;
    static UniqueArray<Text> titlesBefore, titlesAfter;  // the name; missing if there are none

    static void update();
    static void clear();
    static Ref<Player> withServerId(int id);  // may be null
    static void setTitle(UniqueArray<Text>& titles, int which, const Text& title);
};

} // namespace rt4

#endif
