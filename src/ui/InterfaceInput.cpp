#include "ui/InterfaceInput.h"

#include <algorithm>
#include <climits>
#include <deque>

#include "client/GameShell.h"
#include "client/client.h"
#include "config/Inv.h"
#include "config/PlayerSkillXpTable.h"
#include "config/ServerActiveProperties.h"
#include "config/VarcDomain.h"
#include "config/VarpDomain.h"
#include "core/HashTable.h"
#include "graphics/GlRenderer.h"
#include "net/ClientProt.h"
#include "net/LoginManager.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Chat.h"
#include "ui/Cheat.h"
#include "ui/ClanChat.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/Dragging.h"
#include "ui/FriendsList.h"
#include "ui/HeldItem.h"
#include "ui/InterfaceList.h"
#include "ui/Keyboard.h"
#include "ui/MiniMap.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"
#include "ui/MouseWheel.h"
#include "ui/StockMarketManager.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"

namespace rt4 {

namespace {

typedef Array<Ref<Component>> Components;

const int NO_LAYER = -1;
const int TOOLTIP_DELAY = 50;
const int MOST_KEYS = 128;

enum Type { LAYER = 0, INVENTORY = 2, TOOLTIP_TEXT = 8, LINE = 9 };
enum Contents { GAME = 1337, MINI_MAP = 1338, WORLD_MAP = 1400, WORLD_MAP_OVERVIEW = 1401, FLAMES = 1402 };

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
    const int index = component.createdComponentId;
    if (index < 0) return true;
    const Ref<Component> parent = InterfaceList::getComponent(component.overlayer);
    return parent != nullptr && parent->createdComponents != nullptr && index < parent->createdComponents.length() && parent->createdComponents[index].get() == &component;
}

// ---- The world map, that can be dragged ----

int s_grabX = 0, s_grabY = 0;    // where the mouse took it
int s_startX = 0, s_startY = 0;  // what was in the middle then

// For moderators
void teleportTo(int x, int y) {
    const int mapX = WorldMap::viewX + truncToInt((double)x * 2.0 / (double)WorldMap::zoom);
    const int mapY = WorldMap::viewY + truncToInt((double)y * 2.0 / (double)WorldMap::zoom);
    Cheat::teleport(mapX + WorldMap::originX, WorldMap::length + WorldMap::originY - mapY - 1, 0);
    ClientProt::closeWidget();
}

void dragMap(const Component& c, int x, int y, bool isClicked, bool isPressed) {
    const int mouseX = Mouse::lastMouseX, mouseY = Mouse::lastMouseY;
    if (isClicked) {
        if (Keyboard::pressedKeys[Keyboard::KEY_CTRL] && LoginManager::staffModLevel > 0) {
            teleportTo(Mouse::clickX - x - c.width / 2, Mouse::clickY - y - c.height / 2);
            return;
        }
        InterfaceInput::worldMapDrag = InterfaceInput::HELD;
        s_grabX = mouseX;
        s_grabY = mouseY;
        return;
    }
    if (!isPressed) InterfaceInput::worldMapDrag = InterfaceInput::NOT_DRAGGED;
    if (InterfaceInput::worldMapDrag == InterfaceInput::HELD && (s_grabX != mouseX || s_grabY != mouseY)) {
        s_startX = WorldMap::viewX;
        s_startY = WorldMap::viewY;
        InterfaceInput::worldMapDrag = InterfaceInput::MOVED;
    }
    if (InterfaceInput::worldMapDrag == InterfaceInput::MOVED) {
        WorldMap::setViewX(s_startX + truncToInt((double)(s_grabX - mouseX) * 2.0 / (double)WorldMap::targetZoom));
        WorldMap::setViewY(s_startY + truncToInt((double)(s_grabY - mouseY) * 2.0 / (double)WorldMap::targetZoom));
    }
}

// ---- A component ----

struct MouseState { bool isOver, isDown, isClicked; };  // on the component

bool areModifiersDown(int modifiers) {
    enum { CTRL = 1, ALT = 2, SHIFT = 4 };
    return ((modifiers & ALT) == 0 || Keyboard::pressedKeys[Keyboard::KEY_ALT]) && ((modifiers & CTRL) == 0 || Keyboard::pressedKeys[Keyboard::KEY_CTRL])
        && ((modifiers & SHIFT) == 0 || Keyboard::pressedKeys[Keyboard::KEY_SHIFT]);
}

// Keys that do one of its options, again and again while they are down
void pressKeys(Component& c) {
    if (c.keyCodes == nullptr) return;
    for (int i = 0; i < c.keyCodes.length(); i++) {
        if (!Keyboard::pressedKeys[c.keyCodes[i]]) {
            if (c.keyRepeatTimers != nullptr) c.keyRepeatTimers[i] = 0;
            continue;
        }
        if ((c.keyRepeatTimers != nullptr && client::loop < c.keyRepeatTimers[i]) || !areModifiersDown(c.keyModifiers[i])) continue;
        ClientProt::sendButtonClick("", -1, i + 1, c.id);
        const int delay = c.keyRepeatDelays[i];
        if (c.keyRepeatTimers == nullptr) c.keyRepeatTimers = Array<int>(c.keyCodes.length());
        c.keyRepeatTimers[i] = delay == 0 ? INT_MAX : client::loop + delay;
    }
}

// Whether it was one of those that the client fills in itself. They have no scripts for the mouse.
bool updateContents(const Ref<Component>& component, int x, int y, const MouseState& mouse) {
    Component& c = *component;
    switch (c.clientCode) {
    case GAME:
        InterfaceList::gameViewportComponent = component;
        InterfaceList::redraw(c);
        return true;
    case MINI_MAP:
        if (mouse.isClicked) {
            MiniMap::clickX = Mouse::clickX - x;
            MiniMap::clickY = Mouse::clickY - y;
        }
        return true;
    case WORLD_MAP:
        WorldMap::component = component;
        dragMap(c, x, y, mouse.isClicked, mouse.isDown);
        return true;
    case WORLD_MAP_OVERVIEW:
        if (mouse.isDown) WorldMap::setViewFromMousePosition(c.width, Mouse::lastMouseY - y, Mouse::lastMouseX - x, c.height);
        return true;
    case FLAMES:
        if (!GlRenderer::enabled) InterfaceList::redraw(c);
        return true;
    default: return false;
    }
}

void addMouseScripts(const Ref<Component>& component, int x, int y, const MouseState& mouse) {
    Component& c = *component;
    const int mouseX = Mouse::lastMouseX - x, mouseY = Mouse::lastMouseY - y;
    if (!c.dragging && mouse.isClicked) {
        c.dragging = true;
        addOfMouse(s_others, component, c.onClickRepeat, Mouse::clickX - x, Mouse::clickY - y);
    }
    if (c.dragging && mouse.isDown) addOfMouse(s_others, component, c.onDrag, mouseX, mouseY);
    if (c.dragging && !mouse.isDown) {
        c.dragging = false;
        addOfMouse(s_ends, component, c.onRelease, mouseX, mouseY);
    }
    if (mouse.isDown) addOfMouse(s_others, component, c.onHold, mouseX, mouseY);
    if (!c.mouseOver && mouse.isOver) {
        c.mouseOver = true;
        addOfMouse(s_others, component, c.onMouseOver, mouseX, mouseY);
    }
    if (c.mouseOver && mouse.isOver) addOfMouse(s_others, component, c.onMouseRepeat, mouseX, mouseY);
    if (c.mouseOver && !mouse.isOver) {
        c.mouseOver = false;
        addOfMouse(s_ends, component, c.onMouseLeave, mouseX, mouseY);
    }
}

template <typename Log>
void addIfNew(const Ref<Component>& component, const ScriptCall& script, const Log& log, int& reader, const Array<int>& ids) {
    if (script != nullptr && log.isNewTo(reader) && log.read(reader, ids)) add(s_others, component, script);
}

// For what has changed since it was last here
void addOtherScripts(const Ref<Component>& component) {
    Component& c = *component;
    add(s_timers, component, c.onTimer);
    addIfNew(component, c.onVarcTransmit, VarcDomain::updates, c.updatedVarcsReaderIndex, c.varcTriggers);
    addIfNew(component, c.onVarcstrTransmit, VarcDomain::stringUpdates, c.updatedVarcstrsReaderIndex, c.varcstrTriggers);
    addIfNew(component, c.onVarpTransmit, VarpDomain::updates, c.updatedVarpsReaderIndex, c.varpTriggers);
    addIfNew(component, c.onInvTransmit, Inv::updates, c.updatedInventoriesReaderIndex, c.inventoryTriggers);
    addIfNew(component, c.onStatTransmit, PlayerSkillXpTable::updates, c.updatedStatsReaderIndex, c.statTriggers);
    const int last = c.lastTransmitTimer;
    if (Chat::transmitAt > last) add(s_others, component, c.onMsg);
    if (FriendsList::transmitAt > last) add(s_others, component, c.onFriendTransmit);
    if (ClanChat::transmitAt > last) add(s_others, component, c.onClanTransmit);
    if (StockMarketManager::transmitAt > last) add(s_others, component, c.onStockTransmit);
    if (InterfaceList::miscTransmitAt > last) add(s_others, component, c.onMiscTransmit);
    c.lastTransmitTimer = InterfaceList::transmitTimer;
    if (c.onKey != nullptr) {
        for (const InterfaceInput::Key& key : InterfaceInput::typed) {
            HookRequest request(component, c.onKey);
            request.keyCode = key.code;
            request.keyChar = key.character;
            s_others.push_back(Waiting{request, false});
        }
    }
    if (Camera::pathJustEnded) add(s_others, component, c.onMinimapUnlock);
}

// One of the newer kind. Returns false if nothing in it needs a look.
bool updateNewer(const Ref<Component>& component, const Box& box, int x, int y) {
    Component& c = *component;
    MouseState mouse;
    mouse.isOver = box.contains(Mouse::lastMouseX, Mouse::lastMouseY);
    mouse.isDown = Mouse::pressedButton == 1 && mouse.isOver;
    mouse.isClicked = Mouse::clickButton == 1 && box.contains(Mouse::clickX, Mouse::clickY);
    pressKeys(c);
    if (mouse.isClicked) Dragging::start(component, Mouse::clickX - x, Mouse::clickY - y);
    if (Dragging::component != nullptr && Dragging::component != component && mouse.isOver && InterfaceList::getServerActiveProperties(c)->isDragTarget()) {
        Dragging::target = component;
    }
    if (component == Dragging::area) Dragging::foundArea(x, y);
    if (!c.hasEventHandlers && c.clientCode == 0) return true;
    if (mouse.isOver && MouseWheel::wheelRotation != 0) addOfMouse(s_others, component, c.onScroll, 0, MouseWheel::wheelRotation);
    const bool isMouseBusy = Dragging::component != nullptr || HeldItem::inventory != nullptr || MiniMenu::isOpen || (c.clientCode != WORLD_MAP && InterfaceInput::worldMapDrag != InterfaceInput::NOT_DRAGGED);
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
    const int mouseX = Mouse::lastMouseX, mouseY = Mouse::lastMouseY, end = barY + c.height;
    const int beside = s_isScrolling ? 32 : 0;
    s_isScrolling = false;
    if (Mouse::pressedButton != 0) {
        const bool isOnBar = mouseX >= barX && mouseX < barX + WIDTH;
        if (isOnBar && mouseY >= barY && mouseY < barY + ARROW) {
            c.scrollY -= 4;
            InterfaceList::redraw(c);
        } else if (isOnBar && mouseY >= end - ARROW && mouseY < end) {
            c.scrollY += 4;
            InterfaceList::redraw(c);
        } else if (mouseX >= barX - beside && mouseX < barX + WIDTH + beside && mouseY >= barY + ARROW && mouseY < end - ARROW) {
            const int thumb = std::max(divide(c.height * (c.height - 2 * ARROW), c.scrollMaxV), 8);
            c.scrollY = divide((c.scrollMaxV - c.height) * (mouseY - thumb / 2 - barY - ARROW), c.height - thumb - 2 * ARROW);
            InterfaceList::redraw(c);
            s_isScrolling = true;
        }
    }
    if (MouseWheel::wheelRotation != 0 && mouseX >= barX - c.width && mouseX < barX + WIDTH && mouseY >= barY && mouseY <= end) {
        c.scrollY += MouseWheel::wheelRotation * PER_TURN;
        InterfaceList::redraw(c);
    }
}

void updateOlder(const Ref<Component>& component, const Components& components, const Box& box, int x, int y) {
    Component& c = *component;
    if (Dragging::component != nullptr || HeldItem::inventory != nullptr || MiniMenu::isOpen) return;
    if (box.contains(Mouse::lastMouseX, Mouse::lastMouseY)) {
        if (c.hoverOverlayer >= 0) InterfaceInput::hovered = components[c.hoverOverlayer];
        else if (c.overColor != 0) InterfaceInput::hovered = component;
        if (c.type == TOOLTIP_TEXT) InterfaceInput::tooltipOf = component;
    }
    if (c.scrollMaxV > c.height) scroll(c, x + c.width, y);
}

// ---- All of them ----

void updateInterface(int id, const Box& clip, int x, int y);

// Something that lets nothing below it have the mouse
void blockBelow() {
    for (const Waiting& waiting : s_others) {
        if (waiting.isOfMouse) waiting.request.source->mouseOver = false;
    }
    s_others.erase(std::remove_if(s_others.begin(), s_others.end(), [](const Waiting& waiting) { return waiting.isOfMouse; }), s_others.end());
    if (Dragging::cycles == 0) Dragging::cancel();
    InterfaceInput::worldMapDrag = InterfaceInput::NOT_DRAGGED;
}

bool canDoSomething(const Component& c) {
    return !c.if3 || c.type == LAYER || c.hasEventHandlers || InterfaceList::getServerActiveProperties(c)->events != 0 || &c == Dragging::area.get() || c.clientCode == MINI_MAP;
}

// Those that are in a layer. x, y: its corner
void updateLayer(const Components components, int layer, const Box& clip, int x, int y) {
    for (int i = 0; i < components.length(); i++) {
        const Ref<Component> component = components[i];  // a key that is pressed may close the interface
        if (component == nullptr || component->overlayer != layer) continue;
        Component& c = *component;
        if (!canDoSomething(c) || (c.if3 && InterfaceList::isHidden(c))) continue;
        const int left = x + c.x, top = y + c.y, edge = c.type == LINE ? 1 : 0;
        const Box box = c.type == INVENTORY ? clip : clip.part(left, top, c.width + edge, c.height + edge);
        if (component == Dragging::component) Dragging::foundComponent(left, top);
        if (c.if3 && box.isEmpty()) continue;
        if (c.type == LAYER) {
            if (!c.if3 && InterfaceList::isHidden(c) && InterfaceInput::hovered != component) continue;
            if (c.noClickThrough && box.contains(Mouse::lastMouseX, Mouse::lastMouseY)) blockBelow();
        }
        if (c.if3) {
            if (!updateNewer(component, box, left, top)) continue;
        } else {
            updateOlder(component, components, box, left, top);
        }
        if (c.type != LAYER) continue;
        updateLayer(components, c.id, box, left - c.scrollX, top - c.scrollY);
        if (c.createdComponents != nullptr) updateLayer(c.createdComponents, c.id, box, left - c.scrollX, top - c.scrollY);
        const Ref<ComponentPointer> opened = InterfaceList::openInterfaces->get(c.id);
        if (opened != nullptr) updateInterface(opened->interfaceId, box, left, top);
    }
}

void updateInterface(int id, const Box& clip, int x, int y) {
    if (InterfaceList::load(id)) updateLayer(InterfaceList::components[id], NO_LAYER, clip, x, y);
}

Ref<Component> s_hoveredBefore, s_tooltipOfBefore;
int s_tooltipCycles = 0;

void redrawBoth(const Ref<Component>& before, const Ref<Component>& now) {
    if (before == now) return;
    if (before != nullptr) InterfaceList::redraw(*before);
    if (now != nullptr) InterfaceList::redraw(*now);
}

} // namespace

