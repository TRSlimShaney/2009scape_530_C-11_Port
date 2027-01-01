// What the server does to the interfaces. A component's number is that of its interface, times 65536, and
// its own. Most of these have a number that the client sends back when the change is done (setVerifyId).
#include <algorithm>
#include <cstdint>
#include <vector>

#include "config/Inv.h"
#include "client/Client.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/ServerActiveProperties.h"
#include "core/Arithmetic.h"
#include "core/Object.h"
#include "core/Packet.h"
#include "gamepad/PadKeys.h"
#include "net/Protocol.h"
#include "net/ServerPackets.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Component.h"
#include "ui/OpenInterfaces.h"
#include "ui/DelayedStateChange.h"
#include "ui/InterfaceList.h"
#include "ui/WorldMap.h"
#include "ui/InterfaceLayout.h"
#include "ui/InterfaceAnimation.h"
#include "ui/ScreenAreas.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"
#include "ui/WelcomeScreen.h"

namespace rt4 {

namespace {

typedef DelayedStateChange Change;

// Which interfaces there are

void openTop(Client& client, Packet& in, int) {
    const int interface = in.ig2add(), reset = in.g1add();
    client.protocol.setVerifyId(in.ig2add());
    client.interfaces.checkId(interface);
    if (reset == 2) client.worldMap.reset();
    client.welcomeScreen.topOpened();
    client.interfaces.topLevelInterface = interface;
    client.fitConsolePicture();
    InterfaceAnimation::restart(client, interface);
    InterfaceLayout::fitAll(client, false);
    client.interfaces.runOnLoadScripts(interface);
    client.screenAreas.redrawAll();
}

void openSub(Client& client, Packet& in, int) {
    const int type = in.g1(), parent = in.mg4(), verifyId = in.g2add(), interface = in.g2();
    client.protocol.setVerifyId(verifyId);
    const OpenInterface* const before = client.interfaces.openInterfaces.get(parent);
    client.interfaces.checkId(interface);
    if (client.welcomeScreen.skips(interface, parent, type)) return;
    if (before != nullptr) client.interfaces.close(*before, before->interfaceId != interface);
    client.interfaces.open(interface, parent, type);
}

void closeSub(Client& client, Packet& in, int) {
    const int verifyId = in.g2(), parent = in.g4();
    client.protocol.setVerifyId(verifyId);
    const OpenInterface* const open = client.interfaces.openInterfaces.get(parent);
    if (open != nullptr) client.interfaces.close(*open, true);
    client.interfaces.endPleaseWait();
}

void moveSub(Client& client, Packet& in, int) {
    const int from = in.img4(), verifyId = in.g2add(), to = in.img4();
    client.protocol.setVerifyId(verifyId);
    OpenInterfaces& all = client.interfaces.openInterfaces;
    const OpenInterface *const moved = all.get(from), *const before = all.get(to);
    const bool isMoved = moved != nullptr;
    const OpenInterface now = isMoved ? OpenInterface{to, moved->interfaceId, moved->type} : OpenInterface();
    if (before != nullptr) client.interfaces.close(*before, !isMoved || before->interfaceId != now.interfaceId);
    if (isMoved) {
        all.remove(from);
        all.put(now);
    }
    if (const Ref<Component> component = client.interfaces.getComponent(from)) client.interfaces.redraw(*component);
    if (const Ref<Component> component = client.interfaces.getComponent(to)) {
        client.interfaces.redraw(*component);
        InterfaceLayout::fitContents(client, *component, true);
    }
    if (client.interfaces.topLevelInterface != -1) client.interfaces.runScripts(InterfaceList::OPENED_OR_CLOSED, client.interfaces.topLevelInterface);
}

// Scripts and their variables

void runScript(Client& client, Packet& in, int) {
    const int verifyId = in.g2();
    const Text types = in.gjstr();
    ScriptCall call(types.length() + 1);
    for (int i = types.length() - 1; i >= 0; i--) {
        if (types.charAt(i) == 's') call[i + 1] = in.gjstr();
        else call[i + 1] = in.g4();
    }
    call[0] = in.g4();
    client.protocol.setVerifyId(verifyId);
    ScriptRunner::run(client, HookRequest(nullptr, call));
    client.padKeys.script(call[0].number);
}

void runTimerScripts(Client& client, Packet&, int) {
    if (client.interfaces.topLevelInterface != -1) client.interfaces.runScripts(InterfaceList::DIALOG_ABORTED, client.interfaces.topLevelInterface);
}

void setVarc(Client& client, Packet& in, int) {
    const int verifyId = in.ig2(), value = in.g1neg(), id = in.ig2add();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::VARC, id, value);
}

void setVarcLarge(Client& client, Packet& in, int) {
    const int verifyId = in.ig2add(), value = in.g4(), id = in.g2add();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::VARC, id, value);
}

