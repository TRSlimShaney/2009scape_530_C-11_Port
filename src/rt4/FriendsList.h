#ifndef RT4_FRIENDSLIST_H
#define RT4_FRIENDSLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class FriendsList : public jvm::JObject {
public:
    static jvm::JArray<int64_t> encodedUsernames;
    static jvm::JArray<jvm::Ref<JagString> > worldNames;
    static jvm::JArray<int> ranks;
    static jvm::JArray<int> worlds;
    static jvm::JArray<jvm::Ref<JagString> > usernames;
    static jvm::JArray<bool> sameGame;
    static int transmitAt;
    static int state;
    static int size;

    FriendsList();
    virtual ~FriendsList();

    static bool contains(jvm::Ref<JagString> username);
    static void add(int64_t encodedUsername);
    static void remove(int64_t encodedUsername);
    static void setRank(jvm::Ref<JagString> username, int rank);
    static int indexOf(jvm::Ref<JagString> username);

    static void clinit();
};

} // namespace rt4

#endif
