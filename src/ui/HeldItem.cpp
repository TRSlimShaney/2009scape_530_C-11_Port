#include "ui/HeldItem.h"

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

Ref<Component> s_pressed;
int s_pressedSlot = 0, s_pressedCycles = 0;

void move(const Ref<Component>& inventory, int from, int to) {
    enum { BANK = 206 };
    UniqueArray<int>& types = inventory->objTypes;
    UniqueArray<int>& counts = inventory->objCounts;
    const bool inserts = VarpDomain::inserting == 1 && inventory->clientCode == BANK && types.at(to) > 0;
    if (InterfaceList::getServerActiveProperties(*inventory).isObjReplaceEnabled()) {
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
    Packet& out = Protocol::outboundBuffer;
    out.p1isaac(ClientProt::MOVE_ITEM);
    out.p2(from);
    out.ip4(inventory->id);
    out.p2add(to);
    out.p1sub(inserts ? 1 : 0);
}

} // namespace

Ref<Component> HeldItem::inventory;
int HeldItem::slot = 0;
int HeldItem::grabX = 0, HeldItem::grabY = 0;
int HeldItem::cycles = 0;
bool HeldItem::isMoved = false;
Ref<Component> HeldItem::hovered;
int HeldItem::hoveredSlot = 0;

void HeldItem::take(const Ref<Component>& from, int which) {
    inventory = from;
    slot = which;
    grabX = Mouse::clickX;
    grabY = Mouse::clickY;
    cycles = 0;
    isMoved = false;
    InterfaceList::redraw(*inventory);
}

void HeldItem::press(int inventoryId, int which) {
    s_pressed = InterfaceList::getComponent(inventoryId);
    s_pressedSlot = which;
    s_pressedCycles = 0;
    if (s_pressed != nullptr) InterfaceList::redraw(*s_pressed);
}

bool HeldItem::isHeld(const Component& component, int which) { return inventory.get() == &component && slot == which; }

bool HeldItem::isPressed(const Component& component, int which) { return s_pressed.get() == &component && s_pressedSlot == which; }

void HeldItem::update() {
    if (s_pressed != nullptr && ++s_pressedCycles >= 15) {
        InterfaceList::redraw(*s_pressed);
        s_pressed = nullptr;
    }

    const Ref<Component> held = inventory;
    if (held == nullptr) return;
    InterfaceList::redraw(*held);
    if (std::abs(Mouse::lastMouseX - grabX) > 5 || std::abs(Mouse::lastMouseY - grabY) > 5) isMoved = true;
    cycles++;
    if (Mouse::pressedButton != 0) return;

    if (isMoved && cycles >= 5) {
        if (hovered == held && hoveredSlot != slot) move(held, slot, hoveredSlot);
    } else {
        MiniMenu::click();
    }
    Mouse::clickButton = 0;
    s_pressedCycles = 10;
    inventory = nullptr;
}

} // namespace rt4
