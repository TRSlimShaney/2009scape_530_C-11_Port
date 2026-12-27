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
#include "ui/Keyboard.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/StockMarketManager.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"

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

std::deque<Waiting> s_timers, s_ends, s_others;  // they run in this order

void add(std::deque<Waiting>& scripts, const Ref<Component>& component, const ScriptCall& script) {
    if (script != nullptr) scripts.push_back(Waiting{HookRequest(component, script), false});
}

void addOfMouse(std::deque<Waiting>& scripts, const Ref<Component>& component, const ScriptCall& script, int x, int y) {
    if (script != nullptr) scripts.push_back(Waiting{HookRequest(component, script, x, y), true});
}

// A script may have removed a component that was made by one.
bool stillExists(const Component& component) {
    const int index = component.childId;
    if (index < 0) return true;
    const Ref<Component> parent = theClient().interfaces.getComponent(component.layer);
    return parent != nullptr && parent->children != nullptr && index < parent->children.length() && parent->children.at(index).get() == &component;
}

// ---- The world map, that can be dragged ----

int s_grabX = 0, s_grabY = 0;    // where the mouse took it
int s_startX = 0, s_startY = 0;  // what was in the middle then

// For moderators
void teleportTo(int x, int y) {
    const int mapX = theClient().worldMap.viewX + truncToInt((double)x * 2.0 / (double)theClient().worldMap.zoom);
    const int mapY = theClient().worldMap.viewY + truncToInt((double)y * 2.0 / (double)theClient().worldMap.zoom);
    theClient().cheats.teleport(mapX + theClient().worldMap.originX, theClient().worldMap.length + theClient().worldMap.originY - mapY - 1, 0);
    ClientProt::closeWidget();
}

void dragMap(const Component& c, int x, int y, bool isClicked, bool isPressed) {
    const int mouseX = theClient().mouse.lastMouseX, mouseY = theClient().mouse.lastMouseY;
    if (isClicked) {
        if (theClient().keyboard.pressedKeys.at(Keyboard::KEY_CTRL) && theClient().login.staffModLevel > 0) {
            teleportTo(theClient().mouse.clickX - x - c.width / 2, theClient().mouse.clickY - y - c.height / 2);
            return;
        }
        theClient().interfaceInput.worldMapDrag = InterfaceInput::HELD;
        s_grabX = mouseX;
        s_grabY = mouseY;
        return;
    }
    if (!isPressed) theClient().interfaceInput.worldMapDrag = InterfaceInput::NOT_DRAGGED;
    if (theClient().interfaceInput.worldMapDrag == InterfaceInput::HELD && (s_grabX != mouseX || s_grabY != mouseY)) {
        s_startX = theClient().worldMap.viewX;
        s_startY = theClient().worldMap.viewY;
        theClient().interfaceInput.worldMapDrag = InterfaceInput::MOVED;
    }
    if (theClient().interfaceInput.worldMapDrag == InterfaceInput::MOVED) {
        theClient().worldMap.moveTo(s_startX + truncToInt((double)(s_grabX - mouseX) * 2.0 / (double)theClient().worldMap.targetZoom),
                         s_startY + truncToInt((double)(s_grabY - mouseY) * 2.0 / (double)theClient().worldMap.targetZoom));
    }
}

// ---- A component ----

struct MouseState { bool isOver, isDown, isClicked; };  // on the component

bool areModifiersDown(int modifiers) {
    enum { CTRL = 1, ALT = 2, SHIFT = 4 };
    return ((modifiers & ALT) == 0 || theClient().keyboard.pressedKeys.at(Keyboard::KEY_ALT)) && ((modifiers & CTRL) == 0 || theClient().keyboard.pressedKeys.at(Keyboard::KEY_CTRL))
        && ((modifiers & SHIFT) == 0 || theClient().keyboard.pressedKeys.at(Keyboard::KEY_SHIFT));
}

// Keys that do one of its options, again and again while they are down
void pressKeys(Component& c) {
    if (c.keyCodes == nullptr) return;
    for (int i = 0; i < c.keyCodes.length(); i++) {
        if (!theClient().keyboard.pressedKeys.at(c.keyCodes.at(i))) {
            if (!c.keyRepeatTimers.empty()) c.keyRepeatTimers.at(i) = 0;
            continue;
        }
        if ((!c.keyRepeatTimers.empty() && theClient().cycle < c.keyRepeatTimers.at(i)) || !areModifiersDown(c.keyModifiers.at(i))) continue;
        ClientProt::sendButtonClick("", -1, i + 1, c.id);
        const int delay = c.keyRepeatDelays.at(i);
        if (c.keyRepeatTimers.empty()) c.keyRepeatTimers = UniqueArray<int>(c.keyCodes.length());
        c.keyRepeatTimers.at(i) = delay == 0 ? INT_MAX : theClient().cycle + delay;
    }
}

