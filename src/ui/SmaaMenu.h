// Not in the original: an SMAA control in the graphics options, beside the original Anti-aliasing one.
//
// The options screens (interface 742 in game, 744 on the login screen) and their scripts come from
// the server's cache. When one loads, its Anti-aliasing control is copied, and the scripts that fill
// it in, take a choice and close the other lists are given counterparts for the copy, under ids no
// cache has. A cache whose screens or scripts aren't the ones known here is left as it is.
#ifndef RT4_SMAAMENU_H
#define RT4_SMAAMENU_H

#include "core/Object.h"
#include "platform/Smaa.h"

namespace rt4 {

class Client;
class ClientScript;
class EnumType;

class SmaaMenu {
    Client& client_;


public:
    explicit SmaaMenu(Client& client);

    // Script instructions of the control's own.
    static constexpr int OP_SET = 6090;        // (preset)
    static constexpr int OP_GET = 6190;        // -> preset
    static constexpr int OP_SUPPORTED = 6191;  // -> 1 if the HD renderer can do it

    // Off until the client starts, so that the tests see the cache's own screens.
    bool enabled = false;
    bool isKnown[2] = {};  // the cache's screen, for each of the two

    // Uses a setting from now on and saves it with the preferences.
    void set(platform::Smaa::Preset preset);
    bool supported();

    // InterfaceList::load, with the interface's own components in place.
    void addComponents(int interfaceId);
    // ClientScriptList::get: the script to use for the cache's (null if it has none).
    Ref<ClientScript> script(int id, const Ref<ClientScript>& cached);
    // EnumTypeList::get: the settings' names; null for any other enum.
    static Ref<EnumType> names(int id);
};

} // namespace rt4

#endif
