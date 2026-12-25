// Not in Java: what the controller's buttons act on in the world. It takes the mouse's part: the target goes
// where what is under the pointer would, so its options are the game's own and come out as any click does.
#ifndef RT4_PADTARGETS_H
#define RT4_PADTARGETS_H

#include "jvm/jvm.h"
#include "rt4/PadQueue.h"

namespace rt4 {

class JagString;

class PadTargets {
public:
    // While the world is drawn, over it: finds the target, lists its options and marks it.
    static void scene(jint left, jint top, jint width, jint height);
    // Whether there is one, as of the last frame.
    static bool any();
    static void act();        // its first option
    static void options();    // opens the menu of all of them
    // The option in a row of its menu, from the top, to do later. False when it isn't one to wait for: Cancel,
    // Examine, or while an item or a spell is used on something.
    static bool describe(int row, PadQueue::Entry& e);
    static bool perform(const PadQueue::Entry& e);  // false when it is gone, or can't be done to it now
    static void markWaiting(const PadQueue::Entry& e, const jvm::Ref<JagString>& number);
    static void next(int by);  // to another near: 1 further along the order, -1 back
    static void forget();
    // Where the target is, in fine units: 128 to a tile. False for none.
    static bool where(jint& xFine, jint& yFine);
    // The way the player means to go, or looks. East and north positive.
    static void facing(double east, double north);
    // Where a point of the ground, or so far above it, is on the canvas. In fine units, 128 to a tile.
    static bool project(jint xFine, jint yFine, jint above, jint& x, jint& y);

    // How good a target is, less being better: by its distance in tiles, and how far off the way faced it is.
    static double cost(double east, double north, double facingEast, double facingNorth);
};

} // namespace rt4

#endif
