// Not in the original: typing with a controller, on a keyboard drawn over the game. What is typed goes where the
// real keyboard's does.
#ifndef RT4_PADKEYS_H
#define RT4_PADKEYS_H

#include <memory>

#include "platform/Gamepad.h"

namespace rt4 {

class Client;

class PadKeys {
    Client& client_;

public:
    explicit PadKeys(Client& client);
    ~PadKeys();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PadKeys.cpp knows

    static const int ROWS = 4, COLUMNS = 10;

    bool active();
    void open();
    void close();
    void move(int way);  // an Overlay::Key
    void button(platform::Gamepad::Button button);
    void draw();
    // The server runs a script in the client; some ask for text.
    void script(int id);

    char key(int row, int column, bool upper, bool symbols);
};

} // namespace rt4

#endif
