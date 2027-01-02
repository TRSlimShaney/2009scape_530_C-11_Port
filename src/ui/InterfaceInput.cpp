#include "ui/CameraKeys.h"
#include "ui/InterfaceInput.h"

#include <algorithm>
#include <climits>
#include <deque>

#include "client/GameShell.h"
#include "client/Client.h"
#include "config/Inv.h"
#include "config/PlayerSkillXpTable.h"
#include "config/ServerActiveProperties.h"
#include "config/VarcDomain.h"
#include "config/VarpDomain.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "graphics/GlRenderer.h"
#include "net/ClientProt.h"
#include "net/LoginManager.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Chat.h"
#include "ui/Cheat.h"
#include "ui/ClanChat.h"
#include "ui/Component.h"
#include "ui/OpenInterfaces.h"
#include "ui/Dragging.h"
#include "ui/FriendsList.h"
#include "ui/HeldItem.h"
#include "ui/InterfaceList.h"
#include "ui/LayerParts.h"
#include "ui/Keyboard.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/StockMarketManager.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"
#include "world/SmoothMotion.h"

namespace rt4 {

namespace {

typedef Array<Ref<Component>> Components;

const int NO_LAYER = -1;
const int TOOLTIP_DELAY = 50;
const int MOST_KEYS = 128;

struct Box {
    int left, top, right, bottom;

