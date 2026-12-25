#ifndef RT4_IGNORELIST_H
#define RT4_IGNORELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;

class IgnoreList : public jvm::JObject {
public:
    static JArray<int64_t> encodedUsernames;
    static JArray<Ref<JagString>> usernames;
    static int size;

    IgnoreList();
    virtual ~IgnoreList();

    static bool contains(Ref<JagString> username);
    static void add(int64_t encodedUsername);
    static void remove(int64_t encodedUsername);

    static void clinit();
};

} // namespace rt4

#endif
