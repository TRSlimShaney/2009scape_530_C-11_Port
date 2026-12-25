#include "rt4/ClanChat.h"

#include "rt4/Buffer.h"
#include "rt4/ClanMember.h"
#include "rt4/ClientProt.h"
#include "rt4/JagString.h"
#include "rt4/Node.h"
#include "rt4/Packet.h"
#include "rt4/Protocol.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int ClanChat::transmitAt = 0;
int8_t ClanChat::rank;
int8_t ClanChat::minKick;
jvm::Ref<JagString> ClanChat::owner;
jvm::Ref<JagString> ClanChat::name;
int ClanChat::size;
jvm::JArray<jvm::Ref<ClanMember> > ClanChat::members;

ClanChat::ClanChat() {
}

ClanChat::~ClanChat() {
}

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

void ClanChat::kick(jvm::Ref<JagString> username) {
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
