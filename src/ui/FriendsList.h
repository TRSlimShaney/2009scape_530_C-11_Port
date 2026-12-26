#ifndef RT4_FRIENDSLIST_H
#define RT4_FRIENDSLIST_H

#include <cstdint>
#include <vector>

#include "core/Text.h"

namespace rt4 {

// Names are also given as keys: see Text::toBase37.
class FriendsList {
public:
    struct Friend {
        int64_t key = 0;
        Text name, worldName;
        int world = 0;  // 0 if they aren't online
        int rank = 0;   // in the user's clan
        bool sameGame = false;
    };
    static std::vector<Friend> all;
    static int state;  // 0 as long as the server has no list, 1 while it comes, 2 when it's there
    static int transmitAt;

    static const Friend* at(int index);  // null if there is none, or no list yet
    static int indexOf(const Text& name);
    static bool contains(const Text& name);  // or the user
    static const Friend* find(int64_t key);

    // Asked by the user
    static void add(int64_t key);
    static void remove(int64_t key);
    static void setRank(const Text& name, int rank);
    // From the server
    static void update(const Friend& update);
};

} // namespace rt4

#endif
