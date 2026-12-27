// Not in the original: what the controller's buttons act on in the world. It takes the mouse's part: the target goes
// where what is under the pointer would, so its options are the game's own and come out as any click does.
#ifndef RT4_PADTARGETS_H
#define RT4_PADTARGETS_H

#include <memory>

#include "core/Text.h"
#include "gamepad/PadQueue.h"

namespace rt4 {

class Client;

class PadTargets {
    Client& client_;

public:
    explicit PadTargets(Client& client);
    ~PadTargets();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PadTargets.cpp knows

    // While the world is drawn, over it: finds the target, lists its options and marks it.
    void scene(int left, int top, int width, int height);
    // Whether there is one, as of the last frame.
    bool any();
    void act();        // its first option
    void options();    // opens the menu of all of them
    // The option in a row of its menu, from the top, to do later. False when it isn't one to wait for: Cancel,
    // Examine, or while an item or a spell is used on something.
    bool describe(int row, PadQueue::Entry& e);
    bool perform(const PadQueue::Entry& e);  // false when it is gone, or can't be done to it now
    void markWaiting(const PadQueue::Entry& e, const Text& number);
    void next(int by);  // to another near: 1 further along the order, -1 back
    void forget();
    // Where the target is, in fine units: 128 to a tile. False for none.
    bool where(int& xFine, int& yFine);
    // The way the player means to go, or looks. East and north positive.
    void facing(double east, double north);
    // Where a point of the ground, or so far above it, is on the canvas. In fine units, 128 to a tile.
    bool project(int xFine, int yFine, int above, int& x, int& y);

    // How good a target is, less being better: by its distance in tiles, and how far off the way faced it is.
    static double cost(double east, double north, double facingEast, double facingNorth);
};

} // namespace rt4

#endif