void setVarcString(Client& client, Packet& in, int) {
    const int id = in.ig2(), verifyId = in.g2add();
    const Text text = in.gjstr();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::VARC_STRING, id, text);
}

void setVarcStringLong(Client& client, Packet& in, int) {
    const int verifyId = in.g2();
    const Text text = in.gjstr();
    const int id = in.ig2add();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::VARC_STRING, id, text);
}

// What a component looks like

void setText(Client& client, Packet& in, int) {
    const int component = in.mg4();
    const Text text = in.gjstr();
    client.protocol.setVerifyId(in.g2add());
    client.stateChanges.fromServer(Change::TEXT, component, text);
}

void setHidden(Client& client, Packet& in, int) {
    const int isHidden = in.g1neg(), verifyId = in.g2(), component = in.ig4();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::HIDDEN, component, isHidden);
}

void setColor(Client& client, Packet& in, int) {
    const int component = in.img4(), verifyId = in.g2add(), color = in.ig2add();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::COLOR, component, color);
}

void setPosition(Client& client, Packet& in, int) {
    const int verifyId = in.g2add(), component = in.ig4(), x = in.g2b(), y = in.g2badd();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::POSITION, component, x, y);
}

void setScroll(Client& client, Packet& in, int) {
    const int component = in.mg4(), position = in.ig2(), verifyId = in.g2();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::SCROLL, component, position);
}

void setAnimation(Client& client, Packet& in, int) {
    const int component = in.mg4(), seq = in.ig2b(), verifyId = in.g2add();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::ANIMATION, component, seq);
}

void setView(Client& client, Packet& in, int) {
    const int xAngle = in.g2(), verifyId = in.g2add(), zoom = in.ig2add(), yAngle = in.ig2add(), component = in.g4();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::VIEW, component, xAngle, yAngle, zoom);
}

void setRotation(Client& client, Packet& in, int) {
    const int component = in.mg4(), verifyId = in.g2add(), xSpeed = in.g2(), ySpeed = in.g2add();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::ROTATION, component, (xSpeed << 16) + ySpeed);
}

void setModel(Client& client, Packet& in, int) {
    const int component = in.ig4(), verifyId = in.ig2add(), model = in.g2add();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::MODEL, component, Component::FROM_CACHE, -1, idOrNone(model));
}

void setNpcHead(Client& client, Packet& in, int) {
    const int npc = in.g2add(), component = in.ig4(), verifyId = in.ig2();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::MODEL, component, Component::NPC_HEAD, -1, idOrNone(npc));
}

void setPlayerHead(Client& client, Packet& in, int) {
    const int verifyId = in.ig2add(), component = in.img4();
    client.protocol.setVerifyId(verifyId);
    const Owned<PlayerAppearance>& appearance = client.players.self->appearance;
    client.stateChanges.fromServer(Change::MODEL, component, Component::PLAYER_HEAD, -1, appearance == nullptr ? 0 : appearance->getAppearanceHash(client));
}

void setOtherHead(Client& client, Packet& in, int) {
    const int verifyId = in.g2add(), component = in.mg4(), first = in.ig2add(), second = in.ig2(), third = in.ig2add();
    client.protocol.setVerifyId(verifyId);
    client.stateChanges.fromServer(Change::MODEL, component, Component::OTHER_HEAD, first, second << 16 | third);
}

void setObject(Client& client, Packet& in, int) {
    const int count = in.g4(), id = in.mg4(), obj = idOrNone(in.ig2add());  // an old component has a zoom instead of the count
    client.protocol.setVerifyId(in.ig2());
    Component& component = client.interfaces.needComponent(id);
    if (component.isNewer) {
        client.stateChanges.fromServer(Change::OBJECT, id, obj, count);
        const Ref<ObjType> type = client.objTypes.get(obj);
        client.stateChanges.fromServer(Change::VIEW, id, type->xAngle2D, type->yAngle2D, type->zoom2d);
        client.stateChanges.fromServer(Change::MODEL_OFFSET, id, type->xOffset2D, type->zAngle2D, type->yOffset2D);
    } else if (obj == -1) {
        component.model.set(&Component::ModelView::kind, Component::NO_MODEL);
    } else {
        const Ref<ObjType> type = client.objTypes.get(obj);
        component.model.set(&Component::ModelView::kind, Component::OBJECT);
        component.model.set(&Component::ModelView::id, obj);
        component.model.set(&Component::ModelView::xAngle, type->xAngle2D);
        component.model.set(&Component::ModelView::yAngle, type->yAngle2D);
        component.model.set(&Component::ModelView::zoom, divide(type->zoom2d * 100, count));
        client.interfaces.redraw(component);
    }
}