    bool contains(int x, int y) const { return x >= left && y >= top && x < right && y < bottom; }
    bool isEmpty() const { return left >= right || top >= bottom; }
    Box part(int x, int y, int width, int height) const {
        return Box{std::max(x, left), std::max(y, top), std::min(x + width, right), std::min(y + height, bottom)};
    }
};

// ---- The scripts that are to run ----

struct Waiting {
    HookRequest request;
    bool isOfMouse;  // not if something that is above the component has the mouse
};

void add(std::deque<Waiting>& scripts, const Ref<Component>& component, const ScriptCall& script) {
    if (script != nullptr) scripts.push_back(Waiting{HookRequest(component, script), false});
}

void addOfMouse(std::deque<Waiting>& scripts, const Ref<Component>& component, const ScriptCall& script, int x, int y) {
    if (script != nullptr) scripts.push_back(Waiting{HookRequest(component, script, x, y), true});
}

// A script may have removed a component that was made by one.
bool stillExists(Client& client, const Component& component) {
    const int index = component.childId;
    if (index < 0) return true;
    const Ref<Component> parent = client.interfaces.getComponent(component.layer);
    return parent != nullptr && parent->children != nullptr && index < parent->children.length() && parent->children.at(index).get() == &component;
}

// ---- The world map, that can be dragged ----

// For moderators
void teleportTo(Client& client, int x, int y) {
    const int mapX = client.worldMap.viewX + truncToInt((double)x * 2.0 / (double)client.worldMap.zoom);
    const int mapY = client.worldMap.viewY + truncToInt((double)y * 2.0 / (double)client.worldMap.zoom);
    client.cheats.teleport(mapX + client.worldMap.originX, client.worldMap.length + client.worldMap.originY - mapY - 1, 0);
    ClientProt::closeWidget(client);
}

} // namespace

struct InterfaceInput::Hidden {
    std::deque<Waiting> timers, ends, others;  // they run in this order
    int grabX = 0, grabY = 0;    // where the mouse took it
    double startX = 0, startY = 0;  // what was in the middle then
    bool isScrolling = false;  // the mouse holds the bar, and may then be a bit beside it
    Ref<Component> hoveredBefore, tooltipOfBefore;
    int tooltipCycles = 0;
};

namespace {

typedef InterfaceInput::Hidden Hidden;

void dragMap(Client& client, Hidden& my, const Component& c, int x, int y, bool isClicked, bool isPressed) {
    const int mouseX = client.mouse.lastMouseX, mouseY = client.mouse.lastMouseY;
    if (isClicked) {
        if (client.keyboard.pressedKeys.at(Keyboard::KEY_CTRL) && client.login.staffModLevel > 0) {
            teleportTo(client, client.mouse.clickX - x - c.width / 2, client.mouse.clickY - y - c.height / 2);
            return;
        }
        client.interfaceInput.worldMapDrag = InterfaceInput::HELD;
        my.grabX = mouseX;
        my.grabY = mouseY;
        return;
    }
    if (!isPressed) client.interfaceInput.worldMapDrag = InterfaceInput::NOT_DRAGGED;
    if (client.interfaceInput.worldMapDrag == InterfaceInput::HELD && (my.grabX != mouseX || my.grabY != mouseY)) {
        my.startX = client.worldMap.exactX();
        my.startY = client.worldMap.exactY();
        client.interfaceInput.worldMapDrag = InterfaceInput::MOVED;
    }
    if (client.interfaceInput.worldMapDrag == InterfaceInput::MOVED) {
        const double movedX = (double)(my.grabX - mouseX) * 2.0 / (double)client.worldMap.targetZoom, movedY = (double)(my.grabY - mouseY) * 2.0 / (double)client.worldMap.targetZoom;
        if (client.smoothMotion.isOn()) client.worldMap.moveExactly(my.startX + movedX, my.startY + movedY);  // not in the original
        else client.worldMap.moveTo((int)my.startX + truncToInt(movedX), (int)my.startY + truncToInt(movedY));
    }
}

// ---- A component ----

struct MouseState { bool isOver, isDown, isClicked; };  // on the component

bool areModifiersDown(Client& client, int modifiers) {
    enum { CTRL = 1, ALT = 2, SHIFT = 4 };
    return ((modifiers & ALT) == 0 || client.keyboard.pressedKeys.at(Keyboard::KEY_ALT)) && ((modifiers & CTRL) == 0 || client.keyboard.pressedKeys.at(Keyboard::KEY_CTRL))
        && ((modifiers & SHIFT) == 0 || client.keyboard.pressedKeys.at(Keyboard::KEY_SHIFT));
}

// Keys that do one of its options, again and again while they are down
void pressKeys(Client& client, Component& c) {
    if (c.keys->codes == nullptr) return;
    for (int i = 0; i < c.keys->codes.length(); i++) {
        if (!client.keyboard.pressedKeys.at(c.keys->codes.at(i))) {
            if (!c.keys->repeatTimers.empty()) c.keys.edit().repeatTimers.at(i) = 0;
            continue;
        }
        if ((!c.keys->repeatTimers.empty() && client.cycle < c.keys->repeatTimers.at(i)) || !areModifiersDown(client, c.keys->modifiers.at(i))) continue;
        ClientProt::sendButtonClick(client, "", -1, i + 1, c.id);
        const int delay = c.keys->repeatDelays.at(i);
        if (c.keys->repeatTimers.empty()) c.keys.edit().repeatTimers = UniqueArray<int>(c.keys->codes.length());
        c.keys.edit().repeatTimers.at(i) = delay == 0 ? INT_MAX : client.cycle + delay;
    }
}

// Whether it was one of those that the client fills in itself. They have no scripts for the mouse.
bool updateContents(Client& client, Hidden& my, const Ref<Component>& component, int x, int y, const MouseState& mouse) {
    Component& c = *component;
    switch (c.clientCode) {
    case Component::GAME:
        client.interfaces.gameViewportComponent = component;
        client.interfaces.redraw(c);
        return true;
    case Component::MINI_MAP:
        if (mouse.isClicked) {
            client.miniMap.clickX = client.mouse.clickX - x;
            client.miniMap.clickY = client.mouse.clickY - y;
        }
        return true;
    case Component::WORLD_MAP:
        client.worldMap.component = component;
        dragMap(client, my, c, x, y, mouse.isClicked, mouse.isDown);
        return true;
    case Component::WORLD_MAP_OVERVIEW:
        if (mouse.isDown) client.worldMap.moveToPlaceOnOverview(client.mouse.lastMouseX - x, client.mouse.lastMouseY - y, c.width, c.height);
        return true;
    case Component::FLAMES:
        if (!client.gl.enabled) client.interfaces.redraw(c);
        return true;
    default: return false;
    }
}

void addMouseScripts(Client& client, Hidden& my, const Ref<Component>& component, int x, int y, const MouseState& mouse) {
    Component& c = *component;
    const int mouseX = client.mouse.lastMouseX - x, mouseY = client.mouse.lastMouseY - y;
    if (!c.isHeld && mouse.isClicked) {
        c.isHeld = true;
        addOfMouse(my.others, component, c.scripts.get(ScriptCalls::CLICK_REPEAT), client.mouse.clickX - x, client.mouse.clickY - y);
    }
    if (c.isHeld && mouse.isDown) addOfMouse(my.others, component, c.scripts.get(ScriptCalls::DRAG), mouseX, mouseY);
    if (c.isHeld && !mouse.isDown) {
        c.isHeld = false;
        addOfMouse(my.ends, component, c.scripts.get(ScriptCalls::RELEASE), mouseX, mouseY);
    }
    if (mouse.isDown) addOfMouse(my.others, component, c.scripts.get(ScriptCalls::HOLD), mouseX, mouseY);
    if (!c.isHovered && mouse.isOver) {
        c.isHovered = true;
        addOfMouse(my.others, component, c.scripts.get(ScriptCalls::MOUSE_OVER), mouseX, mouseY);
    }
    if (c.isHovered && mouse.isOver) addOfMouse(my.others, component, c.scripts.get(ScriptCalls::MOUSE_REPEAT), mouseX, mouseY);
    if (c.isHovered && !mouse.isOver) {
        c.isHovered = false;
        addOfMouse(my.ends, component, c.scripts.get(ScriptCalls::MOUSE_LEAVE), mouseX, mouseY);
    }
}

template <typename Log>
void addIfNew(Hidden& my, const Ref<Component>& component, ScriptCalls::Event event, const Log& log, int Component::Changes::* seen, UniqueArray<int> Component::Changes::* triggers) {
    if (!component->scripts.has(event) || !log.isNewTo((*component->changes).*seen)) return;
    Component::Changes& changes = component->changes.edit();
    if (log.read(changes.*seen, changes.*triggers)) add(my.others, component, component->scripts.get(event));
}

// For what has changed since it was last here
void addOtherScripts(Client& client, Hidden& my, const Ref<Component>& component) {
    Component& c = *component;
    add(my.timers, component, c.scripts.get(ScriptCalls::TIMER));
    addIfNew(my, component, ScriptCalls::VARC_TRANSMIT, client.varcs.updates, &Component::Changes::varcsSeen, &Component::Changes::varcTriggers);
    addIfNew(my, component, ScriptCalls::VARCSTR_TRANSMIT, client.varcs.stringUpdates, &Component::Changes::varcstrsSeen, &Component::Changes::varcstrTriggers);
    addIfNew(my, component, ScriptCalls::VARP_TRANSMIT, client.varps.updates, &Component::Changes::varpsSeen, &Component::Changes::varpTriggers);
    addIfNew(my, component, ScriptCalls::INV_TRANSMIT, client.inventories.updates, &Component::Changes::inventoriesSeen, &Component::Changes::inventoryTriggers);
    addIfNew(my, component, ScriptCalls::STAT_TRANSMIT, client.skills.updates, &Component::Changes::statsSeen, &Component::Changes::statTriggers);
    const int last = c.lastTransmitTimer;
    if (client.chat.transmitAt > last) add(my.others, component, c.scripts.get(ScriptCalls::MSG));
    if (client.friendsList.transmitAt > last) add(my.others, component, c.scripts.get(ScriptCalls::FRIEND_TRANSMIT));
    if (client.clanChat.transmitAt > last) add(my.others, component, c.scripts.get(ScriptCalls::CLAN_TRANSMIT));
    if (client.stockMarket.transmitAt > last) add(my.others, component, c.scripts.get(ScriptCalls::STOCK_TRANSMIT));
    if (client.interfaces.miscTransmitAt > last) add(my.others, component, c.scripts.get(ScriptCalls::MISC_TRANSMIT));
    c.lastTransmitTimer = client.interfaces.transmitTimer;
    if (c.scripts.has(ScriptCalls::KEY)) {
        for (const InterfaceInput::Key& key : client.interfaceInput.typed) {
            if (client.cameraKeys.isKept(c, key.code, key.character)) continue;
            HookRequest request(component, c.scripts.get(ScriptCalls::KEY));
            request.keyCode = key.code;
            request.keyChar = key.character;
            my.others.push_back(Waiting{request, false});
        }
    }
    if (client.camera.pathJustEnded) add(my.others, component, c.scripts.get(ScriptCalls::MINIMAP_UNLOCK));
}

// One of the newer kind. Returns false if nothing in it needs a look.
bool updateNewer(Client& client, Hidden& my, const Ref<Component>& component, const Box& box, int x, int y) {
    Component& c = *component;
    MouseState mouse;
    mouse.isOver = box.contains(client.mouse.lastMouseX, client.mouse.lastMouseY);
    mouse.isDown = client.mouse.pressedButton == 1 && mouse.isOver;
    mouse.isClicked = client.mouse.clickButton == 1 && box.contains(client.mouse.clickX, client.mouse.clickY);
    pressKeys(client, c);
    if (mouse.isClicked) client.dragging.start(component, client.mouse.clickX - x, client.mouse.clickY - y);
    if (client.dragging.component != nullptr && client.dragging.component != component && mouse.isOver && client.interfaces.getServerActiveProperties(c).isDragTarget()) {
        client.dragging.target = component;
    }
    if (component == client.dragging.area) client.dragging.foundArea(x, y);
    if (!c.hasScripts && c.clientCode == 0) return true;
    if (mouse.isOver && client.mouse.wheelRotation != 0) addOfMouse(my.others, component, c.scripts.get(ScriptCalls::SCROLL), 0, client.mouse.wheelRotation);
    const bool isMouseBusy = client.dragging.component != nullptr || client.heldItem.inventory != nullptr || client.miniMenu.isOpen || (c.clientCode != Component::WORLD_MAP && client.interfaceInput.worldMapDrag != InterfaceInput::NOT_DRAGGED);
    if (isMouseBusy) mouse = MouseState{false, false, false};
    if (updateContents(client, my, component, x, y, mouse)) return false;
    if (c.scripts.has(ScriptCalls::KEY)) client.cameraKeys.waits(c, mouse.isClicked);
    addMouseScripts(client, my, component, x, y, mouse);
    addOtherScripts(client, my, component);
    return true;
}

// ---- The older kind ----

void scroll(Client& client, Hidden& my, Component& c, int barX, int barY) {
    const int ARROW = 16, WIDTH = 16, PER_TURN = 45;
    const int mouseX = client.mouse.lastMouseX, mouseY = client.mouse.lastMouseY, end = barY + c.height;
    const int beside = my.isScrolling ? 32 : 0;
    my.isScrolling = false;
    if (client.mouse.pressedButton != 0) {
        const bool isOnBar = mouseX >= barX && mouseX < barX + WIDTH;
        if (isOnBar && mouseY >= barY && mouseY < barY + ARROW) {
            c.scrollY -= 4;
            client.interfaces.redraw(c);
        } else if (isOnBar && mouseY >= end - ARROW && mouseY < end) {
            c.scrollY += 4;
            client.interfaces.redraw(c);
        } else if (mouseX >= barX - beside && mouseX < barX + WIDTH + beside && mouseY >= barY + ARROW && mouseY < end - ARROW) {
            const int thumb = std::max(divide(c.height * (c.height - 2 * ARROW), c.contentHeight), 8);
            c.scrollY = divide((c.contentHeight - c.height) * (mouseY - thumb / 2 - barY - ARROW), c.height - thumb - 2 * ARROW);
            client.interfaces.redraw(c);
            my.isScrolling = true;
        }
    }
    if (client.mouse.wheelRotation != 0 && mouseX >= barX - c.width && mouseX < barX + WIDTH && mouseY >= barY && mouseY <= end) {
        c.scrollY += client.mouse.wheelRotation * PER_TURN;
        client.interfaces.redraw(c);
    }
}

void updateOlder(Client& client, Hidden& my, const Ref<Component>& component, const Components& components, const Box& box, int x, int y) {
    Component& c = *component;
    if (client.dragging.component != nullptr || client.heldItem.inventory != nullptr || client.miniMenu.isOpen) return;
    if (box.contains(client.mouse.lastMouseX, client.mouse.lastMouseY)) {
        if (c.older->hoverLayer >= 0) client.interfaceInput.hovered = components.at(c.older->hoverLayer);
        else if (c.older->overColor != 0) client.interfaceInput.hovered = component;
        if (c.type == Component::TOOLTIP) client.interfaceInput.tooltipOf = component;
    }
    if (c.contentHeight > c.height) scroll(client, my, c, x + c.width, y);
}

// ---- All of them ----

void updateInterface(Client& client, Hidden& my, int id, const Box& clip, int x, int y);

// Something that lets nothing below it have the mouse
void blockBelow(Client& client, Hidden& my) {
    for (const Waiting& waiting : my.others) {
        if (waiting.isOfMouse) waiting.request.source->isHovered = false;
    }
    my.others.erase(std::remove_if(my.others.begin(), my.others.end(), [](const Waiting& waiting) { return waiting.isOfMouse; }), my.others.end());
    if (client.dragging.cycles == 0) client.dragging.cancel();
    client.interfaceInput.worldMapDrag = InterfaceInput::NOT_DRAGGED;
}

bool canDoSomething(Client& client, const Component& c) {
    return !c.isNewer || c.type == Component::LAYER || c.hasScripts || client.interfaces.getServerActiveProperties(c).events != 0 || &c == client.dragging.area.get() || c.clientCode == Component::MINI_MAP;
}

// Those that are in a layer. x, y: its corner
void updateLayer(Client& client, Hidden& my, const Components components, int layer, const Box& clip, int x, int y) {
    const LayerParts parts(components, layer);
    for (int i = parts.first(); i != -1; i = parts.after(i)) {
        const Ref<Component> component = components.at(i);  // a key that is pressed may close the interface
        Component& c = *component;
        if (!canDoSomething(client, c) || (c.isNewer && client.interfaces.isHidden(c))) continue;
        const int left = x + c.x, top = y + c.y, edge = c.type == Component::LINE ? 1 : 0;
        const Box box = c.type == Component::INVENTORY ? clip : clip.part(left, top, c.width + edge, c.height + edge);
        if (component == client.dragging.component) client.dragging.foundComponent(left, top);
        if (c.isNewer && box.isEmpty()) continue;
        if (c.type == Component::LAYER) {
            if (!c.isNewer && client.interfaces.isHidden(c) && client.interfaceInput.hovered != component) continue;
            if (c.blocksMouse && box.contains(client.mouse.lastMouseX, client.mouse.lastMouseY)) blockBelow(client, my);
        }
        if (c.isNewer) {
            if (!updateNewer(client, my, component, box, left, top)) continue;
        } else {
            updateOlder(client, my, component, components, box, left, top);
        }
        if (c.type != Component::LAYER) continue;
        updateLayer(client, my, components, c.id, box, left - c.scrollX, top - c.scrollY);
        if (c.children != nullptr) updateLayer(client, my, c.children, c.id, box, left - c.scrollX, top - c.scrollY);
        const OpenInterface* const opened = client.interfaces.openInterfaces.get(c.id);
        if (opened != nullptr) updateInterface(client, my, opened->interfaceId, box, left, top);
    }
}

void updateInterface(Client& client, Hidden& my, int id, const Box& clip, int x, int y) {
    if (client.interfaces.load(id)) updateLayer(client, my, client.interfaces.components.at(id), NO_LAYER, clip, x, y);
}

void redrawBoth(Client& client, const Ref<Component>& before, const Ref<Component>& now) {
    if (before == now) return;
    if (before != nullptr) client.interfaces.redraw(*before);
    if (now != nullptr) client.interfaces.redraw(*now);
}

} // namespace

InterfaceInput::InterfaceInput(Client& client) : client_(client), hidden(new Hidden()) {}
InterfaceInput::~InterfaceInput() = default;

bool InterfaceInput::isTooltipShown() { Hidden& my = *hidden; return my.tooltipCycles == TOOLTIP_DELAY; }
void InterfaceInput::addScript(const Ref<Component>& component, const ScriptCall& script) { Hidden& my = *hidden; add(my.others, component, script); }

void InterfaceInput::begin() {
    typed.clear();
    while (client_.keyboard.nextKey() && (int)typed.size() < MOST_KEYS) typed.push_back(Key{client_.keyboard.keyCode, client_.keyboard.keyChar});
}

void InterfaceInput::update() {
    Hidden& my = *hidden;
    my.hoveredBefore = hovered;
    my.tooltipOfBefore = tooltipOf;
    hovered = tooltipOf = nullptr;
    client_.worldMap.component = nullptr;
    if (client_.interfaces.topLevelInterface != -1) updateInterface(client_, my, client_.interfaces.topLevelInterface, Box{0, 0, client_.canvasWidth, client_.canvasHeight}, 0, 0);
    client_.interfaces.transmitTimer++;
}

void InterfaceInput::runScripts() {
    Hidden& my = *hidden;
    for (std::deque<Waiting>* const scripts : {&my.timers, &my.ends, &my.others}) {
        while (!scripts->empty()) {
            const HookRequest request = scripts->front().request;
            scripts->pop_front();
            if (stillExists(client_, *request.source)) ScriptRunner::run(client_, request);
        }
    }
    if (client_.worldMap.component == nullptr) worldMapDrag = NOT_DRAGGED;
}

void InterfaceInput::end() {
    Hidden& my = *hidden;
    redrawBoth(client_, my.hoveredBefore, hovered);
    if (isTooltipShown()) redrawBoth(client_, my.tooltipOfBefore, tooltipOf);
    if (tooltipOf == nullptr) {
        if (my.tooltipCycles > 0) my.tooltipCycles--;
    } else if (!isTooltipShown()) {
        my.tooltipCycles++;
        if (isTooltipShown()) client_.interfaces.redraw(*tooltipOf);
    }
}

} // namespace rt4
