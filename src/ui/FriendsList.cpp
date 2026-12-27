#include "ui/FriendsList.h"

#include "client/Client.h"
#include <algorithm>

#include "core/Base37.h"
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
#include "world/User.h"

namespace rt4 {


namespace {

const int MAX_SIZE = 200, MAX_FREE_SIZE = 100;  // for members, and for others

void say(const Text& message) { theClient().chat.add("", 0, message); }

} // namespace

const FriendsList::Friend* FriendsList::at(int index) { return state == 2 && index >= 0 && index < (int)all.size() ? &all[index] : nullptr; }

int FriendsList::indexOf(const Text& name) {
    for (size_t i = 0; name != nullptr && i < all.size(); i++) {
        if (name.equalsIgnoreCase(all[i].name)) return (int)i;
    }
    return -1;
}

bool FriendsList::contains(const Text& name) { return name != nullptr && (indexOf(name) != -1 || name.equalsIgnoreCase(theClient().players.self->username)); }

const FriendsList::Friend* FriendsList::find(int64_t key) {
    for (const Friend& one : all) {
        if (one.key == key) return &one;
    }
    return nullptr;
}

void FriendsList::add(int64_t key) {
    if (key == 0) return;
    const int maxSize = theClient().login.playerMember ? MAX_SIZE : MAX_FREE_SIZE;
    const Text name = Base37::decode37(key).toTitleCase();
    if ((int)all.size() >= maxSize) return say(LocalizedText::of(Phrase::FRIENDLISTFULL));
    if (find(key) != nullptr) return say(name + LocalizedText::of(Phrase::FRIENDLISTDUPE));
    if (theClient().ignoreList.contains(key)) return say(LocalizedText::of(Phrase::REMOVESOCIAL1) + name + LocalizedText::of(Phrase::REMOVEIGNORE));
    if (name == theClient().players.self->username) return say(LocalizedText::of(Phrase::FRIENDCANTADDSELF));
    Friend added;
    added.key = key;
    added.name = name;
    added.worldName = "";
    all.push_back(added);
    transmitAt = theClient().interfaces.transmitTimer;
    theClient().protocol.outboundBuffer.p1isaac(ClientProt::FRIENDLIST_ADD);
    theClient().protocol.outboundBuffer.p8(key);
}

void FriendsList::remove(int64_t key) {
    const Friend* const removed = key == 0 ? nullptr : find(key);
    if (removed == nullptr) return;
    all.erase(all.begin() + (removed - all.data()));
    transmitAt = theClient().interfaces.transmitTimer;
    theClient().protocol.outboundBuffer.p1isaac(ClientProt::FRIENDLIST_DEL);
    theClient().protocol.outboundBuffer.p8(key);
}

void FriendsList::setRank(const Text& name, int rank) {
    theClient().protocol.outboundBuffer.p1isaac(ClientProt::FRIEND_SETRANK);
    theClient().protocol.outboundBuffer.p1add(rank);
    theClient().protocol.outboundBuffer.p8(name.toBase37());
}

void FriendsList::update(const Friend& update) {
    const auto known = std::find_if(all.begin(), all.end(), [&](const Friend& one) { return one.key == update.key; });
    if (known != all.end()) {
        if (known->world != update.world) theClient().chat.add("", 5, update.name + (update.world > 0 ? LocalizedText::of(Phrase::FRIENDLOGIN) : LocalizedText::of(Phrase::FRIENDLOGOUT)));
        const Text name = known->name;
        *known = update;
        known->name = name;
    } else if ((int)all.size() < MAX_SIZE) {
        all.push_back(update);
    }
    transmitAt = theClient().interfaces.transmitTimer;
    // Those in the same world first, and those who aren't online last
    const auto placeOf = [](const Friend& one) { return one.world == theClient().user.worldId ? 0 : one.world != 0 ? 1 : 2; };
    std::stable_sort(all.begin(), all.end(), [&](const Friend& a, const Friend& b) { return placeOf(a) < placeOf(b); });
}

} // namespace rt4
