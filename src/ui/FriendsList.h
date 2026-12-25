#ifndef RT4_FRIENDSLIST_H
#define RT4_FRIENDSLIST_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class FriendsList {
public:
    static JArray<int64_t> encodedUsernames;
    static JArray<Text> worldNames;
    static JArray<int> ranks;
    static JArray<int> worlds;
    static JArray<Text> usernames;
    static JArray<bool> sameGame;
    static int transmitAt;
    static int state;
    static int size;

    static bool contains(Text username);
    static void add(int64_t encodedUsername);
    static void remove(int64_t encodedUsername);
    static void setRank(Text username, int rank);
    static int indexOf(Text username);

    static void clinit();
};

} // namespace rt4

#endif
