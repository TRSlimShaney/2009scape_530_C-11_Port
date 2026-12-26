// What the user has picked to use on something else: an item, or a component of an interface such as a spell.
#ifndef RT4_UI_SELECTION_H
#define RT4_UI_SELECTION_H

#include "core/Object.h"
#include "core/Text.h"

namespace rt4 {

class Component;
class ParamTable;

class Selection {
public:
    enum Kind { NONE, ITEM, COMPONENT };
    static Kind kind;

    // An item, with its place
    static int itemId, itemSlot, inventoryId;
    static Text itemName;

    // A component, by its id and which it is of those a script made
    enum Target { GROUND_ITEMS = 0x1, NPCS = 0x2, LOCS = 0x4, PLAYERS = 0x8, ITEMS = 0x10, COMPONENTS = 0x20, TILES = 0x40 };
    static int componentId, childId;
    static int targets;  // what it can be used on
    static int cursor;
    static Text verb, name;

    static void pickItem(int inventoryId, int slot, int itemId);
    static void pick(const Component& component);  // to let the user choose what to use it on
    static void cancel();  // nothing is picked any more
    static void clear();   // the same, without telling the interface

    static bool isUsableOn(Target target) { return (targets & target) != 0; }
    static bool isUsableOn(Target target, const ParamTable& params);  // some are only for things with a certain parameter
    static Text verbOf(const Component& component);  // or null, if it can't be picked
};

} // namespace rt4

#endif
