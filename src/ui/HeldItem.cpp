#include "ui/HeldItem.h"

#include "client/Client.h"
#include <cstdlib>

#include "config/ServerActiveProperties.h"
#include "config/VarpDomain.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"

namespace rt4 {

namespace {

void move(const Ref<Component>& inventory, int from, int to) {
    enum { BANK = 206 };
    UniqueArray<int>& types = inventory->objTypes;
    UniqueArray<int>& counts = inventory->objCounts;
    const bool inserts = theClient().varps.inserting == 1 && inventory->clientCode == BANK && types.at(to) > 0;
    if (theClient().interfaces.getServerActiveProperties(*inventory).isObjReplaceEnabled()) {
        types.at(to) = types.at(from);
        counts[to] = counts[from];
        types.at(from) = -1;
        counts[from] = 0;
    } else if (inserts) {
        for (int at = to; at != from;) {
            const int next = at < from ? at + 1 : at - 1;
            inventory->swapObjs(next, at);
            at = next;
        }
    } else {
        inventory->swapObjs(to, from);
    }
    Packet& out = theClient().protocol.outboundBuffer;
    out.p1isaac(ClientProt::MOVE_ITEM);
    out.p2(from);
    out.ip4(inventory->id);
    out.p2add(to);
    out.p1sub(inserts ? 1 : 0);
}

} // namespace

void HeldItem::take(const Ref<Component>& from, int which) {
    inventory = from;
    slot = which;
    grabX = theClient().mouse.clickX;
    grabY = theClient().mouse.clickY;
    cycles = 0;
    isMoved = false;
    theClient().interfaces.redraw(*inventory);
}

struct HeldItem::Hidden {
    Ref<Component> pressed;
    int pressedSlot = 0, pressedCycles = 0;
};

namespace {

typedef HeldItem::Hidden Hidden;

} // namespace

HeldItem::HeldItem() : hidden(new Hidden()) {}
HeldItem::~HeldItem() = default;

void HeldItem::press(int inventoryId, int which) {
    Hidden& my = *hidden;
    my.pressed = theClient().interfaces.getComponent(inventoryId);
    my.pressedSlot = which;
    my.pressedCycles = 0;
    if (my.pressed != nullptr) theClient().interfaces.redraw(*my.pressed);
}

bool HeldItem::isHeld(const Component& component, int which) { return inventory.get() == &component && slot == which; }

bool HeldItem::isPressed(const Component& component, int which) { Hidden& my = *hidden; return my.pressed.get() == &component && my.pressedSlot == which; }

void HeldItem::update() {
    Hidden& my = *hidden;
    if (my.pressed != nullptr && ++my.pressedCycles >= 15) {
        theClient().interfaces.redraw(*my.pressed);
        my.pressed = nullptr;
    }

    const Ref<Component> held = inventory;
    if (held == nullptr) return;
    theClient().interfaces.redraw(*held);
    if (std::abs(theClient().mouse.lastMouseX - grabX) > 5 || std::abs(theClient().mouse.lastMouseY - grabY) > 5) isMoved = true;
    cycles++;
    if (theClient().mouse.pressedButton != 0) return;

    if (isMoved && cycles >= 5) {
        if (hovered == held && hoveredSlot != slot) move(held, slot, hoveredSlot);
    } else {
        theClient().miniMenu.click();
    }
    theClient().mouse.clickButton = 0;
    my.pressedCycles = 10;
    inventory = nullptr;
}

} // namespace rt4
