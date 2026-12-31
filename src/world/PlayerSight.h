// Not in the original: on a console the players that others or things stand before aren't drawn, or only a tenth of whom can
// be seen. What comes over them is only known when the picture is done, so that it tells for the next one. Those that aren't
// drawn are looked for all the same, to know when they come out.
// In SD what is nearer is drawn later: some points on the player are marked in the picture, and the marks that are still
// there at the end can be seen. In HD the card counts the pixels of a board in the player's place that pass its depth test.
#ifndef RT4_PLAYERSIGHT_H
#define RT4_PLAYERSIGHT_H

#include <cstdint>
#include <vector>

#include "core/Object.h"

namespace rt4 {

class Client;
class Player;

class PlayerSight {
    Client& client_;

public:
    explicit PlayerSight(Client& client);
    ~PlayerSight();

    bool isOn;  // in the console profile it is

    struct Place {
        int pitchSin, pitchCos, yawSin, yawCos;  // of the camera
        int x, height, y;                        // of the feet, from the camera
    };
    void look(Player& player, const Place& place);  // when it is drawn, or would have been
    void finish();                                  // the scene is drawn
    int hidden() const { return hidden_; }          // how many weren't drawn

    static void judge(Player& player, int seen, int all);

private:
    struct Look {
        Ref<Player> player;
        int first, count;  // in marks_
        Place place;
        float biasDistance, bias;  // of the depths (GlRenderer)
        int modelHeight;
    };
    std::vector<Look> looks_, asked_;  // asked_: those the card is counting for
    std::vector<int> marks_;           // pixels
    std::vector<unsigned> queries_;    // two for each: what can be seen, and all
    int context_ = -1;
    int hidden_ = 0;

    void mark(const Player& player, const Place& place);
    void finishHd();
};

} // namespace rt4

#endif
