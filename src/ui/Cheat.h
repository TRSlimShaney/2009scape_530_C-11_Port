#ifndef RT4_CHEAT_H
#define RT4_CHEAT_H

#include "config/GlobalConfig.h"
#include "core/Text.h"

namespace rt4 {

class Client;

// The commands that are typed in the chat, after ::
class Cheat {
    Client& client_;


public:
    explicit Cheat(Client& client) : client_(client) {}

    bool displayFps = false;
    bool shiftClick = GlobalConfig::USE_SHIFT_CLICK;  // with Shift a click does the second option
    int rectDebug = 0;
    bool qaOpTest = false;

    void execute(const Text& command);  // here, if it's one of the client's, and then the server gets it

    void teleport(int tileX, int tileY, int plane);
    bool isTeleportKeyDown();  // Ctrl and Shift, for staff: a click takes them there
};

} // namespace rt4

#endif
