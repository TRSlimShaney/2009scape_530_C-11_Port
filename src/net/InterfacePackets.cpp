// What the server does to the interfaces. A component's number is that of its interface, times 65536, and
// its own. Most of these have a number that the client sends back when the change is done (setVerifyId).
#include <algorithm>

#include "config/Inv.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/ServerActiveProperties.h"
#include "core/Arithmetic.h"
#include "core/HashTable.h"
#include "core/Packet.h"
#include "gamepad/PadKeys.h"
#include "net/Protocol.h"
#include "net/ServerPackets.h"
#include "script/Cs1ScriptRunner.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/DelayedStateChange.h"
#include "ui/InterfaceList.h"
#include "ui/WorldMap.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

typedef DelayedStateChange Change;

// For Change::MODEL
enum ModelKind { MODEL = 1, NPC_HEAD = 2, PLAYER_HEAD = 3, OBJECT = 4, OTHER_HEAD = 7 };

// Which interfaces there are

void openTop(Packet& in, int) {
    const int interface = in.ig2add(), reset = in.g1add();
    Protocol::setVerifyId(in.ig2add());
    if (reset == 2) WorldMap::reset();
    InterfaceList::topLevelInterface = interface;
    InterfaceList::resetAnimations(interface);
    InterfaceList::layoutTopLevel(false);
    InterfaceList::runOnLoadScripts(interface);
    for (bool& isDirty : InterfaceList::rectangleDirty) isDirty = true;
}

void openSub(Packet& in, int) {
    const int type = in.g1(), parent = in.mg4(), verifyId = in.g2add(), interface = in.g2();
    Protocol::setVerifyId(verifyId);
    const Ref<ComponentPointer> before = InterfaceList::openInterfaces->get(parent);
    if (before != nullptr) InterfaceList::closeInterface(before->interfaceId != interface, before);
    InterfaceList::openSub(interface, parent, type);
}

void closeSub(Packet& in, int) {
    const int verifyId = in.g2(), parent = in.g4();
    Protocol::setVerifyId(verifyId);
    const Ref<ComponentPointer> open = InterfaceList::openInterfaces->get(parent);
    if (open != nullptr) InterfaceList::closeInterface(true, open);
    InterfaceList::endPleaseWait();
}

void moveSub(Packet& in, int) {
    const int from = in.img4(), verifyId = in.g2add(), to = in.img4();
    Protocol::setVerifyId(verifyId);
    const Ref<ComponentPointer> moved = InterfaceList::openInterfaces->get(from), before = InterfaceList::openInterfaces->get(to);
    if (before != nullptr) InterfaceList::closeInterface(moved == nullptr || before->interfaceId != moved->interfaceId, before);
    if (moved != nullptr) {
        moved->unlink();
        InterfaceList::openInterfaces->put(moved, to);
    }
    if (const Ref<Component> component = InterfaceList::getComponent(from)) InterfaceList::redraw(component);
    if (const Ref<Component> component = InterfaceList::getComponent(to)) {
        InterfaceList::redraw(component);
        InterfaceList::layoutComponent(component, true);
    }
    if (InterfaceList::topLevelInterface != -1) InterfaceList::runScripts(1, InterfaceList::topLevelInterface);
}

// Scripts and their variables

void runScript(Packet& in, int) {
    const int verifyId = in.g2();
    const Text types = in.gjstr();
    ScriptCall call(types.length() + 1);
    for (int i = types.length() - 1; i >= 0; i--) {
        if (types.charAt(i) == 's') call[i + 1] = in.gjstr();
        else call[i + 1] = in.g4();
    }
    call[0] = in.g4();
    Protocol::setVerifyId(verifyId);
    const Ref<HookRequest> request = makeRef<HookRequest>();
    request->arguments = call;
    ScriptRunner::run(request);
    PadKeys::script(call[0].number);
}

void runTimerScripts(Packet&, int) {
    if (InterfaceList::topLevelInterface != -1) InterfaceList::runScripts(0, InterfaceList::topLevelInterface);
}

