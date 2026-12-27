#ifndef RT4_FRIENDSLIST_H
#define RT4_FRIENDSLIST_H

#include <cstdint>
#include <vector>

#include "core/Text.h"

namespace rt4 {

class Client;

// Names are also given as keys: see Text::toBase37.
class FriendsList {
    Client& client_;


public:
    explicit FriendsList(Client& client) : client_(client) {}

    struct Friend {
        int64_t key = 0;
        Text name, worldName;
        int world = 0;  // 0 if they aren't online
        int rank = 0;   // in the user's clan
        bool sameGame = false;
    };
    std::vector<Friend> all;
    int state = 0;  // 0 as long as the server has no list, 1 while it comes, 2 when it's there
    int transmitAt = 0;

    const Friend* at(int index);  // null if there is none, or no list yet
    int indexOf(const Text& name);
    bool contains(const Text& name);  // or the user
    const Friend* find(int64_t key);

    // Asked by the user
    void add(int64_t key);
    void remove(int64_t key);
    void setRank(const Text& name, int rank);
    // From the server
    void update(const Friend& update);
};

} // namespace rt4

#endif
