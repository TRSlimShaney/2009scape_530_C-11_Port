#ifndef RT4_WORLDLIST_H
#define RT4_WORLDLIST_H

#include <memory>
#include <vector>

#include "core/Text.h"

namespace rt4 {

class Client;

struct World {
    enum Flag { MEMBERS = 1, QUICK_CHAT = 2, PVP = 4, LOOT_SHARE = 8 };

    int id = 0;
    int country = 0;  // in WorldList::countries
    int flags = 0;
    int players = 0;  // -1 if it's offline
    Text activity, hostname;

    bool has(Flag flag) const { return (flags & flag) != 0; }
};

// The worlds to play in, which a server of its own has a list of
class WorldList {
    Client& client_;

public:
    explicit WorldList(Client& client);
    ~WorldList();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only WorldList.cpp knows

    struct Country {
        int flag = 0;
        Text name;
    };
    std::vector<Country> countries;
    std::vector<const World*> sorted;
    bool loaded = false;
    int step = 0;  // 0: nothing is fetched
    int checksum = 0;
    int minId = 0, maxId = 0;

    // Every cycle until it's done. -1: not yet, 0: done, otherwise what went wrong
    int fetch();
    void haveOnly(int id);  // not in the original: a list without a server, of that one world

    const World* find(int id);  // null if there is none
    const Country& countryOf(const World& world);
    const World* first();  // in the order of sorted; null at the end
    const World* next();
    bool hopWorld(int id);  // the next login is to that world

    enum Order { BY_ID, BY_PLAYERS, BY_COUNTRY, BY_ACTIVITY, BY_LOOT_SHARE, BY_QUICK_CHAT, BY_PVP, BY_MEMBERS };
    void sort(int order, bool isReversed, int thenBy, bool isThenReversed);  // thenBy: -1 for nothing
};

} // namespace rt4

#endif
