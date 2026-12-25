#ifndef RT4_FRIENDSLIST_H
#define RT4_FRIENDSLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class FriendsList : public jvm::JObject {
public:
    static JArray<int64_t> encodedUsernames;
    static JArray<Ref<JagString>> worldNames;
    static JArray<int> ranks;
    static JArray<int> worlds;
    static JArray<Ref<JagString>> usernames;
    static JArray<bool> sameGame;
    static int transmitAt;
    static int state;
    static int size;

    FriendsList();
    virtual ~FriendsList();

    static bool contains(Ref<JagString> username);
    static void add(int64_t encodedUsername);
    static void remove(int64_t encodedUsername);
    static void setRank(Ref<JagString> username, int rank);
    static int indexOf(Ref<JagString> username);

    static void clinit();
};

} // namespace rt4

#endif
