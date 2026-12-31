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

void move(Client& client, const Ref<Component>& inventory, int from, int to) {
    enum { BANK = 206 };
    UniqueArray<int>& types = inventory->items.edit().objTypes;
    UniqueArray<int>& counts = inventory->items.edit().objCounts;
    const bool inserts = client.varps.inserting == 1 && inventory->clientCode == BANK && types.at(to) > 0;
    if (client.interfaces.getServerActiveProperties(*inventory).isObjReplaceEnabled()) {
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
    Packet& out = client.protocol.outboundBuffer;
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
    grabX = client_.mouse.clickX;
    grabY = client_.mouse.clickY;
    cycles = 0;
    isMoved = false;
    client_.interfaces.redraw(*inventory);
}

struct HeldItem::Hidden {
    Ref<Component> pressed;
    int pressedSlot = 0, pressedCycles = 0;
};

namespace {

typedef HeldItem::Hidden Hidden;

} // namespace

HeldItem::HeldItem(Client& client) : client_(client), hidden(new Hidden()) {}
HeldItem::~HeldItem() = default;

void HeldItem::press(int inventoryId, int which) {
    Hidden& my = *hidden;
    my.pressed = client_.interfaces.getComponent(inventoryId);
    my.pressedSlot = which;
    my.pressedCycles = 0;
    if (my.pressed != nullptr) client_.interfaces.redraw(*my.pressed);
}

bool HeldItem::isHeld(const Component& component, int which) { return inventory.get() == &component && slot == which; }

bool HeldItem::isPressed(const Component& component, int which) { Hidden& my = *hidden; return my.pressed.get() == &component && my.pressedSlot == which; }

void HeldItem::update() {
    Hidden& my = *hidden;
    if (my.pressed != nullptr && ++my.pressedCycles >= 15) {
        client_.interfaces.redraw(*my.pressed);
        my.pressed = nullptr;
    }

    const Ref<Component> held = inventory;
    if (held == nullptr) return;
    client_.interfaces.redraw(*held);
    if (std::abs(client_.mouse.lastMouseX - grabX) > 5 || std::abs(client_.mouse.lastMouseY - grabY) > 5) isMoved = true;
    cycles++;
    if (client_.mouse.pressedButton != 0) return;

    if (isMoved && cycles >= 5) {
        if (hovered == held && hoveredSlot != slot) move(client_, held, slot, hoveredSlot);
    } else {
        client_.miniMenu.click();
    }
    client_.mouse.clickButton = 0;
    my.pressedCycles = 10;
    inventory = nullptr;
}

} // namespace rt4
