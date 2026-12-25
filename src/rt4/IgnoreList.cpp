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

jvm::JArray<int64_t> IgnoreList::encodedUsernames;
jvm::JArray<jvm::Ref<JagString> > IgnoreList::usernames;
int IgnoreList::size = 0;

IgnoreList::IgnoreList() {
}

IgnoreList::~IgnoreList() {
}

bool IgnoreList::contains(jvm::Ref<JagString> username) {
    if (username == nullptr) {
        return false;
    }
    for (int i = 0; i < size; i++) {
        if (username->equalsIgnoreCase(usernames[i])) {
            return true;
        }
    }
    return false;
}

void IgnoreList::add(int64_t encodedUsername) {
    if (encodedUsername == INT64_C(0)) {
        return;
    }
    if (size >= 100) {
        Chat::add(JagString::EMPTY, 0, LocalizedText::IGNORELISTFULL);
        return;
    }
    jvm::Ref<JagString> name = Base37::decode37(encodedUsername)->toTitleCase();
    int i = 0;
    for (i = 0; i < size; i++) {
        if (encodedUsernames[i] == encodedUsername) {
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
    encodedUsernames[size] = encodedUsername;
    [&]() -> jvm::Ref<JagString> { jvm::JArray<jvm::Ref<JagString> > seq1 = usernames; int seq2 = size++; return seq1[seq2] = Base37::decode37(encodedUsername); }();
    FriendsList::transmitAt = InterfaceList::transmitTimer;
    Protocol::outboundBuffer->p1isaac(ClientProt::IGNORELIST_ADD);
    Protocol::outboundBuffer->p8(encodedUsername);
}

void IgnoreList::remove(int64_t encodedUsername) {
    if (encodedUsername == INT64_C(0)) {
        return;
    }
    for (int i = 0; i < size; i++) {
        if (encodedUsernames[i] == encodedUsername) {
            size--;
            for (int j = i; j < size; j++) {
                encodedUsernames[j] = encodedUsernames[j + 1];
                usernames[j] = usernames[j + 1];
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
    encodedUsernames = jvm::JArray<int64_t>(100);
    usernames = jvm::JArray<jvm::Ref<JagString> >(100);
}

} // namespace rt4
