// Not in the original: how many of the other players are drawn on a console, where a crowd takes more memory than there is.
// The nearest are, and always those that have to do with the user: who they fight, follow or trade with. The others stay on
// the map in the corner. Of several at the same place only one is drawn. Without a console profile all are drawn.
#ifndef RT4_PLAYERLIMIT_H
#define RT4_PLAYERLIMIT_H

#include <cstdint>
#include <vector>

#include "core/UniqueArray.h"

namespace rt4 {

class Client;
class Player;

class PlayerLimit {
    Client& client_;

public:
    static const int LEAST = 12;  // are drawn, whatever happens

    explicit PlayerLimit(Client& client) : client_(client) {}

    void choose();  // for one frame: sets isLeftOut and isUnder of each
    void choose(int most);
    int limit() const { return limit_; }

    int drawn() const { return drawn_; }
    int leftOut() const { return leftOut_; }  // for lack of memory
    int under() const { return under_; }      // at the place of another

    // To the memory that is free. unmade: how many of those who are drawn have no model yet, as they are out of view.
    // True if the bodies that aren't drawn have to go.
    bool adjust(int64_t free, int unmade, int64_t perPlayer, int64_t time);

private:
    struct Candidate {
        Player* player;
        int id;
        int64_t distance;  // squared; -1 for one who has to do with the user
    };
    int limit_ = LEAST;
    int drawn_ = 0, leftOut_ = 0, under_ = 0;
    int timesOver_ = 0;      // in a row
    int64_t checkAt_ = 0, tidyAt_ = 0;
    int64_t growsAt_ = 0;    // not before, so that the farthest don't come and go
    UniqueArray<int> knownUntil_ = UniqueArray<int>(2048);  // of each: the cycle up to which they have to do with the user
    std::vector<Candidate> candidates_;
};

} // namespace rt4

#endif