void setVarc(Packet& in, int) {
    const int verifyId = in.ig2(), value = in.g1neg(), id = in.ig2add();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::VARC, id, value);
}

void setVarcLarge(Packet& in, int) {
    const int verifyId = in.ig2add(), value = in.g4(), id = in.g2add();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::VARC, id, value);
}

void setVarcString(Packet& in, int) {
    const int id = in.ig2(), verifyId = in.g2add();
    const Text text = in.gjstr();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::VARC_STRING, id, text);
}

void setVarcStringLong(Packet& in, int) {
    const int verifyId = in.g2();
    const Text text = in.gjstr();
    const int id = in.ig2add();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::VARC_STRING, id, text);
}

// What a component looks like

void setText(Packet& in, int) {
    const int component = in.mg4();
    const Text text = in.gjstr();
    Protocol::setVerifyId(in.g2add());
    Change::fromServer(Change::TEXT, component, text);
}

void setHidden(Packet& in, int) {
    const int isHidden = in.g1neg(), verifyId = in.g2(), component = in.ig4();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::HIDDEN, component, isHidden);
}

void setColor(Packet& in, int) {
    const int component = in.img4(), verifyId = in.g2add(), color = in.ig2add();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::COLOR, component, color);
}

void setPosition(Packet& in, int) {
    const int verifyId = in.g2add(), component = in.ig4(), x = in.g2b(), y = in.g2badd();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::POSITION, component, x, y);
}

void setScroll(Packet& in, int) {
    const int component = in.mg4(), position = in.ig2(), verifyId = in.g2();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::SCROLL, component, position);
}

void setAnimation(Packet& in, int) {
    const int component = in.mg4(), seq = in.ig2b(), verifyId = in.g2add();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::ANIMATION, component, seq);
}

void setView(Packet& in, int) {
    const int xAngle = in.g2(), verifyId = in.g2add(), zoom = in.ig2add(), yAngle = in.ig2add(), component = in.g4();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::VIEW, component, xAngle, yAngle, zoom);
}

void setRotation(Packet& in, int) {
    const int component = in.mg4(), verifyId = in.g2add(), xSpeed = in.g2(), ySpeed = in.g2add();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::ROTATION, component, (xSpeed << 16) + ySpeed);
}

void setModel(Packet& in, int) {
    const int component = in.ig4(), verifyId = in.ig2add(), model = in.g2add();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::MODEL, component, MODEL, -1, idOrNone(model));
}

void setNpcHead(Packet& in, int) {
    const int npc = in.g2add(), component = in.ig4(), verifyId = in.ig2();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::MODEL, component, NPC_HEAD, -1, idOrNone(npc));
}

void setPlayerHead(Packet& in, int) {
    const int verifyId = in.ig2add(), component = in.img4();
    Protocol::setVerifyId(verifyId);
    const Ref<PlayerAppearance>& appearance = PlayerList::self->appearance;
    Change::fromServer(Change::MODEL, component, PLAYER_HEAD, -1, appearance == nullptr ? 0 : appearance->getAppearanceHash());
}

void setOtherHead(Packet& in, int) {
    const int verifyId = in.g2add(), component = in.mg4(), first = in.ig2add(), second = in.ig2(), third = in.ig2add();
    Protocol::setVerifyId(verifyId);
    Change::fromServer(Change::MODEL, component, OTHER_HEAD, first, second << 16 | third);
}

void setObject(Packet& in, int) {
    const int count = in.g4(), id = in.mg4(), obj = idOrNone(in.ig2add());  // an old component has a zoom instead of the count
    Protocol::setVerifyId(in.ig2());
    const Ref<Component> component = InterfaceList::getComponent(id);
    if (component->if3) {
        Change::fromServer(Change::OBJECT, id, obj, count);
        const Ref<ObjType> type = ObjTypeList::get(obj);
        Change::fromServer(Change::VIEW, id, type->xAngle2D, type->yAngle2D, type->zoom2d);
        Change::fromServer(Change::MODEL_OFFSET, id, type->xOffset2D, type->zAngle2D, type->yOffset2D);
    } else if (obj == -1) {
        component->modelType = 0;
    } else {
        const Ref<ObjType> type = ObjTypeList::get(obj);
        component->modelType = OBJECT;
        component->modelId = obj;
        component->modelXAngle = type->xAngle2D;
        component->modelYAngle = type->yAngle2D;
        component->modelZoom = divide(type->zoom2d * 100, count);
        InterfaceList::redraw(component);
    }
}

