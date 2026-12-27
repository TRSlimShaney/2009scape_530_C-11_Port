// Not in the original: things lined up for the player to do in turn, with the sky cursor (PadSky.h). It is the
// client's alone: the server gets each as an ordinary action, once the one before looks finished.
#ifndef RT4_PADQUEUE_H
#define RT4_PADQUEUE_H

#include <memory>
#include <cstdint>

#include "core/Text.h"

namespace rt4 {

class Client;

class PadQueue {
    Client& client_;

public:
    explicit PadQueue(Client& client);
    ~PadQueue();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PadQueue.cpp knows

    static constexpr int MOST = 8;  // waiting, beside the one being done

    struct Entry {
        bool walk = false;  // to x0, y0; otherwise an option of a target:
        int64_t key = 0;      // its pick key
        int action = 0;    // MiniMenu's
        Text op;
        bool fight = false;
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;  // the tiles it is on, the last not included
        int originX = 0, originY = 0;        // of the loaded map these are on
        // Onto another loaded map. False when it isn't there.
        bool rebase(int toX, int toY);
    };

    // Whether an action is finished, which the server doesn't tell: by how long the player has done nothing.
    struct Judge {
        bool begun = false;
        double idle = 0.0;
        bool done(bool busy, double seconds);
    };

    bool on();
    bool busy();                   // so a new one would wait
    void doNow(const Entry& e);    // instead of all others
    void begun(const Entry& e);    // the game was just told to do this one
    void add(const Entry& e);
    bool any();                    // waiting
    void takeBack();               // the last one
    void clear();
    void frame(double seconds);
    // While the world is drawn, once what is near is known: starts the next one when it is time.
    void run();
    void draw(int left, int top);
};

} // namespace rt4

#endif