std::vector<InterfaceInput::Key> InterfaceInput::typed;
int InterfaceInput::mouseX = 0, InterfaceInput::mouseY = 0;
InterfaceInput::MapDrag InterfaceInput::worldMapDrag = NOT_DRAGGED;
Ref<Component> InterfaceInput::hovered, InterfaceInput::tooltipOf;

bool InterfaceInput::isTooltipShown() { return s_tooltipCycles == TOOLTIP_DELAY; }
void InterfaceInput::addScript(const Ref<Component>& component, const ScriptCall& script) { add(s_others, component, script); }

void InterfaceInput::begin() {
    typed.clear();
    while (Keyboard::nextKey() && (int)typed.size() < MOST_KEYS) typed.push_back(Key{Keyboard::keyCode, Keyboard::keyChar});
}

void InterfaceInput::update() {
    s_hoveredBefore = hovered;
    s_tooltipOfBefore = tooltipOf;
    hovered = tooltipOf = nullptr;
    WorldMap::component = nullptr;
    if (InterfaceList::topLevelInterface != -1) updateInterface(InterfaceList::topLevelInterface, Box{0, 0, GameShell::canvasWidth, GameShell::canvasHeight}, 0, 0);
    InterfaceList::transmitTimer++;
}

void InterfaceInput::runScripts() {
    for (std::deque<Waiting>* const scripts : {&s_timers, &s_ends, &s_others}) {
        while (!scripts->empty()) {
            const HookRequest request = scripts->front().request;
            scripts->pop_front();
            if (stillExists(*request.source)) ScriptRunner::run(request);
        }
    }
    if (WorldMap::component == nullptr) worldMapDrag = NOT_DRAGGED;
}

void InterfaceInput::end() {
    redrawBoth(s_hoveredBefore, hovered);
    if (isTooltipShown()) redrawBoth(s_tooltipOfBefore, tooltipOf);
    if (tooltipOf == nullptr) {
        if (s_tooltipCycles > 0) s_tooltipCycles--;
    } else if (!isTooltipShown()) {
        s_tooltipCycles++;
        if (isTooltipShown()) InterfaceList::redraw(*tooltipOf);
    }
}

} // namespace rt4