// What can be done with a component and its children, from one slot to another; -1 is itself.
template <typename Function>
void changeProperties(Client& client, int component, int from, int to, Function change) {
    for (int slot = from; slot <= to; slot++) {
        const int64_t key = ((int64_t)component << 32) + slot;
        const auto before = client.interfaces.properties.find(key);
        ServerActiveProperties now;
        if (before != client.interfaces.properties.end()) now = before->second;
        else if (slot == -1) now = client.interfaces.needComponent(component).properties;
        change(now.events, now.targetParam);
        client.interfaces.properties[key] = now;
    }
}

void setEvents(Client& client, Packet& in, int) {
    const int verifyId = in.ig2(), to = in.ig2(), component = in.g4(), from = in.g2add(), newEvents = in.img4();
    client.protocol.setVerifyId(verifyId);
    changeProperties(client, component, idOrNone(from), idOrNone(to), [newEvents](int& events, int&) { events = newEvents; });
}

void setTargetParam(Client& client, Packet& in, int) {
    const int param = in.ig2add(), component = in.ig4(), verifyId = in.g2add(), to = in.ig2(), from = in.g2add();
    client.protocol.setVerifyId(verifyId);
    changeProperties(client, component, idOrNone(from), idOrNone(to), [param](int&, int& targetParam) { targetParam = param; });
}

// Inventories. Some are shown by a component, too (or a number less than 0). Their items count from 1.

int readInventory(Client& client, Packet& in, Ref<Component>& component) {
    const int id = in.g4(), inventory = in.g2();
    if (id >= 0) component = client.interfaces.getComponent(id);
    return id < -70000 ? inventory + 32768 : inventory;
}

void setSlot(Client& client, int inventory, const Ref<Component>& component, int slot, int obj, int count) {
    if (component != nullptr && slot >= 0 && slot < component->items->objTypes.length()) {
        component->items.edit().objTypes.at(slot) = obj;
        component->items.edit().objCounts.at(slot) = count;
    }
    client.inventories.set(inventory, slot, obj - 1, count);
}

void finishInventory(Client& client, int inventory, const Ref<Component>& component) {
    if (component != nullptr) client.interfaces.redraw(*component);
    client.interfaces.redrawOlder();
    client.inventories.updates.add(inventory & 0x7FFF);
}

void setInventory(Client& client, Packet& in, int) {
    Ref<Component> component;
    const int inventory = readInventory(client, in, component);
    if (component != nullptr) {
        std::fill(component->items.edit().objTypes.begin(), component->items.edit().objTypes.end(), 0);
        std::fill(component->items.edit().objCounts.begin(), component->items.edit().objCounts.end(), 0);
    }
    client.inventories.empty(inventory);
    const int size = in.g2();
    for (int slot = 0; slot < size; slot++) {
        int count = in.g1sub();
        if (count == 255) count = in.g4();
        setSlot(client, inventory, component, slot, in.g2(), count);
    }
    finishInventory(client, inventory, component);
}

void setInventorySlots(Client& client, Packet& in, int length) {
    Ref<Component> component;
    const int inventory = readInventory(client, in, component);
    while (in.offset < length) {
        const int slot = in.gsmarts(), obj = in.g2();
        int count = obj == 0 ? 0 : in.g1();
        if (count == 255) count = in.g4();
        setSlot(client, inventory, component, slot, obj, count);
    }
    finishInventory(client, inventory, component);
}

void clearInventory(Client& client, Packet& in, int) {
    Component& component = client.interfaces.needComponent(in.mg4());
    std::fill(component.items.edit().objTypes.begin(), component.items.edit().objTypes.end(), 0);
    client.interfaces.redraw(component);
}

} // namespace

const std::vector<ServerPacket> InterfacePackets::all = {
    {145, 5, openTop},
    {155, 9, openSub},
    {149, 6, closeSub},
    {176, 10, moveSub},
    {115, ServerPacket::SHORT, runScript},
    {209, 0, runTimerScripts},
    {65, 5, setVarc},
    {69, 8, setVarcLarge},
    {123, ServerPacket::BYTE, setVarcString},
    {48, ServerPacket::SHORT, setVarcStringLong},
    {171, ServerPacket::SHORT, setText},
    {21, 7, setHidden},
    {2, 8, setColor},
    {119, 10, setPosition},
    {220, 8, setScroll},
    {36, 8, setAnimation},
    {132, 12, setView},
    {207, 10, setRotation},
    {130, 8, setModel},
    {73, 8, setNpcHead},
    {66, 6, setPlayerHead},
    {111, 12, setOtherHead},
    {50, 12, setObject},
    {165, 14, setEvents},
    {9, 12, setTargetParam},
    {105, ServerPacket::SHORT, setInventory},
    {22, ServerPacket::SHORT, setInventorySlots},
    {144, 4, clearInventory},
};

} // namespace rt4
