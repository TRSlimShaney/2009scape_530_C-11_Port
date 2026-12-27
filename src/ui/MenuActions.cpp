#include "ui/MenuActions.h"

#include <algorithm>
#include <iterator>

#include "client/Client.h"
#include "config/NpcType.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/VarpDomain.h"
#include "core/Arithmetic.h"
#include "core/Object.h"
#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/Chat.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/Cross.h"
#include "ui/HeldItem.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMap.h"
#include "ui/Selection.h"
#include "world/Camera.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/PathFinder.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/TilePick.h"
#include "world/User.h"

namespace rt4 {

namespace {

typedef MiniMenu::Entry Entry;

// What the server is told is a packet with a few numbers, each written in some way.
enum Number { END, ID, X, Y, SLOT, PARENT, USED_ITEM, USED_SLOT, USED_INVENTORY, USED_COMPONENT, USED_CHILD };

struct Field {
    Number number;
    void (Packet::*write)(int);
};

// What is done first
enum Target {
    NPC, PLAYER,      // walks next to them, if they are still there
    LOC,              // walks to it
    REACHED_LOC,      // the same; nothing is sent if there is no way
    GROUND_ITEM,      // walks onto it, or next to it
    ITEM,             // makes it look pressed
    ELSEWHERE         // nothing
};

struct Request {
    MenuActions::Action action;
    Target target;
    int opcode;
    Field fields[6];
};

typedef MenuActions A;
typedef Packet P;

const Request REQUESTS[] = {
    {A::NPC_1, NPC, 78, {{ID, &P::ip2}}},
    {A::NPC_2, NPC, 3, {{ID, &P::ip2add}}},
    {A::NPC_3, NPC, 148, {{ID, &P::p2add}}},
    {A::NPC_4, NPC, 30, {{ID, &P::p2}}},
    {A::NPC_5, NPC, 218, {{ID, &P::ip2}}},
    {A::ITEM_ON_NPC, NPC, 115, {{USED_INVENTORY, &P::mp4}, {USED_SLOT, &P::ip2}, {ID, &P::ip2}, {USED_ITEM, &P::ip2add}}},
    {A::COMPONENT_ON_NPC, NPC, 239, {{USED_COMPONENT, &P::ip4}, {USED_CHILD, &P::p2add}, {ID, &P::ip2add}}},

    {A::PLAYER_1, PLAYER, 68, {{ID, &P::ip2add}}},
    {A::PLAYER_2, PLAYER, 106, {{ID, &P::p2}}},
    {A::PLAYER_3, PLAYER, 71, {{ID, &P::ip2add}}},
    {A::PLAYER_4, PLAYER, 180, {{ID, &P::ip2add}}},
    {A::PLAYER_5, PLAYER, 4, {{ID, &P::ip2}}},
    {A::PLAYER_6, PLAYER, 133, {{ID, &P::ip2}}},
    {A::PLAYER_7, PLAYER, 114, {{ID, &P::ip2add}}},
    {A::PLAYER_8, PLAYER, 175, {{ID, &P::p2add}}},
    {A::ITEM_ON_PLAYER, PLAYER, 248, {{ID, &P::ip2add}, {USED_ITEM, &P::p2}, {USED_SLOT, &P::p2}, {USED_INVENTORY, &P::mp4}}},
    {A::COMPONENT_ON_PLAYER, PLAYER, 195, {{USED_CHILD, &P::p2add}, {USED_COMPONENT, &P::ip4}, {ID, &P::ip2add}}},

    {A::LOC_1, LOC, 254, {{X, &P::ip2}, {ID, &P::p2add}, {Y, &P::p2}}},
    {A::LOC_2, LOC, 194, {{Y, &P::ip2add}, {X, &P::ip2}, {ID, &P::p2}}},
    {A::LOC_3, LOC, 84, {{ID, &P::ip2add}, {Y, &P::ip2add}, {X, &P::ip2}}},
    {A::LOC_4, LOC, 247, {{Y, &P::ip2}, {X, &P::ip2add}, {ID, &P::p2}}},
    {A::LOC_5, LOC, 170, {{ID, &P::ip2add}, {X, &P::ip2add}, {Y, &P::ip2add}}},
    {A::ITEM_ON_LOC, REACHED_LOC, 134, {{X, &P::p2add}, {USED_ITEM, &P::p2}, {Y, &P::ip2}, {USED_SLOT, &P::p2}, {USED_INVENTORY, &P::mp4}, {ID, &P::p2add}}},
    {A::COMPONENT_ON_LOC, REACHED_LOC, 233, {{Y, &P::ip2add}, {X, &P::p2add}, {USED_CHILD, &P::ip2add}, {USED_COMPONENT, &P::imp4}, {ID, &P::p2add}}},

    {A::GROUND_ITEM_1, GROUND_ITEM, 228, {{ID, &P::p2}, {X, &P::ip2}, {Y, &P::ip2add}}},
    {A::GROUND_ITEM_2, GROUND_ITEM, 109, {{Y, &P::ip2}, {X, &P::p2}, {ID, &P::ip2add}}},
    {A::GROUND_ITEM_3, GROUND_ITEM, 66, {{X, &P::ip2}, {ID, &P::p2}, {Y, &P::ip2add}}},
    {A::GROUND_ITEM_4, GROUND_ITEM, 33, {{ID, &P::p2}, {X, &P::p2}, {Y, &P::ip2}}},
    {A::GROUND_ITEM_5, GROUND_ITEM, 48, {{X, &P::p2add}, {ID, &P::ip2add}, {Y, &P::ip2}}},
    {A::ITEM_ON_GROUND_ITEM, GROUND_ITEM, 101, {{X, &P::ip2add}, {USED_SLOT, &P::ip2}, {USED_ITEM, &P::ip2}, {ID, &P::ip2}, {Y, &P::ip2add}, {USED_INVENTORY, &P::mp4}}},
    {A::COMPONENT_ON_GROUND_ITEM, GROUND_ITEM, 73, {{USED_COMPONENT, &P::imp4}, {Y, &P::p2}, {ID, &P::ip2add}, {X, &P::ip2add}, {USED_CHILD, &P::ip2}}},

    {A::ITEM_1, ITEM, 156, {{SLOT, &P::ip2add}, {ID, &P::p2add}, {PARENT, &P::ip4}}},
    {A::ITEM_2, ITEM, 55, {{ID, &P::ip2}, {SLOT, &P::p2add}, {PARENT, &P::imp4}}},
    {A::ITEM_3, ITEM, 153, {{PARENT, &P::ip4}, {SLOT, &P::ip2}, {ID, &P::ip2}}},
    {A::ITEM_4, ITEM, 161, {{PARENT, &P::ip4}, {ID, &P::ip2add}, {SLOT, &P::ip2add}}},
    {A::ITEM_5, ITEM, 135, {{ID, &P::p2add}, {SLOT, &P::p2add}, {PARENT, &P::mp4}}},
    {A::INVENTORY_1, ITEM, 81, {{SLOT, &P::p2add}, {ID, &P::p2}, {PARENT, &P::imp4}}},
    {A::INVENTORY_2, ITEM, 206, {{ID, &P::p2add}, {SLOT, &P::ip2}, {PARENT, &P::ip4}}},
    {A::INVENTORY_3, ITEM, 154, {{SLOT, &P::ip2}, {PARENT, &P::imp4}, {ID, &P::ip2add}}},
    {A::INVENTORY_4, ITEM, 85, {{PARENT, &P::imp4}, {SLOT, &P::p2}, {ID, &P::p2add}}},
    {A::INVENTORY_5, ITEM, 6, {{PARENT, &P::p4}, {SLOT, &P::p2add}, {ID, &P::ip2}}},
    {A::ITEM_ON_ITEM, ITEM, 27, {{USED_SLOT, &P::p2}, {PARENT, &P::ip4}, {SLOT, &P::ip2}, {USED_INVENTORY, &P::ip4}, {USED_ITEM, &P::ip2add}, {ID, &P::ip2add}}},
    {A::COMPONENT_ON_ITEM, ITEM, 253, {{USED_COMPONENT, &P::ip4}, {SLOT, &P::ip2add}, {PARENT, &P::ip4}, {ID, &P::p2add}, {USED_CHILD, &P::ip2}}},

    {A::COMPONENT_ON_COMPONENT, ELSEWHERE, 82, {{USED_CHILD, &P::p2}, {PARENT, &P::imp4}, {USED_COMPONENT, &P::p4}, {SLOT, &P::ip2add}}},
};

enum { EXAMINE_ITEM_TYPE = 92, EXAMINE_LOC_TYPE = 94, EXAMINE_NPC_TYPE = 72, BUTTON_CLICK = 10, CONTINUE_CLICK = 132 };

int numberOf(Number number, const Entry& e, int id) {
    switch (number) {
    case ID: return id;
    case X: return theClient().camera.originX + e.a;
    case Y: return theClient().camera.originY + e.b;
    case SLOT: return e.a;
    case PARENT: return e.b;
    case USED_ITEM: return theClient().selection.itemId;
    case USED_SLOT: return theClient().selection.itemSlot;
    case USED_INVENTORY: return theClient().selection.inventoryId;
    case USED_COMPONENT: return theClient().selection.componentId;
    case USED_CHILD: return theClient().selection.childId;
    default: return 0;
    }
}

bool walkTo(const PathingEntity* who) {
    if (who == nullptr) return false;
    theClient().pathFinder.walkNextTo(who->steps[0].x, who->steps[0].y);
    theClient().cross.show(Cross::ACT);
    return true;
}

void send(const Request& request, const Entry& e) {
    int id = (int)e.key;
    switch (request.target) {
    case NPC:
        if (!walkTo(theClient().npcs.npcs.at(id).get())) return;
        break;
    case PLAYER:
        if (!walkTo(theClient().players.players.at(id).get())) return;
        break;
    case LOC:
    case REACHED_LOC:
        id = (int)(e.key >> 32) & 0x7FFFFFFF;
        if (!theClient().pathFinder.walkToLoc(e.key, e.a, e.b) && request.target == REACHED_LOC) return;
        break;
    case GROUND_ITEM:
        if (theClient().game == 1 && request.action != MenuActions::ITEM_ON_GROUND_ITEM && request.action != MenuActions::COMPONENT_ON_GROUND_ITEM) theClient().pathFinder.walkNextTo(e.a, e.b);
        else theClient().pathFinder.walkToOrNextTo(e.a, e.b);
        theClient().cross.show(Cross::ACT);
        break;
    case ITEM:
        theClient().heldItem.press(e.b, e.a);
        break;
    case ELSEWHERE:
        break;
    }
    Packet& out = theClient().protocol.outboundBuffer;
    out.p1isaac(request.opcode);
    for (const Field& field : request.fields) {
        if (field.number != END) (out.*field.write)(numberOf(field.number, e, id));
    }
}

void examine(int opcode, int id) {
    theClient().protocol.outboundBuffer.p1isaac(opcode);
    if (opcode == EXAMINE_NPC_TYPE) theClient().protocol.outboundBuffer.p2(id);
    else theClient().protocol.outboundBuffer.ip2add(id);
}

void examineItem(const Entry& e) {
    const int MANY = 100000;  // their number is told instead
    const Ref<Component> inventory = theClient().interfaces.getComponent(e.b);
    const int id = (int)e.key, count = inventory == nullptr ? 0 : inventory->objCounts.at(e.a);
    if (count < MANY) examine(EXAMINE_ITEM_TYPE, id);
    else theClient().chat.add("", 0, Text::number(count) + " x " + theClient().objTypes.get(id)->name);
    theClient().heldItem.press(e.b, e.a);
}

void examineNpc(int id) {
    theClient().cross.show(Cross::ACT);
    const Ref<Npc> npc = theClient().npcs.npcs.at(id);
    if (npc == nullptr) return;
    const Ref<NpcType> type = npc->type->variants ? npc->type->getVariant() : npc->type;
    if (type != nullptr) examine(EXAMINE_NPC_TYPE, type->id);
}

// A click on the ground, or on the minimap
void walk(const Entry& e) {
    if (!e.isOnMap()) {
        theClient().tilePick.start(e.a, e.b, TilePick::WALK);
    } else if (theClient().cheats.isTeleportKeyDown()) {
        theClient().cheats.teleport(theClient().camera.originX + e.a, theClient().camera.originY + e.b, theClient().user.plane);
    } else if (theClient().pathFinder.walkToOrNear(e.a, e.b, PathFinder::MINIMAP_CLICK)) {
        Packet& out = theClient().protocol.outboundBuffer;
        out.p1(theClient().miniMap.clickX);
        out.p1(theClient().miniMap.clickY);
        out.p2(truncToInt(theClient().camera.yaw));
        out.p1(57);
        out.p1(theClient().miniMap.extraAngle);
        out.p1(theClient().miniMap.extraZoom);
        out.p1(89);
        out.p2(theClient().players.self->xFine);
        out.p2(theClient().players.self->yFine);
        out.p1(theClient().pathFinder.endsNearby ? 1 : 0);
        out.p1(63);
    }
}

void useComponentOn(const Entry& e) {
    if (!e.isOnMap()) {
        theClient().tilePick.start(e.a, e.b, TilePick::USE_SELECTION);
        return;
    }
    Packet& out = theClient().protocol.outboundBuffer;
    out.p1isaac(ClientProt::USE_ON_TILE);
    out.mp4(theClient().selection.componentId);
    out.p2add(theClient().camera.originX + e.a);
    out.ip2add(theClient().selection.childId);
    out.p2add(theClient().camera.originY + e.b);
}

void face(const Entry& e) {
    if (!e.isOnMap()) {
        theClient().tilePick.start(e.a, e.b, TilePick::FACE);
    } else if (theClient().cheats.isTeleportKeyDown()) {
        theClient().cheats.teleport(theClient().camera.originX + e.a, theClient().camera.originY + e.b, theClient().user.plane);
    } else {
        Packet& out = theClient().protocol.outboundBuffer;
        out.p1isaac(ClientProt::CHOOSE_TILE);
        out.p2(theClient().camera.originY + e.b);
        out.p2(theClient().camera.originX + e.a);
    }
}

void clickButton(int componentId) {
    theClient().protocol.outboundBuffer.p1isaac(BUTTON_CLICK);
    theClient().protocol.outboundBuffer.p4(componentId);
}

// Buttons for a setting change it here, too, without waiting for the server.
void changeSetting(int componentId, bool isToggle) {
    enum { SETTING = 5 };  // in an old script
    clickButton(componentId);
    const Component& button = *theClient().interfaces.getComponent(componentId);
    if (button.valueScripts.empty() || button.valueScripts[0][0] != SETTING) return;
    const int setting = button.valueScripts[0][1], before = theClient().varps.activeVarps.at(setting);
    const int value = isToggle ? 1 - before : button.comparedWith[0];
    if (value == before) return;
    theClient().varps.activeVarps.at(setting) = value;
    theClient().varps.refreshMagicVarp(setting);
}

void continueDialogue(const Entry& e) {
    if (theClient().interfaces.waitingComponent != nullptr) return;
    Packet& out = theClient().protocol.outboundBuffer;
    out.p1isaac(CONTINUE_CLICK);
    out.imp4(e.b);
    out.ip2(e.a);
    theClient().interfaces.waitingComponent = theClient().interfaces.getComponent(e.b, e.a);
    theClient().interfaces.redraw(*theClient().interfaces.waitingComponent);
}

} // namespace

void MenuActions::run(const MiniMenu::Entry& entry) {
    const Entry e = entry;  // the menu may change
    const int action = e.action % LATER, id = (int)e.key;
    for (const Request& request : REQUESTS) {
        if (request.action == action) send(request, e);
    }
    switch (action) {
    case WALK: walk(e); break;
    case COMPONENT_ON_TILE: useComponentOn(e); break;
    case FACE_TILE: face(e); break;
    case EXAMINE_NPC: examineNpc(id); break;
    case EXAMINE_ITEM: examineItem(e); break;
    case EXAMINE_GROUND_ITEM:
    case EXAMINE_LOC:
        theClient().cross.show(Cross::ACT);
        examine(action == EXAMINE_LOC ? EXAMINE_LOC_TYPE : EXAMINE_ITEM_TYPE, id);
        break;
    case CLOSE: ClientProt::closeWidget(); break;
    case CONTINUE: continueDialogue(e); break;
    case OPTION:
    case LATER_OPTION: ClientProt::sendButtonClick(e.name, e.a, id, e.b); break;
    case SET_VALUE: changeSetting(e.b, false); break;
    case TOGGLE: changeSetting(e.b, true); break;
    case BUTTON:
        if (ClientProt::isForServer(*theClient().interfaces.getComponent(e.b))) clickButton(e.b);
        break;
    case USE_ITEM: theClient().selection.pickItem(e.b, e.a, id); return;
    case USE_COMPONENT: {
        const Ref<Component> component = theClient().interfaces.getComponent(e.b, e.a);
        if (component != nullptr) theClient().selection.pick(*component);
        return;
    }
    }
    theClient().selection.cancel();
}

bool MenuActions::isOfItem(int action) {
    static const int ACTIONS[] = {ITEM_1, ITEM_2, ITEM_3, ITEM_4, ITEM_5, INVENTORY_1, INVENTORY_2, INVENTORY_3, INVENTORY_4, INVENTORY_5, USE_ITEM, EXAMINE_ITEM};
    return std::find(std::begin(ACTIONS), std::end(ACTIONS), action) != std::end(ACTIONS);
}

bool MenuActions::isOfInterface(int action) {
    static const int ACTIONS[] = {ITEM_ON_ITEM, COMPONENT_ON_ITEM, BUTTON, TOGGLE, SET_VALUE, CLOSE, CONTINUE, OPTION, LATER_OPTION, USE_COMPONENT, COMPONENT_ON_COMPONENT};
    return isOfItem(action) || std::find(std::begin(ACTIONS), std::end(ACTIONS), action) != std::end(ACTIONS);
}

} // namespace rt4
