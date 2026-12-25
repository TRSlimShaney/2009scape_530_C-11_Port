#ifndef RT4_CLANCHAT_H
#define RT4_CLANCHAT_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class ClanMember;

class ClanChat {
public:
    static int transmitAt;
    static int8_t rank;
    static int8_t minKick;
    static Text owner;
    static Text name;
    static int size;
    static JArray<Ref<ClanMember>> members;

    static void leave();
    static void join(int64_t encodedUsername);
    static void kick(Text username);
};

} // namespace rt4

#endif
