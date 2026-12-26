#ifndef RT4_VARPDOMAIN_H
#define RT4_VARPDOMAIN_H

#include "config/UpdateLog.h"
#include "core/UniqueArray.h"

namespace rt4 {

// The player's variables, as the server keeps them, and the varbits that are some bits of one.
class VarpDomain {
public:
    static UniqueArray<int> varp;         // what the server said last
    static UniqueArray<int> activeVarps;  // what the client goes by
    static UpdateLog updates;
    // Three that the client itself has a use for:
    static int chatEffectsDisabled;
    static int mouseButtons;
    static int inserting;

    static void reset();
    static int getVarbit(int id);

    // The client changes one before the server does: for a moment, only an answer that comes after
    // it counts, and without one the server's old value comes back.
    static void setVarp(int id, int value);
    static void setVarbitClient(int id, int value);

    // The server's changes; update() takes them over.
    static void set(int value, int id);
    static void setVarbit(int value, int id);
    static void restoreAll();  // goes back to what the server said last

    static void update();
    static void refreshMagicVarp(int id);
};

} // namespace rt4

#endif
