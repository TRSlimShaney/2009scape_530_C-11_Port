#include "ui/IgnoreList.h"

#include "core/Base37.h"
#include "core/Buffer.h"
#include "core/Text.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/Chat.h"
#include "ui/FriendsList.h"
#include "ui/InterfaceList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int64_t> IgnoreList::encodedUsernames;
JArray<Text> IgnoreList::usernames;
int IgnoreList::size = 0;

bool IgnoreList::contains(Text username) {
    if (username == nullptr) {
        return false;
    }
    for (int i = 0; i < size; i++) {
        if (username.equalsIgnoreCase(usernames[i])) {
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
        Chat::add("", 0, LocalizedText::IGNORELISTFULL);
        return;
    }
    Text name = Base37::decode37(encodedUsername).toTitleCase();
    int i = 0;
    for (i = 0; i < size; i++) {
        if (encodedUsernames[i] == encodedUsername) {
            Chat::add("", 0, name + LocalizedText::IGNORELISTDUPE);
            return;
        }
    }
    for (i = 0; i < FriendsList::size; i++) {
        if (FriendsList::encodedUsernames[i] == encodedUsername) {
            Chat::add("", 0, LocalizedText::REMOVESOCIAL2 + name + LocalizedText::REMOVEFRIEND);
            return;
        }
    }
    if (name == PlayerList::self->username) {
        Chat::add("", 0, LocalizedText::IGNORECANTADDSELF);
        return;
    }
    encodedUsernames[size] = encodedUsername;
    [&]() -> Text { JArray<Text> seq1 = usernames; int seq2 = size++; return seq1[seq2] = Base37::decode37(encodedUsername); }();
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

void IgnoreList::clinit() {
    encodedUsernames = JArray<int64_t>(100);
    usernames = JArray<Text>(100);
}

} // namespace rt4
