// What the user has picked to use on something else: an item, or a component of an interface such as a spell.
#ifndef RT4_UI_SELECTION_H
#define RT4_UI_SELECTION_H

#include <memory>

#include "core/Object.h"
#include "core/Text.h"

namespace rt4 {

class Client;
class Component;
class ParamTable;

class Selection {
    Client& client_;

public:
    explicit Selection(Client& client);
    ~Selection();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Selection.cpp knows

    enum Kind { NONE, ITEM, COMPONENT };
    Kind kind = NONE;

    // An item, with its place
    int itemId = 0, itemSlot = 0, inventoryId = 0;
    Text itemName;

    // A component, by its id and which it is of those a script made
    enum Target { GROUND_ITEMS = 0x1, NPCS = 0x2, LOCS = 0x4, PLAYERS = 0x8, ITEMS = 0x10, COMPONENTS = 0x20, TILES = 0x40 };
    int componentId = 0, childId = -1;
    int targets = 0;  // what it can be used on
    int cursor = 0;
    Text verb, name;

    void pickItem(int inventoryId, int slot, int itemId);
    void pick(const Component& component);  // to let the user choose what to use it on
    void cancel();  // nothing is picked any more
    void clear();   // the same, without telling the interface

    bool isUsableOn(Target target) { return (targets & target) != 0; }
    bool isUsableOn(Target target, const ParamTable& params);  // some are only for things with a certain parameter
    Text verbOf(const Component& component);  // or null, if it can't be picked
};

} // namespace rt4

#endif
