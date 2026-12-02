// rt4/IgnoreList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/IgnoreList.h"

#include "rt4/Base37.h"
#include "rt4/Buffer.h"
#include "rt4/Chat.h"
#include "rt4/ClientProt.h"
#include "rt4/FriendsList.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/LocalizedText.h"
#include "rt4/Packet.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/Protocol.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- IgnoreList ------------------------------------------------------------

jvm::JArray<jlong> IgnoreList::encodedUsernames;
jvm::JArray<jvm::Ref<JagString> > IgnoreList::usernames;
jint IgnoreList::size = 0;

IgnoreList::IgnoreList() {
}

IgnoreList::~IgnoreList() {
}

// client!te.b (Lclient!na;I)Z
jboolean IgnoreList::contains(jvm::Ref<JagString> username) {
    if (username == nullptr) {
        return false;
    }
    for (jint i = 0; i < IgnoreList::size; i++) {
        if (username->equalsIgnoreCase(IgnoreList::usernames[i])) {
            return true;
        }
    }
    return false;
}

// client!la.a (IJ)V
void IgnoreList::add(jlong encodedUsername) {
    if (encodedUsername == INT64_C(0)) {
        return;
    }
    if (IgnoreList::size >= 100) {
        Chat::add(JagString::EMPTY, 0, LocalizedText::IGNORELISTFULL);
        return;
    }
    jvm::Ref<JagString> name = Base37::decode37(encodedUsername)->toTitleCase();
    jint i = 0;
    for (i = 0; i < IgnoreList::size; i++) {
        if (IgnoreList::encodedUsernames[i] == encodedUsername) {
            Chat::add(JagString::EMPTY, 0, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{name, LocalizedText::IGNORELISTDUPE}));
            return;
        }
    }
    for (i = 0; i < FriendsList::size; i++) {
        if (FriendsList::encodedUsernames[i] == encodedUsername) {
            Chat::add(JagString::EMPTY, 0, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::REMOVESOCIAL2, name, LocalizedText::REMOVEFRIEND}));
            return;
        }
    }
    if (name->strEquals(PlayerList::self->username)) {
        Chat::add(JagString::EMPTY, 0, LocalizedText::IGNORECANTADDSELF);
        return;
    }
    IgnoreList::encodedUsernames[IgnoreList::size] = encodedUsername;
    [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq1 = IgnoreList::usernames; jint seq2 = IgnoreList::size++; return seq1[seq2] = Base37::decode37(encodedUsername); }();
    FriendsList::transmitAt = InterfaceList::transmitTimer;
    Protocol::outboundBuffer->p1isaac(ClientProt::IGNORELIST_ADD);
    Protocol::outboundBuffer->p8(encodedUsername);
}

// client!fh.a (JI)V
void IgnoreList::remove(jlong encodedUsername) {
    if (encodedUsername == INT64_C(0)) {
        return;
    }
    for (jint i = 0; i < IgnoreList::size; i++) {
        if (IgnoreList::encodedUsernames[i] == encodedUsername) {
            IgnoreList::size--;
            for (jint j = i; j < IgnoreList::size; j++) {
                IgnoreList::encodedUsernames[j] = IgnoreList::encodedUsernames[j + 1];
                IgnoreList::usernames[j] = IgnoreList::usernames[j + 1];
            }
            FriendsList::transmitAt = InterfaceList::transmitTimer;
            Protocol::outboundBuffer->p1isaac(ClientProt::IGNORELIST_DEL);
            Protocol::outboundBuffer->p8(encodedUsername);
            break;
        }
    }
}

// static initializers, in Java's textual order
void IgnoreList::clinit() {
    encodedUsernames = jvm::JArray<jlong>(100);
    usernames = jvm::JArray<jvm::Ref<JagString> >(100);
}


} // namespace rt4
