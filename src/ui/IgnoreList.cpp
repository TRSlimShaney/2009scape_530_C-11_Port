#include "ui/IgnoreList.h"

#include "client/Client.h"
#include <algorithm>

#include "core/Base37.h"
#include "core/LocalizedText.h"
#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/Chat.h"
#include "ui/FriendsList.h"
#include "ui/InterfaceList.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {


namespace {

const size_t MAX_SIZE = 100;

void say(const Text& message) { theClient().chat.add("", 0, message); }

} // namespace

bool IgnoreList::contains(const Text& name) {
    return name != nullptr && std::any_of(all.begin(), all.end(), [&](const Ignored& one) { return name.equalsIgnoreCase(one.name); });
}

bool IgnoreList::contains(int64_t key) {
    return std::any_of(all.begin(), all.end(), [=](const Ignored& one) { return one.key == key; });
}

void IgnoreList::add(int64_t key) {
    if (key == 0) return;
    const Text name = Base37::decode37(key).toTitleCase();
    if (all.size() >= MAX_SIZE) return say(LocalizedText::of(Phrase::IGNORELISTFULL));
    if (contains(key)) return say(name + LocalizedText::of(Phrase::IGNORELISTDUPE));
    if (theClient().friendsList.find(key) != nullptr) return say(LocalizedText::of(Phrase::REMOVESOCIAL2) + name + LocalizedText::of(Phrase::REMOVEFRIEND));
    if (name == theClient().players.self->username) return say(LocalizedText::of(Phrase::IGNORECANTADDSELF));
    all.push_back({key, Base37::decode37(key)});
    theClient().friendsList.transmitAt = theClient().interfaces.transmitTimer;
    theClient().protocol.outboundBuffer.p1isaac(ClientProt::IGNORELIST_ADD);
    theClient().protocol.outboundBuffer.p8(key);
}

void IgnoreList::remove(int64_t key) {
    if (key == 0 || !contains(key)) return;
    all.erase(std::find_if(all.begin(), all.end(), [=](const Ignored& one) { return one.key == key; }));
    theClient().friendsList.transmitAt = theClient().interfaces.transmitTimer;
    theClient().protocol.outboundBuffer.p1isaac(ClientProt::IGNORELIST_DEL);
    theClient().protocol.outboundBuffer.p8(key);
}

} // namespace rt4
