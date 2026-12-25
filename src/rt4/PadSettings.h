// Not in Java: how the controller is set up. Kept in gamepad.txt beside the preferences, a "name=value" a line.
#ifndef RT4_PADSETTINGS_H
#define RT4_PADSETTINGS_H

#include <string>

namespace rt4 {

class PadSettings {
public:
    struct Values {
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
