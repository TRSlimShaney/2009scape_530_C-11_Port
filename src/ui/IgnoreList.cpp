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

void say(Client& client, const Text& message) { client.chat.add("", 0, message); }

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
    if (all.size() >= MAX_SIZE) return say(client_, LocalizedText::of(Phrase::IGNORELISTFULL));
    if (contains(key)) return say(client_, name + LocalizedText::of(Phrase::IGNORELISTDUPE));
    if (client_.friendsList.find(key) != nullptr) return say(client_, LocalizedText::of(Phrase::REMOVESOCIAL2) + name + LocalizedText::of(Phrase::REMOVEFRIEND));
    if (name == client_.players.self->username) return say(client_, LocalizedText::of(Phrase::IGNORECANTADDSELF));
    all.push_back({key, Base37::decode37(key)});
    client_.friendsList.transmitAt = client_.interfaces.transmitTimer;
    client_.protocol.outboundBuffer.p1isaac(ClientProt::IGNORELIST_ADD);
    client_.protocol.outboundBuffer.p8(key);
}

void IgnoreList::remove(int64_t key) {
    if (key == 0 || !contains(key)) return;
    all.erase(std::find_if(all.begin(), all.end(), [=](const Ignored& one) { return one.key == key; }));
    client_.friendsList.transmitAt = client_.interfaces.transmitTimer;
    client_.protocol.outboundBuffer.p1isaac(ClientProt::IGNORELIST_DEL);
    client_.protocol.outboundBuffer.p8(key);
}

} // namespace rt4
