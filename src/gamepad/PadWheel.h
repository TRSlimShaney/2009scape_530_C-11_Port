// Not in the original: the side tabs as a wheel, while LT is held. The left stick points at one, letting go opens it.
#ifndef RT4_PADWHEEL_H
#define RT4_PADWHEEL_H

#include <memory>

namespace rt4 {

class Client;

class PadWheel {
    Client& client_;

public:
    explicit PadWheel(Client& client);
    ~PadWheel();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PadWheel.cpp knows

    bool active();
    void open();
    void cancel();
    void frame();
    void draw();
    static int pick(double x, double y, int count);  // clockwise from the top; -1 with the stick let go
};

} // namespace rt4

#endif
