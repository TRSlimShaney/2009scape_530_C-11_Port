// Not in the original: how the controller is set up. Kept in gamepad.txt beside the preferences, a "name=value" a line.
#ifndef RT4_PADSETTINGS_H
#define RT4_PADSETTINGS_H

#include <memory>
#include <string>
#include "platform/Gamepad.h"

namespace rt4 {

class Client;

class PadSettings {
    Client& client_;

public:
    explicit PadSettings(Client& client);
    ~PadSettings();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PadSettings.cpp knows

    struct Shortcut {  // to a thing in an interface
        int component, child, item;  // -1 for none; an item wherever it is in that inventory
        Shortcut() : component(-1), child(-1), item(-1) {}
    };
    struct Values {
        Shortcut shortcuts[4];  // on the D-pad: up, down, left, right, as Overlay::Key
        bool sky;  // the left stick moves the sky cursor (PadSky.h), rather than the player
        bool queue;  // and with it, what is chosen while the player is busy waits its turn (PadQueue.h)
        bool snap;  // the sky cursor slows down over what can be used, and settles on it when let go
        bool doors;  // the left stick opens those it walks the player into (PadWalk.h)
        int cameraSpeed, deadZone;  // percent: of the usual speed, and of the sticks' way
        bool invertTilt, vibration;
        int buttons[platform::Gamepad::BUTTONS];  // Gamepad::assign
        Values();
    };

    Values& now();
    // What the port may do by itself, beyond an action for each press: as it is set, and never on the public
    // server. Ask these rather than the values.
    bool opensDoors();
    bool queuesActions();
    // Swaps the button for one thing with the one by steps from it.
    static void stepButton(Values& values, int button, int by);
    void load();
    void save();   // and uses them

    std::string format(const Values& values);
    Values parse(const std::string& text);  // what is missing or wrong is as by default
};

} // namespace rt4

#endif
