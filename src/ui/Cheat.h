#ifndef RT4_CHEAT_H
#define RT4_CHEAT_H

#include "core/Text.h"

namespace rt4 {

// The commands that are typed in the chat, after ::
class Cheat {
public:
    static bool displayFps;
    static bool shiftClick;  // with Shift a click does the second option
    static int rectDebug;
    static bool qaOpTest;

    static void execute(const Text& command);  // here, if it's one of the client's, and then the server gets it

    static void teleport(int tileX, int tileY, int plane);
    static bool isTeleportKeyDown();  // Ctrl and Shift, for staff: a click takes them there
};

} // namespace rt4

#endif
