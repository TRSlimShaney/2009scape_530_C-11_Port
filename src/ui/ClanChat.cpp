#include "ui/ClanChat.h"

#include "core/Buffer.h"
#include "core/JagString.h"
#include "core/Node.h"
#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/ClanMember.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

int ClanChat::transmitAt = 0;
int8_t ClanChat::rank;
int8_t ClanChat::minKick;
Ref<JagString> ClanChat::owner;
Ref<JagString> ClanChat::name;
int ClanChat::size;
JArray<Ref<ClanMember>> ClanChat::members;

void ClanChat::leave() {
    Protocol::outboundBuffer->p1isaac(ClientProt::CLAN_JOINCHAT_LEAVECHAT);
    Protocol::outboundBuffer->p8(INT64_C(0));
}

void ClanChat::join(int64_t encodedUsername) {
    if ((int64_t)0 != encodedUsername) {
        Protocol::outboundBuffer->p1isaac(ClientProt::CLAN_JOINCHAT_LEAVECHAT);
        Protocol::outboundBuffer->p8(encodedUsername);
    }
}

void ClanChat::kick(Ref<JagString> username) {
    if (members == nullptr) {
        return;
    }
    int64_t encodedName = username->encode37();
    int i = 0;
    if (encodedName == INT64_C(0)) {
        return;
    }
    while (members.length() > i && ClanChat::members[i]->key != encodedName) {
        i++;
    }
    if (i < members.length() && ClanChat::members[i] != nullptr) {
        Protocol::outboundBuffer->p1isaac(ClientProt::CLAN_KICKUSER);
        Protocol::outboundBuffer->p8(members[i]->key);
    }
}

} // namespace rt4