// Whether it was one of those that the client fills in itself. They have no scripts for the mouse.
bool updateContents(const Ref<Component>& component, int x, int y, const MouseState& mouse) {
    Component& c = *component;
    switch (c.clientCode) {
    case Component::GAME:
        theClient().interfaces.gameViewportComponent = component;
        theClient().interfaces.redraw(c);
        return true;
    case Component::MINI_MAP:
        if (mouse.isClicked) {
            theClient().miniMap.clickX = theClient().mouse.clickX - x;
            theClient().miniMap.clickY = theClient().mouse.clickY - y;
        }
        return true;
    case Component::WORLD_MAP:
        theClient().worldMap.component = component;
        dragMap(c, x, y, mouse.isClicked, mouse.isDown);
        return true;
    case Component::WORLD_MAP_OVERVIEW:
        if (mouse.isDown) theClient().worldMap.moveToPlaceOnOverview(theClient().mouse.lastMouseX - x, theClient().mouse.lastMouseY - y, c.width, c.height);
        return true;
    case Component::FLAMES:
        if (!theClient().gl.enabled) theClient().interfaces.redraw(c);
        return true;
    default: return false;
    }
}

void addMouseScripts(const Ref<Component>& component, int x, int y, const MouseState& mouse) {
    Component& c = *component;
    const int mouseX = theClient().mouse.lastMouseX - x, mouseY = theClient().mouse.lastMouseY - y;
    if (!c.isHeld && mouse.isClicked) {
        c.isHeld = true;
        addOfMouse(s_others, component, c.onClickRepeat, theClient().mouse.clickX - x, theClient().mouse.clickY - y);
    }
    if (c.isHeld && mouse.isDown) addOfMouse(s_others, component, c.onDrag, mouseX, mouseY);
    if (c.isHeld && !mouse.isDown) {
        c.isHeld = false;
        addOfMouse(s_ends, component, c.onRelease, mouseX, mouseY);
    }
    if (mouse.isDown) addOfMouse(s_others, component, c.onHold, mouseX, mouseY);
    if (!c.isHovered && mouse.isOver) {
        c.isHovered = true;
        addOfMouse(s_others, component, c.onMouseOver, mouseX, mouseY);
    }
    if (c.isHovered && mouse.isOver) addOfMouse(s_others, component, c.onMouseRepeat, mouseX, mouseY);
    if (c.isHovered && !mouse.isOver) {
        c.isHovered = false;
        addOfMouse(s_ends, component, c.onMouseLeave, mouseX, mouseY);
    }
}

template <typename Log>
void addIfNew(const Ref<Component>& component, const ScriptCall& script, const Log& log, int& reader, ArrayView<const int> ids) {
    if (script != nullptr && log.isNewTo(reader) && log.read(reader, ids)) add(s_others, component, script);
}

// For what has changed since it was last here
void addOtherScripts(const Ref<Component>& component) {
    Component& c = *component;
    add(s_timers, component, c.onTimer);
    addIfNew(component, c.onVarcTransmit, theClient().varcs.updates, c.varcsSeen, c.varcTriggers);
    addIfNew(component, c.onVarcstrTransmit, theClient().varcs.stringUpdates, c.varcstrsSeen, c.varcstrTriggers);
    addIfNew(component, c.onVarpTransmit, theClient().varps.updates, c.varpsSeen, c.varpTriggers);
    addIfNew(component, c.onInvTransmit, theClient().inventories.updates, c.inventoriesSeen, c.inventoryTriggers);
    addIfNew(component, c.onStatTransmit, theClient().skills.updates, c.statsSeen, c.statTriggers);
    const int last = c.lastTransmitTimer;
    if (theClient().chat.transmitAt > last) add(s_others, component, c.onMsg);
    if (theClient().friendsList.transmitAt > last) add(s_others, component, c.onFriendTransmit);
    if (theClient().clanChat.transmitAt > last) add(s_others, component, c.onClanTransmit);
    if (theClient().stockMarket.transmitAt > last) add(s_others, component, c.onStockTransmit);
    if (theClient().interfaces.miscTransmitAt > last) add(s_others, component, c.onMiscTransmit);
    c.lastTransmitTimer = theClient().interfaces.transmitTimer;
    if (c.onKey != nullptr) {
        for (const InterfaceInput::Key& key : theClient().interfaceInput.typed) {
            HookRequest request(component, c.onKey);
            request.keyCode = key.code;
            request.keyChar = key.character;
            s_others.push_back(Waiting{request, false});
        }
    }
    if (theClient().camera.pathJustEnded) add(s_others, component, c.onMinimapUnlock);
}

