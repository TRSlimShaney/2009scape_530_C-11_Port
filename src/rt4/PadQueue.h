// Not in Java: things lined up for the player to do in turn, with the sky cursor (PadSky.h). It is the
// client's alone: the server gets each as an ordinary action, once the one before looks finished.
#ifndef RT4_PADQUEUE_H
#define RT4_PADQUEUE_H

#include "jvm/jvm.h"
#include "rt4/JagString.h"

namespace rt4 {

class PadQueue {
public:
    static constexpr int MOST = 8;  // waiting, beside the one being done

    struct Entry {
        bool walk = false;  // to x0, y0; otherwise an option of a target:
        jlong key = 0;      // its pick key
        jint action = 0;    // MiniMenu's
        jvm::Ref<JagString> op;
        bool fight = false;
        jint x0 = 0, y0 = 0, x1 = 0, y1 = 0;  // the tiles it is on, the last not included
        jint originX = 0, originY = 0;        // of the loaded map these are on
        // Onto another loaded map. False when it isn't there.
        bool rebase(jint toX, jint toY);
    };

    // Whether an action is finished, which the server doesn't tell: by how long the player has done nothing.
    struct Judge {
        bool begun = false;
        double idle = 0.0;
        bool done(bool busy, double seconds);
    };

    static bool on();
    static bool busy();                   // so a new one would wait
    static void doNow(const Entry& e);    // instead of all others
    static void begun(const Entry& e);    // the game was just told to do this one
    static void add(const Entry& e);
    static bool any();                    // waiting
    static void takeBack();               // the last one
    static void clear();
    static void frame(double seconds);
    // While the world is drawn, once what is near is known: starts the next one when it is time.
    static void run();
    static void draw(jint left, jint top);
};

} // namespace rt4

#endif
