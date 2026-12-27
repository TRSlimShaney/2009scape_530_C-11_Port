#ifndef RT4_MOUSERECORDER_H
#define RT4_MOUSERECORDER_H

#include <memory>

namespace rt4 {

class Client;
class Packet;

// Notes where the mouse is, 20 times a second, for a server that asks for it.
class MouseRecorder {
    Client& client_;

public:
    explicit MouseRecorder(Client& client);
    ~MouseRecorder();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only MouseRecorder.cpp knows

    bool isWanted = false;

    void start();
    void stop();
    void reset();             // for a new player
    void send(Packet& out);  // if there is enough, or a click
};

} // namespace rt4

#endif
