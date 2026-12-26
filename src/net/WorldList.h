#ifndef RT4_WORLDLIST_H
#define RT4_WORLDLIST_H

#include <vector>

#include "core/Text.h"

namespace rt4 {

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
public:
    struct Country {
        int flag = 0;
        Text name;
    };
    static std::vector<Country> countries;
    static std::vector<const World*> sorted;
    static bool loaded;
    static int step;  // 0: nothing is fetched
    static int checksum;
    static int minId, maxId;

    // Every cycle until it's done. -1: not yet, 0: done, otherwise what went wrong
    static int fetch();

    static const World* find(int id);  // null if there is none
    static const Country& countryOf(const World& world);
    static const World* first();  // in the order of sorted; null at the end
    static const World* next();
    static bool hopWorld(int id);  // the next login is to that world

    enum Order { BY_ID, BY_PLAYERS, BY_COUNTRY, BY_ACTIVITY, BY_LOOT_SHARE, BY_QUICK_CHAT, BY_PVP, BY_MEMBERS };
    static void sort(int order, bool isReversed, int thenBy, bool isThenReversed);  // thenBy: -1 for nothing
};

} // namespace rt4

#endif
