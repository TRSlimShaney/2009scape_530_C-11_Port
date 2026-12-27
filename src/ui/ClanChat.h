#ifndef RT4_CLANCHAT_H
#define RT4_CLANCHAT_H

#include <cstdint>
#include <vector>

#include "core/Text.h"

namespace rt4 {

class Client;

// The channel the user is in. Keys are names, too: see Text::toBase37.
class ClanChat {
    Client& client_;


public:
    explicit ClanChat(Client& client) : client_(client) {}

    struct Member {
        int64_t key = 0;
        Text name, worldName;
        int world = 0;
        int8_t rank = 0;
    };
    Text name, owner;  // missing if the user isn't in one
    std::vector<Member> members;  // by name
    int8_t rank = 0;     // the user's
    int8_t minKick = 0;  // the rank it takes
    int transmitAt = 0;

    const Member* at(int index);  // null if there is none
    const Member* find(int64_t key);

    // Asked by the user
    void leave();
    void join(int64_t ownerKey);
    void kick(const Text& name);
    // From the server
    void clear();
    void setMembers(const std::vector<Member>& newMembers);
    void removeMember(int64_t key, int world);
    void updateMember(const Member& member);
};

} // namespace rt4

#endif
