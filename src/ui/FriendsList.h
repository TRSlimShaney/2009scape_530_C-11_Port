#ifndef RT4_FRIENDSLIST_H
#define RT4_FRIENDSLIST_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class FriendsList {
public:
    static Array<int64_t> encodedUsernames;
    static Array<Text> worldNames;
    static Array<int> ranks;
    static Array<int> worlds;
    static Array<Text> usernames;
    static Array<bool> sameGame;
    static int transmitAt;
    static int state;
    static int size;

    static bool contains(Text username);
    static void add(int64_t encodedUsername);
    static void remove(int64_t encodedUsername);
    static void setRank(Text username, int rank);
    static int indexOf(Text username);
};

} // namespace rt4

#endif
