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

    // The name and the password at the login screen, by the number that its scripts have for them
    enum Field { NO_FIELD, NAME, PASSWORD };

    bool active();
    void open();
    void close();
    bool isField(int component);  // that is clicked for one
    void follow();  // each frame: opens it when one of the login screen's fields is to be filled in
    void move(int way);  // an Overlay::Key
    void button(platform::Gamepad::Button button);
    void draw();
    // The server runs a script in the client; some ask for text.
    void script(int id);

    char key(int row, int column, bool upper, bool symbols);
};

} // namespace rt4

#endif
