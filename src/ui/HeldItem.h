// An item in an inventory under the mouse: one that is held, to be dropped in another place, and one that
// was just used and looks pressed for a moment.
#ifndef RT4_UI_HELDITEM_H
#define RT4_UI_HELDITEM_H

#include "core/Object.h"

namespace rt4 {

class Component;

class HeldItem {
public:
    static Ref<Component> inventory;  // null if none is held
    static int slot;
    static int grabX, grabY;  // where the mouse took it
    static int cycles;        // since then
    static bool isMoved;      // far enough that it isn't a click

    static Ref<Component> hovered;  // the inventory that the mouse was over in the last frame, or null
    static int hoveredSlot;

    static void take(const Ref<Component>& inventory, int slot);
    static void press(int inventoryId, int slot);
    static bool isHeld(const Component& inventory, int slot);
    static bool isPressed(const Component& inventory, int slot);
    static void update();  // every cycle: lets go of it once the button is up
};

} // namespace rt4

#endif
