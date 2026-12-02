// rt4/ClanChat.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- ClanChat --------------------------------------------------------------

jint ClanChat::transmitAt = 0;
jbyte ClanChat::rank;
jbyte ClanChat::minKick;
jvm::Ref<JagString> ClanChat::owner;
jvm::Ref<JagString> ClanChat::name;
jint ClanChat::size;
jvm::JArray<jvm::Ref<ClanMember> > ClanChat::members;

ClanChat::ClanChat() {
}

ClanChat::~ClanChat() {
}

// client!kh.b (I)V
void ClanChat::leave() {
    Protocol::outboundBuffer->p1isaac(ClientProt::CLAN_JOINCHAT_LEAVECHAT);
    Protocol::outboundBuffer->p8(INT64_C(0));
}

// client!mf.a (JI)V
void ClanChat::join(jlong encodedUsername) {
    if ((jlong)0 != encodedUsername) {
        Protocol::outboundBuffer->p1isaac(ClientProt::CLAN_JOINCHAT_LEAVECHAT);
        Protocol::outboundBuffer->p8(encodedUsername);
    }
}

// client!od.a (ILclient!na;)V
void ClanChat::kick(jvm::Ref<JagString> username) {
    if (ClanChat::members == nullptr) {
        return;
    }
    jlong encodedName = username->encode37();
    jint i = 0;
    if (encodedName == INT64_C(0)) {
        return;
    }
    while (ClanChat::members.length() > i && ClanChat::members[i]->key != encodedName) {
        i++;
    }
    if (i < ClanChat::members.length() && ClanChat::members[i] != nullptr) {
        Protocol::outboundBuffer->p1isaac(ClientProt::CLAN_KICKUSER);
        Protocol::outboundBuffer->p8(ClanChat::members[i]->key);
    }
}


} // namespace rt4
