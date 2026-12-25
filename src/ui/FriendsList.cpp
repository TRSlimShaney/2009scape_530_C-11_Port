#include "ui/FriendsList.h"

#include "core/Base37.h"
#include "core/Buffer.h"
#include "core/Text.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/LoginManager.h"
#include "net/Protocol.h"
#include "ui/Chat.h"
#include "ui/IgnoreList.h"
#include "ui/InterfaceList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int64_t> FriendsList::encodedUsernames;
JArray<Text> FriendsList::worldNames;
JArray<int> FriendsList::ranks;
JArray<int> FriendsList::worlds;
JArray<Text> FriendsList::usernames;
JArray<bool> FriendsList::sameGame;
int FriendsList::transmitAt = 0;
int FriendsList::state = 0;
int FriendsList::size = 0;

bool FriendsList::contains(Text username) {
    if (username == nullptr) {
        return false;
    }
    for (int i = 0; i < size; i++) {
        if (username.equalsIgnoreCase(usernames[i])) {
            return true;
        }
    }
    return username.equalsIgnoreCase(PlayerList::self->username);
}

void FriendsList::add(int64_t encodedUsername) {
    if (encodedUsername == INT64_C(0)) {
        return;
    }
    if ((size >= 100 && !LoginManager::playerMember) || (size >= 200)) {
        Chat::add("", 0, LocalizedText::FRIENDLISTFULL);
        return;
    }
    Text name = Base37::decode37(encodedUsername).toTitleCase();
    int i = 0;
    for (i = 0; i < size; i++) {
        if (encodedUsernames[i] == encodedUsername) {
            Chat::add("", 0, name + LocalizedText::FRIENDLISTDUPE);
            return;
        }
    }
    for (i = 0; i < IgnoreList::size; i++) {
        if (encodedUsername == IgnoreList::encodedUsernames[i]) {
            Chat::add("", 0, LocalizedText::REMOVESOCIAL1 + name + LocalizedText::REMOVEIGNORE);
            return;
        }
    }
    if (name == PlayerList::self->username) {
        Chat::add("", 0, LocalizedText::FRIENDCANTADDSELF);
        return;
    }
    usernames[size] = name;
    encodedUsernames[size] = encodedUsername;
    worlds[size] = 0;
    worldNames[size] = "";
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

void FriendsList::setRank(Text username, int rank) {
    Protocol::outboundBuffer->p1isaac(ClientProt::FRIEND_SETRANK);
    Protocol::outboundBuffer->p1add(rank);
    Protocol::outboundBuffer->p8(username.toBase37());
}

int FriendsList::indexOf(Text username) {
    if (username == nullptr) {
        return -1;
    }
    for (int i = 0; i < size; i++) {
        if (username.equalsIgnoreCase(usernames[i])) {
            return i;
        }
    }
    return -1;
}

void FriendsList::clinit() {
    encodedUsernames = JArray<int64_t>(200);
    worldNames = JArray<Text>(200);
    ranks = JArray<int>(200);
    worlds = JArray<int>(200);
    usernames = JArray<Text>(200);
    sameGame = JArray<bool>(200);
}

} // namespace rt4