// One of the newer kind. Returns false if nothing in it needs a look.
bool updateNewer(const Ref<Component>& component, const Box& box, int x, int y) {
    Component& c = *component;
    MouseState mouse;
    mouse.isOver = box.contains(theClient().mouse.lastMouseX, theClient().mouse.lastMouseY);
    mouse.isDown = theClient().mouse.pressedButton == 1 && mouse.isOver;
    mouse.isClicked = theClient().mouse.clickButton == 1 && box.contains(theClient().mouse.clickX, theClient().mouse.clickY);
    pressKeys(c);
    if (mouse.isClicked) theClient().dragging.start(component, theClient().mouse.clickX - x, theClient().mouse.clickY - y);
    if (theClient().dragging.component != nullptr && theClient().dragging.component != component && mouse.isOver && theClient().interfaces.getServerActiveProperties(c).isDragTarget()) {
        theClient().dragging.target = component;
    }
    if (component == theClient().dragging.area) theClient().dragging.foundArea(x, y);
    if (!c.hasScripts && c.clientCode == 0) return true;
    if (mouse.isOver && theClient().mouse.wheelRotation != 0) addOfMouse(s_others, component, c.onScroll, 0, theClient().mouse.wheelRotation);
    const bool isMouseBusy = theClient().dragging.component != nullptr || theClient().heldItem.inventory != nullptr || theClient().miniMenu.isOpen || (c.clientCode != Component::WORLD_MAP && theClient().interfaceInput.worldMapDrag != InterfaceInput::NOT_DRAGGED);
    if (isMouseBusy) mouse = MouseState{false, false, false};
    if (updateContents(component, x, y, mouse)) return false;
    addMouseScripts(component, x, y, mouse);
    addOtherScripts(component);
    return true;
}

// ---- The older kind ----

bool s_isScrolling = false;  // the mouse holds the bar, and may then be a bit beside it

void scroll(Component& c, int barX, int barY) {
    const int ARROW = 16, WIDTH = 16, PER_TURN = 45;
    const int mouseX = theClient().mouse.lastMouseX, mouseY = theClient().mouse.lastMouseY, end = barY + c.height;
    const int beside = s_isScrolling ? 32 : 0;
    s_isScrolling = false;
    if (theClient().mouse.pressedButton != 0) {
        const bool isOnBar = mouseX >= barX && mouseX < barX + WIDTH;
        if (isOnBar && mouseY >= barY && mouseY < barY + ARROW) {
            c.scrollY -= 4;
            theClient().interfaces.redraw(c);
        } else if (isOnBar && mouseY >= end - ARROW && mouseY < end) {
            c.scrollY += 4;
            theClient().interfaces.redraw(c);
        } else if (mouseX >= barX - beside && mouseX < barX + WIDTH + beside && mouseY >= barY + ARROW && mouseY < end - ARROW) {
            const int thumb = std::max(divide(c.height * (c.height - 2 * ARROW), c.contentHeight), 8);
            c.scrollY = divide((c.contentHeight - c.height) * (mouseY - thumb / 2 - barY - ARROW), c.height - thumb - 2 * ARROW);
            theClient().interfaces.redraw(c);
            s_isScrolling = true;
        }
    }
    if (theClient().mouse.wheelRotation != 0 && mouseX >= barX - c.width && mouseX < barX + WIDTH && mouseY >= barY && mouseY <= end) {
        c.scrollY += theClient().mouse.wheelRotation * PER_TURN;
        theClient().interfaces.redraw(c);
    }
}

void updateOlder(const Ref<Component>& component, const Components& components, const Box& box, int x, int y) {
    Component& c = *component;
    if (theClient().dragging.component != nullptr || theClient().heldItem.inventory != nullptr || theClient().miniMenu.isOpen) return;
    if (box.contains(theClient().mouse.lastMouseX, theClient().mouse.lastMouseY)) {
        if (c.hoverLayer >= 0) theClient().interfaceInput.hovered = components.at(c.hoverLayer);
        else if (c.overColor != 0) theClient().interfaceInput.hovered = component;
        if (c.type == Component::TOOLTIP) theClient().interfaceInput.tooltipOf = component;
    }
    if (c.contentHeight > c.height) scroll(c, x + c.width, y);
}

// ---- All of them ----

void updateInterface(int id, const Box& clip, int x, int y);

// Something that lets nothing below it have the mouse
void blockBelow() {
    for (const Waiting& waiting : s_others) {
        if (waiting.isOfMouse) waiting.request.source->isHovered = false;
    }
    s_others.erase(std::remove_if(s_others.begin(), s_others.end(), [](const Waiting& waiting) { return waiting.isOfMouse; }), s_others.end());
    if (theClient().dragging.cycles == 0) theClient().dragging.cancel();
    theClient().interfaceInput.worldMapDrag = InterfaceInput::NOT_DRAGGED;
}

