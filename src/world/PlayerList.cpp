#include "world/PlayerList.h"

#include <algorithm>

#include "client/Client.h"
#include "core/Buffer.h"
#include "world/Player.h"

namespace rt4 {

UniqueArray<Owned<Buffer>> PlayerList::appearanceCache = UniqueArray<Owned<Buffer>>(2048);
UniqueArray<Ref<Player>> PlayerList::players = UniqueArray<Ref<Player>>(2048);
UniqueArray<int> PlayerList::ids = UniqueArray<int>(2048);
Ref<Player> PlayerList::self;
int PlayerList::selfId = -1;
int PlayerList::size = 0;
UniqueArray<Text> PlayerList::titlesBefore;
UniqueArray<Text> PlayerList::titlesAfter;

void PlayerList::clear() {
    size = 0;
    std::fill(players.begin(), players.end(), nullptr);
    std::fill(appearanceCache.begin(), appearanceCache.end(), nullptr);
}

void PlayerList::update() {
    for (int i = -1; i < size; i++) {
        const Ref<Player> player = players.at(i == -1 ? 2047 : ids[i]);
        if (player != nullptr) player->update();
    }
}

Ref<Player> PlayerList::withServerId(int id) { return id == selfId ? self : players.at(id); }

void PlayerList::setTitle(UniqueArray<Text>& titles, int which, const Text& title) {
    if (titles.empty()) titles = UniqueArray<Text>(Client::game == 1 ? 4 : 1);
    titles.at(which) = title;
}

} // namespace rt4