// What can be done with a component and its children, from one slot to another; -1 is itself.
template <typename Function>
void changeProperties(int component, int from, int to, Function change) {
    for (int slot = from; slot <= to; slot++) {
        const int64_t key = ((int64_t)component << 32) + slot;
        const Ref<ServerActiveProperties> before = InterfaceList::properties->get(key);
        int events = 0, targetParam = -1;
        if (const Ref<ServerActiveProperties> base = before == nullptr && slot == -1 ? InterfaceList::getComponent(component)->properties : before) {
            events = base->events;
            targetParam = base->targetParam;
        }
        if (before != nullptr) before->unlink();
        change(events, targetParam);
        InterfaceList::properties->put(makeRef<ServerActiveProperties>(events, targetParam), key);
    }
}

void setEvents(Packet& in, int) {
    const int verifyId = in.ig2(), to = in.ig2(), component = in.g4(), from = in.g2add(), newEvents = in.img4();
    Protocol::setVerifyId(verifyId);
    changeProperties(component, idOrNone(from), idOrNone(to), [newEvents](int& events, int&) { events = newEvents; });
}

void setTargetParam(Packet& in, int) {
    const int param = in.ig2add(), component = in.ig4(), verifyId = in.g2add(), to = in.ig2(), from = in.g2add();
    Protocol::setVerifyId(verifyId);
    changeProperties(component, idOrNone(from), idOrNone(to), [param](int&, int& targetParam) { targetParam = param; });
}

// Inventories. Some are shown by a component, too (or a number less than 0). Their items count from 1.

int readInventory(Packet& in, Ref<Component>& component) {
    const int id = in.g4(), inventory = in.g2();
    if (id >= 0) component = InterfaceList::getComponent(id);
    return id < -70000 ? inventory + 32768 : inventory;
}

void setSlot(int inventory, const Ref<Component>& component, int slot, int obj, int count) {
    if (component != nullptr && slot >= 0 && slot < component->objTypes.length()) {
        component->objTypes[slot] = obj;
        component->objCounts[slot] = count;
    }
    Inv::updateContainer(obj - 1, slot, count, inventory);
}

void finishInventory(int inventory, const Ref<Component>& component) {
    if (component != nullptr) InterfaceList::redraw(component);
    InterfaceList::redrawActiveInterfaces();
    Inv::updates.add(inventory & 0x7FFF);
}

void setInventory(Packet& in, int) {
    Ref<Component> component;
    const int inventory = readInventory(in, component);
    if (component != nullptr) {
        std::fill(component->objTypes.begin(), component->objTypes.end(), 0);
        std::fill(component->objCounts.begin(), component->objCounts.end(), 0);
    }
    Inv::clearContainer(inventory);
    const int size = in.g2();
    for (int slot = 0; slot < size; slot++) {
        int count = in.g1sub();
        if (count == 255) count = in.g4();
        setSlot(inventory, component, slot, in.g2(), count);
    }
    finishInventory(inventory, component);
}

void setInventorySlots(Packet& in, int length) {
    Ref<Component> component;
    const int inventory = readInventory(in, component);
    while (in.offset < length) {
        const int slot = in.gsmarts(), obj = in.g2();
        int count = obj == 0 ? 0 : in.g1();
        if (count == 255) count = in.g4();
        setSlot(inventory, component, slot, obj, count);
    }
    finishInventory(inventory, component);
}

void clearInventory(Packet& in, int) {
    const Ref<Component> component = InterfaceList::getComponent(in.mg4());
    std::fill(component->objTypes.begin(), component->objTypes.end(), 0);
    InterfaceList::redraw(component);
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
