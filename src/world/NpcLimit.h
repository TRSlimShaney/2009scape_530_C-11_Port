// Not in the original: how many kinds of NPCs are drawn at a time on a console, where memory can run out even with the fewest
// players (PlayerLimit). All NPCs of a kind share its model and its animations, so ten guards take little more than one: what
// counts is how many kinds there are. The nearest are always drawn, and those that have to do with the user: who they fight or
// talk to. The other kinds take turns of a few seconds. Those that wait stay on the map in the corner.
#ifndef RT4_NPCLIMIT_H
#define RT4_NPCLIMIT_H

#include <cstdint>
#include <map>
#include <vector>

#include "core/UniqueArray.h"

namespace rt4 {

class Client;

class NpcLimit {
    Client& client_;

public:
    static const int LEAST = 6, NO_LIMIT = 1000;  // kinds
    static const int TURN = 4000;                 // milliseconds

    explicit NpcLimit(Client& client) : client_(client) {}

    void choose();  // for one frame: sets isLeftOut of each
    void choose(int most, int64_t time);
    int limit() const { return limit_; }
    int drawn() const { return drawn_; }
    int waiting() const { return waiting_; }

    // To the memory that is free, once there are no more players to leave out. True if the kinds that wait have to go.
    bool adjust(int64_t free, int64_t perKind, int64_t time);

private:
    struct Kind {
        int id;
        int64_t distance;  // of the nearest, squared; -1 for one that has to do with the user
        int64_t since;     // when it was drawn last, or 0
        bool isDrawn;
    };
    int limit_ = NO_LIMIT;
    int drawn_ = 0, waiting_ = 0;
    int64_t changesAt_ = 0, growsAt_ = 0;
    int64_t turnEndsAt_ = 0;
    UniqueArray<int> knownUntil_ = UniqueArray<int>(32768);  // of each NPC: the cycle up to which it has to do with the user
    std::map<int, int64_t> lastDrawn_;                      // of the kinds that are here
    std::vector<int> turn_;                                 // the kinds whose turn it is
    std::vector<Kind> kinds_;
};

} // namespace rt4

#endif
