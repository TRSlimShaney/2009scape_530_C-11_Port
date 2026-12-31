#ifndef RT4_PLAYERLIST_H
#define RT4_PLAYERLIST_H

#include "core/Array.h"
#include "core/Buffer.h"
#include "core/Owned.h"
#include "core/Text.h"
#include "core/UniqueArray.h"
#include "world/Player.h"

namespace rt4 {

class Client;

class PlayerList {
    Client& client_;


public:
    explicit PlayerList(Client& client);

    UniqueArray<Owned<Buffer>> appearanceCache = UniqueArray<Owned<Buffer>>(2048);  // what the server told of each last
    UniqueArray<Ref<Player>> players = UniqueArray<Ref<Player>>(2048);          // the user is at 2047
    UniqueArray<int> ids = UniqueArray<int>(2048);                      // of the others around; the first "size"
    Ref<Player> self;
    int selfId = -1;  // the server's
    int size = 0;
    UniqueArray<Text> titlesBefore, titlesAfter;  // the name; missing if there are none

    void update();
    void clear();
    Ref<Player> withServerId(int id);  // may be null
    void setTitle(UniqueArray<Text>& titles, int which, const Text& title);
};

} // namespace rt4

#endif
