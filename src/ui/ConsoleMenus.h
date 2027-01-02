// Not in the original: a console has one kind of graphics, and nothing to quit to. The title screen and the graphics options, whose
// interfaces come from the cache, are shown there without what can't be used, and the rest moves into the room. The button to log out
// at the edge of the screen is left out as well: the port's menu (PortMenuPages) does that.
#ifndef RT4_CONSOLEMENUS_H
#define RT4_CONSOLEMENUS_H

namespace rt4 {

class Client;

class ConsoleMenus {
public:
    static void fit(Client& client, int interfaceId);  // right after it was loaded
    static void logOut(Client& client);  // as the game's own button does
};

} // namespace rt4

#endif
