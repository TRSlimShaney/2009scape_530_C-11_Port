// Not in Java: how the controller is set up. Kept in gamepad.txt beside the preferences, a "name=value" a line.
#ifndef RT4_PADSETTINGS_H
#define RT4_PADSETTINGS_H

#include <string>

namespace rt4 {

class PadSettings {
public:
    struct Shortcut {  // to a thing in an interface
        int component, child, item;  // -1 for none; an item wherever it is in that inventory
        Shortcut() : component(-1), child(-1), item(-1) {}
    };
    struct Values {
        Shortcut shortcuts[4];  // on the D-pad: up, down, left, right, as Overlay::Key
        bool sky;  // the left stick moves the sky cursor (PadSky.h), rather than the player
        bool queue;  // and with it, what is chosen while the player is busy waits its turn (PadQueue.h)
        Values() : sky(false), queue(true) {}
    };

    static Values& now();
    static void load();
    static void save();

    static std::string format(const Values& values);
    static Values parse(const std::string& text);  // what is missing or wrong is as by default
};

} // namespace rt4

#endif
