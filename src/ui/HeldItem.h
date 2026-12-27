// An item in an inventory under the mouse: one that is held, to be dropped in another place, and one that
// was just used and looks pressed for a moment.
#ifndef RT4_UI_HELDITEM_H
#define RT4_UI_HELDITEM_H

#include <memory>

#include "core/Object.h"

namespace rt4 {

class Client;
class Component;

class HeldItem {
    Client& client_;

public:
    explicit HeldItem(Client& client);
    ~HeldItem();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only HeldItem.cpp knows

    Ref<Component> inventory;  // null if none is held
    int slot = 0;
    int grabX = 0, grabY = 0;  // where the mouse took it
    int cycles = 0;        // since then
    bool isMoved = false;      // far enough that it isn't a click

    Ref<Component> hovered;  // the inventory that the mouse was over in the last frame, or null
    int hoveredSlot = 0;

    void take(const Ref<Component>& inventory, int slot);
    void press(int inventoryId, int slot);
    bool isHeld(const Component& inventory, int slot);
    bool isPressed(const Component& inventory, int slot);
    void update();  // every cycle: lets go of it once the button is up
};

} // namespace rt4

#endif
