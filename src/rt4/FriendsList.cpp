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

jvm::JArray<int64_t> FriendsList::encodedUsernames;
jvm::JArray<jvm::Ref<JagString> > FriendsList::worldNames;
jvm::JArray<int> FriendsList::ranks;
jvm::JArray<int> FriendsList::worlds;
jvm::JArray<jvm::Ref<JagString> > FriendsList::usernames;
jvm::JArray<bool> FriendsList::sameGame;
int FriendsList::transmitAt = 0;
int FriendsList::state = 0;
int FriendsList::size = 0;

FriendsList::FriendsList() {
}

FriendsList::~FriendsList() {
}

bool FriendsList::contains(jvm::Ref<JagString> username) {
    if (username == nullptr) {
        return false;
    }
    for (int i = 0; i < size; i++) {
        if (username->equalsIgnoreCase(usernames[i])) {
            return true;
        }
    }
    return username->equalsIgnoreCase(PlayerList::self->username);
}

void FriendsList::add(int64_t encodedUsername) {
    if (encodedUsername == INT64_C(0)) {
        return;
    }
    if ((size >= 100 && !LoginManager::playerMember) || (size >= 200)) {
        Chat::add(JagString::EMPTY, 0, LocalizedText::FRIENDLISTFULL);
        return;
    }
    jvm::Ref<JagString> name = Base37::decode37(encodedUsername)->toTitleCase();
    int i = 0;
    for (i = 0; i < size; i++) {
        if (encodedUsernames[i] == encodedUsername) {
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
    usernames[size] = name;
    encodedUsernames[size] = encodedUsername;
    worlds[size] = 0;
    worldNames[size] = JagString::EMPTY;
    ranks[size] = 0;
    sameGame[size] = false;
    size++;
    transmitAt = InterfaceList::transmitTimer;
    Protocol::outboundBuffer->p1isaac(ClientProt::FRIENDLIST_ADD);
    Protocol::outboundBuffer->p8(encodedUsername);
}

void FriendsList::remove(int64_t encodedUsername) {
    if (encodedUsername == INT64_C(0)) {
        return;
    }
    for (int i = 0; i < size; i++) {
        if (encodedUsernames[i] == encodedUsername) {
            size--;
            for (int j = i; j < size; j++) {
                usernames[j] = usernames[j + 1];
                worlds[j] = worlds[j + 1];
                worldNames[j] = worldNames[j + 1];
                encodedUsernames[j] = encodedUsernames[j + 1];
                ranks[j] = ranks[j + 1];
                sameGame[j] = sameGame[j + 1];
            }
            transmitAt = InterfaceList::transmitTimer;
            Protocol::outboundBuffer->p1isaac(ClientProt::FRIENDLIST_DEL);
            Protocol::outboundBuffer->p8(encodedUsername);
            break;
        }
    }
}

void FriendsList::setRank(jvm::Ref<JagString> username, int rank) {
    Protocol::outboundBuffer->p1isaac(ClientProt::FRIEND_SETRANK);
    Protocol::outboundBuffer->p1add(rank);
    Protocol::outboundBuffer->p8(username->encode37());
}

int FriendsList::indexOf(jvm::Ref<JagString> username) {
    if (username == nullptr) {
        return -1;
    }
    for (int i = 0; i < size; i++) {
        if (username->equalsIgnoreCase(usernames[i])) {
            return i;
        }
    }
    return -1;
}

// static initializers, in Java's textual order
void FriendsList::clinit() {
    encodedUsernames = jvm::JArray<int64_t>(200);
    worldNames = jvm::JArray<jvm::Ref<JagString> >(200);
    ranks = jvm::JArray<int>(200);
    worlds = jvm::JArray<int>(200);
    usernames = jvm::JArray<jvm::Ref<JagString> >(200);
    sameGame = jvm::JArray<bool>(200);
}

} // namespace rt4
