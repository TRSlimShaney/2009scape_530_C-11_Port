// Not in Java: an SMAA control in the graphics options, beside the original Anti-aliasing one.
//
// The options screens (interface 742 in game, 744 on the login screen) and their scripts come from
// the server's cache. When one loads, its Anti-aliasing control is copied, and the scripts that fill
// it in, take a choice and close the other lists are given counterparts for the copy, under ids no
// cache has. A cache whose screens or scripts aren't the ones known here is left as it is.
#ifndef RT4_SMAAMENU_H
#define RT4_SMAAMENU_H

#include "jvm/jvm.h"
#include "platform/Smaa.h"

namespace rt4 {

class ClientScript;
class EnumType;

class SmaaMenu {
public:
    // Script instructions of the control's own.
    static constexpr jint OP_SET = 6090;        // (preset)
    static constexpr jint OP_GET = 6190;        // -> preset
    static constexpr jint OP_SUPPORTED = 6191;  // -> 1 if the HD renderer can do it

    // Off until the client starts, so that the tests see the cache's own screens.
    static jboolean enabled;

    // Uses a setting from now on and saves it with the preferences.
    static void set(platform::Smaa::Preset preset);
    static jboolean supported();

    // InterfaceList::load, with the interface's own components in place.
    static void addComponents(jint interfaceId);
    // ClientScriptList::get: the script to use for the cache's (null if it has none).
    static jvm::Ref<ClientScript> script(jint id, const jvm::Ref<ClientScript>& cached);
    // EnumTypeList::get: the settings' names; null for any other enum.
    static jvm::Ref<EnumType> names(jint id);
};

} // namespace rt4

#endif
