// The small programs in the older interfaces (Component::valueScripts), each of which works out one number:
// a skill, how many of an item there are, and so on.
#ifndef RT4_SCRIPT_OLDSCRIPTS_H
#define RT4_SCRIPT_OLDSCRIPTS_H

#include "core/Text.h"

namespace rt4 {

class Client;
class Component;

class OldScripts {
public:
    static int run(Client& client, const Component& component, int index);  // -1 if it fails, -2 if there is none
    static bool isActive(Client& client, const Component& component);  // all its conditions are met, so that it looks different
    static Text fillIn(Client& client, const Component& component, Text text);  // %1 to %5: a script's number. %dns: of the last login
};

} // namespace rt4

#endif
