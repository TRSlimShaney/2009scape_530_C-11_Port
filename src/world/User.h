#ifndef RT4_USER_H
#define RT4_USER_H

#include <cstdint>

#include "core/Object.h"
#include "core/Owned.h"
#include "core/Text.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Client;
class HostName;
class PlayerAppearance;

// The one who plays, as far as the server tells of them alone. PlayerList::self is their Player.
class User {
    Client& client_;

public:
    explicit User(Client& client);
    ~User();

    // What to do with other players
    UniqueArray<Text> options = UniqueArray<Text>(8);
    UniqueArray<int> cursors = UniqueArray<int>(8);
    UniqueArray<bool> secondaryOptions = UniqueArray<bool>(8);

    Text password = "";
    Text usernameInput = "";
    int inTutorialIsland = 0;
    int plane = 0;
    int runEnergy = 0;
    int weight = 0;
    int worldId = -1;
    int rebootTimer = 0;
    int64_t name37 = 0;
    Ref<HostName> lastLogin;  // from which computer

    const Owned<PlayerAppearance> defaultAppearance;  // on the page where it is chosen

    void setTutorialIsland();
};

} // namespace rt4

#endif
