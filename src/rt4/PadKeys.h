// Not in Java: typing with a controller, on a keyboard drawn over the game. What is typed goes where the
// real keyboard's does.
#ifndef RT4_PADKEYS_H
#define RT4_PADKEYS_H

#include "jvm/jvm.h"
#include "platform/Gamepad.h"

namespace rt4 {

class PadKeys {
public:
    static const int ROWS = 4, COLUMNS = 10;

    static bool active();
    static void open();
    static void close();
    static void move(int way);  // an Overlay::Key
    static void button(platform::Gamepad::Button button);
    static void draw();
    // The server runs a script in the client; some ask for text.
    static void script(jint id);

    static char key(int row, int column, bool upper, bool symbols);
};

} // namespace rt4

#endif
