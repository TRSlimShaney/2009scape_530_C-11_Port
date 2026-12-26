#ifndef RT4_CLANCHAT_H
#define RT4_CLANCHAT_H

#include <cstdint>
#include <vector>

#include "core/Text.h"

namespace rt4 {

// The channel the user is in. Keys are names, too: see Text::toBase37.
class ClanChat {
public:
    struct Member {
        int64_t key = 0;
        Text name, worldName;
        int world = 0;
        int8_t rank = 0;
    };
    static Text name, owner;  // missing if the user isn't in one
    static std::vector<Member> members;  // by name
    static int8_t rank;     // the user's
    static int8_t minKick;  // the rank it takes
    static int transmitAt;

    static const Member* at(int index);  // null if there is none
    static const Member* find(int64_t key);

    // Asked by the user
    static void leave();
    static void join(int64_t ownerKey);
    static void kick(const Text& name);
    // From the server
    static void clear();
    static void setMembers(const std::vector<Member>& newMembers);
    static void removeMember(int64_t key, int world);
    static void updateMember(const Member& member);
};

} // namespace rt4

#endif
