// What the options of the right-click menu do: mostly, walking there and telling the server.
#ifndef RT4_UI_MENUACTIONS_H
#define RT4_UI_MENUACTIONS_H

#include "ui/MiniMenu.h"

namespace rt4 {

class Client;

class MenuActions {
public:
    // Those above 1000 are listed below the others, as are any with LATER added.
    enum Action {
        NPC_1 = 17, NPC_2 = 16, NPC_3 = 4, NPC_4 = 19, NPC_5 = 2, EXAMINE_NPC = 1007, ITEM_ON_NPC = 26, COMPONENT_ON_NPC = 45,
        PLAYER_1 = 30, PLAYER_2 = 6, PLAYER_3 = 31, PLAYER_4 = 29, PLAYER_5 = 10, PLAYER_6 = 44, PLAYER_7 = 37, PLAYER_8 = 57,
        ITEM_ON_PLAYER = 1, COMPONENT_ON_PLAYER = 15,
        LOC_1 = 42, LOC_2 = 50, LOC_3 = 49, LOC_4 = 46, LOC_5 = 1001, EXAMINE_LOC = 1004, ITEM_ON_LOC = 14, COMPONENT_ON_LOC = 38,
        GROUND_ITEM_1 = 21, GROUND_ITEM_2 = 34, GROUND_ITEM_3 = 18, GROUND_ITEM_4 = 20, GROUND_ITEM_5 = 24, EXAMINE_GROUND_ITEM = 1002,
        ITEM_ON_GROUND_ITEM = 33, COMPONENT_ON_GROUND_ITEM = 39,
        // Of an item in an inventory, and of the inventory for the item
        ITEM_1 = 47, ITEM_2 = 5, ITEM_3 = 43, ITEM_4 = 35, ITEM_5 = 58,
        INVENTORY_1 = 25, INVENTORY_2 = 23, INVENTORY_3 = 48, INVENTORY_4 = 7, INVENTORY_5 = 13,
        EXAMINE_ITEM = 1006, USE_ITEM = 22, ITEM_ON_ITEM = 40, COMPONENT_ON_ITEM = 3,
        BUTTON = 8, TOGGLE = 59, SET_VALUE = 51, CLOSE = 28, CONTINUE = 41, OPTION = 9, LATER_OPTION = 1003,
        USE_COMPONENT = 32, COMPONENT_ON_COMPONENT = 12,
        WALK = 60, COMPONENT_ON_TILE = 11, FACE_TILE = 36,
        CANCEL = 1005,
        LATER = 2000
    };

    static void run(Client& client, const MiniMenu::Entry& entry);
    static bool isOfInterface(int action);  // and not of the world
    static bool isOfItem(int action);       // in an inventory
};

} // namespace rt4

#endif
