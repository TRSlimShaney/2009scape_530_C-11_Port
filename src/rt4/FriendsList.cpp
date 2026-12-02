// rt4/FriendsList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/FriendsList.h"

#include "rt4/Base37.h"
#include "rt4/Buffer.h"
#include "rt4/Chat.h"
#include "rt4/ClientProt.h"
#include "rt4/IgnoreList.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/LocalizedText.h"
#include "rt4/LoginManager.h"
#include "rt4/Packet.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/Protocol.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FriendsList -----------------------------------------------------------

jvm::JArray<jlong> FriendsList::encodedUsernames;
jvm::JArray<jvm::Ref<JagString> > FriendsList::worldNames;
jvm::JArray<jint> FriendsList::ranks;
jvm::JArray<jint> FriendsList::worlds;
jvm::JArray<jvm::Ref<JagString> > FriendsList::usernames;
jvm::JArray<jboolean> FriendsList::sameGame;
jint FriendsList::transmitAt = 0;
jint FriendsList::state = 0;
jint FriendsList::size = 0;

FriendsList::FriendsList() {
}

FriendsList::~FriendsList() {
}

// client!hj.a (Lclient!na;B)Z
jboolean FriendsList::contains(jvm::Ref<JagString> username) {
    if (username == nullptr) {
        return false;
    }
    for (jint i = 0; i < FriendsList::size; i++) {
        if (username->equalsIgnoreCase(FriendsList::usernames[i])) {
            return true;
        }
    }
    return username->equalsIgnoreCase(PlayerList::self->username);
}

// client!fb.a (JB)V
void FriendsList::add(jlong encodedUsername) {
    if (encodedUsername == INT64_C(0)) {
        return;
    }
    if ((FriendsList::size >= 100 && !LoginManager::playerMember) || (FriendsList::size >= 200)) {
        Chat::add(JagString::EMPTY, 0, LocalizedText::FRIENDLISTFULL);
        return;
    }
    jvm::Ref<JagString> name = Base37::decode37(encodedUsername)->toTitleCase();
    jint i = 0;
    for (i = 0; i < FriendsList::size; i++) {
        if (FriendsList::encodedUsernames[i] == encodedUsername) {
            Chat::add(JagString::EMPTY, 0, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{name, LocalizedText::FRIENDLISTDUPE}));
            return;
        }
    }
    for (i = 0; i < IgnoreList::size; i++) {
        if (encodedUsername == IgnoreList::encodedUsernames[i]) {
            Chat::add(JagString::EMPTY, 0, JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{LocalizedText::REMOVESOCIAL1, name, LocalizedText::REMOVEIGNORE}));
            return;
        }
    }
    if (name->strEquals(PlayerList::self->username)) {
        Chat::add(JagString::EMPTY, 0, LocalizedText::FRIENDCANTADDSELF);
        return;
    }
    FriendsList::usernames[FriendsList::size] = name;
    FriendsList::encodedUsernames[FriendsList::size] = encodedUsername;
    FriendsList::worlds[FriendsList::size] = 0;
    FriendsList::worldNames[FriendsList::size] = JagString::EMPTY;
    FriendsList::ranks[FriendsList::size] = 0;
    FriendsList::sameGame[FriendsList::size] = false;
    FriendsList::size++;
    FriendsList::transmitAt = InterfaceList::transmitTimer;
    Protocol::outboundBuffer->p1isaac(ClientProt::FRIENDLIST_ADD);
    Protocol::outboundBuffer->p8(encodedUsername);
}

// client!pi.a (JI)V
void FriendsList::remove(jlong encodedUsername) {
    if (encodedUsername == INT64_C(0)) {
        return;
    }
    for (jint i = 0; i < FriendsList::size; i++) {
        if (FriendsList::encodedUsernames[i] == encodedUsername) {
            FriendsList::size--;
            for (jint j = i; j < FriendsList::size; j++) {
                FriendsList::usernames[j] = FriendsList::usernames[j + 1];
                FriendsList::worlds[j] = FriendsList::worlds[j + 1];
                FriendsList::worldNames[j] = FriendsList::worldNames[j + 1];
                FriendsList::encodedUsernames[j] = FriendsList::encodedUsernames[j + 1];
                FriendsList::ranks[j] = FriendsList::ranks[j + 1];
                FriendsList::sameGame[j] = FriendsList::sameGame[j + 1];
            }
            FriendsList::transmitAt = InterfaceList::transmitTimer;
            Protocol::outboundBuffer->p1isaac(ClientProt::FRIENDLIST_DEL);
            Protocol::outboundBuffer->p8(encodedUsername);
            break;
        }
    }
}

// client!ni.a (ILclient!na;I)V
void FriendsList::setRank(jvm::Ref<JagString> username, jint rank) {
    Protocol::outboundBuffer->p1isaac(ClientProt::FRIEND_SETRANK);
    Protocol::outboundBuffer->p1add(rank);
    Protocol::outboundBuffer->p8(username->encode37());
}

// client!ac.a (Lclient!na;I)I
jint FriendsList::indexOf(jvm::Ref<JagString> username) {
    if (username == nullptr) {
        return -1;
    }
    for (jint i = 0; i < FriendsList::size; i++) {
        if (username->equalsIgnoreCase(FriendsList::usernames[i])) {
            return i;
        }
    }
    return -1;
}

// static initializers, in Java's textual order
void FriendsList::clinit() {
    encodedUsernames = jvm::JArray<jlong>(200);
    worldNames = jvm::JArray<jvm::Ref<JagString> >(200);
    ranks = jvm::JArray<jint>(200);
    worlds = jvm::JArray<jint>(200);
    usernames = jvm::JArray<jvm::Ref<JagString> >(200);
    sameGame = jvm::JArray<jboolean>(200);
}


} // namespace rt4
