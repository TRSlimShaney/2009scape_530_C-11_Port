#ifndef RT4_CHEAT_H
#define RT4_CHEAT_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Cheat {
public:
    static bool displayFps;
    static bool shiftClick;
    static int rectDebug;
    static bool qaOpTest;

    static void teleport(int tileX, int tileY, int plane);
    static bool isTeleportKeyDown();  // Ctrl and Shift, for staff: a click takes them there
    static void execute(Text command);
    static void sendCheatPacket(Text commandLine);

    static void clinit();
};

} // namespace rt4

#endif
