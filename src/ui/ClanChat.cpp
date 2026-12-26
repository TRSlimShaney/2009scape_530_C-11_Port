#include "ui/ClanChat.h"

#include <algorithm>

#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/InterfaceList.h"
#include "world/Player.h"

namespace rt4 {

Text ClanChat::name;
Text ClanChat::owner;
std::vector<ClanChat::Member> ClanChat::members;
int8_t ClanChat::rank;
int8_t ClanChat::minKick;
int ClanChat::transmitAt = 0;

namespace {

const size_t MAX_SIZE = 100;

void send(int opcode, int64_t key) {
    Protocol::outboundBuffer->p1isaac(opcode);
    Protocol::outboundBuffer->p8(key);
}

bool isBefore(const ClanChat::Member& a, const ClanChat::Member& b) { return a.name.compare(b.name) < 0; }

} // namespace

const ClanChat::Member* ClanChat::at(int index) { return name != nullptr && index >= 0 && index < (int)members.size() ? &members[index] : nullptr; }

const ClanChat::Member* ClanChat::find(int64_t key) {
    for (const Member& member : members) {
        if (member.key == key) return &member;
    }
    return nullptr;
}

void ClanChat::leave() { send(ClientProt::CLAN_JOINCHAT_LEAVECHAT, 0); }

void ClanChat::join(int64_t ownerKey) {
    if (ownerKey != 0) send(ClientProt::CLAN_JOINCHAT_LEAVECHAT, ownerKey);
}

void ClanChat::kick(const Text& name) {
    const int64_t key = name.toBase37();
    if (key != 0 && find(key) != nullptr) send(ClientProt::CLAN_KICKUSER, key);
}

void ClanChat::clear() {
    name = nullptr;
    members.clear();
}

void ClanChat::setMembers(const std::vector<Member>& newMembers) {
    members = newMembers;
    for (const Member& member : members) {
        if (member.key == Player::name37) rank = member.rank;
    }
    std::stable_sort(members.begin(), members.end(), isBefore);
}

void ClanChat::removeMember(int64_t key, int world) {
    if (members.empty()) return;
    const auto member = std::find_if(members.begin(), members.end(), [=](const Member& one) { return one.key == key && one.world == world; });
    if (member != members.end()) members.erase(member);
    transmitAt = InterfaceList::transmitTimer;
}

void ClanChat::updateMember(const Member& member) {
    if (name == nullptr) return;
    const auto place = std::upper_bound(members.begin(), members.end(), member, isBefore);
    if (place != members.begin() && !isBefore(place[-1], member)) {
        const int64_t key = place[-1].key;
        place[-1] = member;
        place[-1].key = key;
    } else {
        if (members.size() >= MAX_SIZE) return;
        members.insert(place, member);
    }
    if (member.key == Player::name37) rank = member.rank;
    transmitAt = InterfaceList::transmitTimer;
}

} // namespace rt4