bool canDoSomething(const Component& c) {
    return !c.isNewer || c.type == Component::LAYER || c.hasScripts || theClient().interfaces.getServerActiveProperties(c).events != 0 || &c == theClient().dragging.area.get() || c.clientCode == Component::MINI_MAP;
}

// Those that are in a layer. x, y: its corner
void updateLayer(const Components components, int layer, const Box& clip, int x, int y) {
    for (int i = 0; i < components.length(); i++) {
        const Ref<Component> component = components.at(i);  // a key that is pressed may close the interface
        if (component == nullptr || component->layer != layer) continue;
        Component& c = *component;
        if (!canDoSomething(c) || (c.isNewer && theClient().interfaces.isHidden(c))) continue;
        const int left = x + c.x, top = y + c.y, edge = c.type == Component::LINE ? 1 : 0;
        const Box box = c.type == Component::INVENTORY ? clip : clip.part(left, top, c.width + edge, c.height + edge);
        if (component == theClient().dragging.component) theClient().dragging.foundComponent(left, top);
        if (c.isNewer && box.isEmpty()) continue;
        if (c.type == Component::LAYER) {
            if (!c.isNewer && theClient().interfaces.isHidden(c) && theClient().interfaceInput.hovered != component) continue;
            if (c.blocksMouse && box.contains(theClient().mouse.lastMouseX, theClient().mouse.lastMouseY)) blockBelow();
        }
        if (c.isNewer) {
            if (!updateNewer(component, box, left, top)) continue;
        } else {
            updateOlder(component, components, box, left, top);
        }
        if (c.type != Component::LAYER) continue;
        updateLayer(components, c.id, box, left - c.scrollX, top - c.scrollY);
        if (c.children != nullptr) updateLayer(c.children, c.id, box, left - c.scrollX, top - c.scrollY);
        const OpenInterface* const opened = theClient().interfaces.openInterfaces.get(c.id);
        if (opened != nullptr) updateInterface(opened->interfaceId, box, left, top);
    }
}

void updateInterface(int id, const Box& clip, int x, int y) {
    if (theClient().interfaces.load(id)) updateLayer(theClient().interfaces.components.at(id), NO_LAYER, clip, x, y);
}

Ref<Component> s_hoveredBefore, s_tooltipOfBefore;
int s_tooltipCycles = 0;

void redrawBoth(const Ref<Component>& before, const Ref<Component>& now) {
    if (before == now) return;
    if (before != nullptr) theClient().interfaces.redraw(*before);
    if (now != nullptr) theClient().interfaces.redraw(*now);
}

} // namespace


bool InterfaceInput::isTooltipShown() { return s_tooltipCycles == TOOLTIP_DELAY; }
void InterfaceInput::addScript(const Ref<Component>& component, const ScriptCall& script) { add(s_others, component, script); }

void InterfaceInput::begin() {
    typed.clear();
    while (theClient().keyboard.nextKey() && (int)typed.size() < MOST_KEYS) typed.push_back(Key{theClient().keyboard.keyCode, theClient().keyboard.keyChar});
}

void InterfaceInput::update() {
    s_hoveredBefore = hovered;
    s_tooltipOfBefore = tooltipOf;
    hovered = tooltipOf = nullptr;
    theClient().worldMap.component = nullptr;
    if (theClient().interfaces.topLevelInterface != -1) updateInterface(theClient().interfaces.topLevelInterface, Box{0, 0, theClient().canvasWidth, theClient().canvasHeight}, 0, 0);
    theClient().interfaces.transmitTimer++;
}

void InterfaceInput::runScripts() {
    for (std::deque<Waiting>* const scripts : {&s_timers, &s_ends, &s_others}) {
        while (!scripts->empty()) {
            const HookRequest request = scripts->front().request;
            scripts->pop_front();
            if (stillExists(*request.source)) ScriptRunner::run(request);
        }
    }
    if (theClient().worldMap.component == nullptr) worldMapDrag = NOT_DRAGGED;
}

void InterfaceInput::end() {
    redrawBoth(s_hoveredBefore, hovered);
    if (isTooltipShown()) redrawBoth(s_tooltipOfBefore, tooltipOf);
    if (tooltipOf == nullptr) {
        if (s_tooltipCycles > 0) s_tooltipCycles--;
    } else if (!isTooltipShown()) {
        s_tooltipCycles++;
        if (isTooltipShown()) theClient().interfaces.redraw(*tooltipOf);
    }
}

} // namespace rt4
