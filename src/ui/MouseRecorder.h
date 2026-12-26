#ifndef RT4_MOUSERECORDER_H
#define RT4_MOUSERECORDER_H

namespace rt4 {

class Packet;

// Notes where the mouse is, 20 times a second, for a server that asks for it.
class MouseRecorder {
public:
    static bool isWanted;

    static void start();
    static void stop();
    static void reset();             // for a new player
    static void send(Packet& out);  // if there is enough, or a click
};

} // namespace rt4

#endif
