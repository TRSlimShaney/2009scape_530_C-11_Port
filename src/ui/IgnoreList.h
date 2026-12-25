#ifndef RT4_IGNORELIST_H
#define RT4_IGNORELIST_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class IgnoreList {
public:
    static JArray<int64_t> encodedUsernames;
    static JArray<Text> usernames;
    static int size;

    static bool contains(Text username);
    static void add(int64_t encodedUsername);
    static void remove(int64_t encodedUsername);

    static void clinit();
};

} // namespace rt4

#endif
