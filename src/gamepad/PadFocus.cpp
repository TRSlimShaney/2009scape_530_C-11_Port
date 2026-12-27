// See PadFocus.h.
#include "gamepad/PadFocus.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>
#include "core/Object.h"
#include "platform/Overlay.h"
#include "client/Client.h"
#include "client/GameShell.h"
#include "core/Text.h"
#include "gamepad/PadControls.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadKeys.h"
#include "gamepad/PadSettings.h"
#include "gamepad/PadWheel.h"
#include "graphics/GlRenderer.h"
#include "net/ClientProt.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMap.h"
#include "ui/HeldItem.h"
#include "ui/MenuActions.h"
#include "ui/MenuEntries.h"
#include "ui/MiniMenu.h"
#include "ui/Selection.h"
#include "ui/Mouse.h"
#include "ui/WorldMap.h"

namespace rt4 {

namespace {

using platform::Gamepad;
using platform::Overlay;

const int INVENTORY = 149;       // the interface of the player's own items
const double OPEN_TIME = 1.8;     // for a tab to show
const double SETTLE_TIME = 0.4;    // for the one before to be gone
const double TOGGLED_TIME = 0.9;   // nothing by then: it was open, and is closed now
const double PRESS_TIME = 0.06;   // at least, or the game may miss it
const double CARRY_AFTER = 0.3;   // held so long over an item, it can be put down on empty places
const double MAP_SPEED = 1200.0;  // of the world map, in half pixels a second
const double SCROLL_SPEED = 14.0; // notches a second

struct Spot {
    PadFocus::Rect rect;
    int id, child, slot;  // of the component, of one it made, and of an inventory; -1 for none
    bool window, item;
    Ref<Component> scroller;
    bool is(const Spot& o) const { return id == o.id && child == o.child && slot == o.slot; }
    int x() const { return (rect.left + rect.right) / 2; }
    int y() const { return (rect.top + rect.bottom) / 2; }
};

std::vector<Spot> s_spots, s_found;
int s_depth = 0;  // in windows, while drawing
bool s_active = false, s_windowMode = false, s_dismissed = false;
Spot s_at;
struct Tab { Spot spot; Text op; };
std::vector<Tab> s_tabs, s_foundTabs;  // the buttons round the screen
Spot s_tab;                            // the one last pressed
bool s_inventoryShown = false, s_foundInventory = false, s_openedTab = false, s_again = false;
bool s_map = false;
double s_opening = 0.0, s_panX = 0.0, s_panY = 0.0;
std::string s_note;
double s_noteFor = 0.0;
bool s_pressed = false;
double s_pressedFor = 0.0;
std::vector<int> s_windows;  // the interfaces that are in windows
double s_wheel = 0.0;
struct Area { PadFocus::Rect rect; int id; bool window; };
std::vector<Area> s_areas, s_foundAreas;  // that scroll
double s_aimFor = 0.0;                    // the pointer is over one of them, for the wheel
int s_afterScroll = -1;
PadFocus::Rect s_drawn = {0, 0, 0, 0};  // where the ring and the label were

bool login() { return theClient().state == Client::TITLE; }
bool armed() { return theClient().selection.kind != Selection::NONE; }
bool watching() { return Gamepad::inUse() && (login() || theClient().state == Client::PLAYING); }

void point(int x, int y) {
    theClient().mouse.moveTo(x, y);
}

void release() {
    if (s_pressed) theClient().mouse.letGo();
    s_pressed = false;
}

const Spot* find(const Spot& what) {
    for (const Spot& s : s_spots)
        if (s.is(what)) return &s;
    return nullptr;
}

double far(const Spot& a, const Spot& b) { return std::hypot((double)(a.x() - b.x()), (double)(a.y() - b.y())); }

// The nearest to where it was: what had the focus is gone.
const Spot* closest(bool window) {
    const Spot* best = nullptr;
    for (const Spot& s : s_spots)
        if ((!window || s.window) && (!best || far(s, s_at) < far(*best, s_at))) best = &s;
    return best;
}

// The first as one reads, but in a bank or a shop an item rather than its buttons.
const Spot* first(bool window, int interface_) {
    const Spot* best = nullptr;
    for (const Spot& s : s_spots) {
        if ((window && !s.window) || (interface_ != -1 && s.id >> 16 != interface_)) continue;
        if (best && best->item != s.item) {
            if (s.item) best = &s;
            continue;
        }
        if (!best || s.rect.top < best->rect.top - 4 || (s.rect.top <= best->rect.top + 4 && s.rect.left < best->rect.left)) best = &s;
    }
    return best;
}

void enter(const Spot& at, bool window) {
    s_active = true;
    s_windowMode = window;
    s_at = at;
}

void press(int button, const Spot& at) {
    point(at.x(), at.y());
    PadControls::click(button);
    if (button != 1) return;
    theClient().mouse.hold(1);
    s_pressed = true;
    s_pressedFor = 0.0;
}

// Whether it is in the panel the tabs open.
bool inPanel(const Spot& s) {
    if (s.window || s.id >> 16 == theClient().interfaces.topLevelInterface) return false;
    if (!theClient().gl.enabled) return s.x() > 516 && s.y() > 200;
    return s.x() > theClient().canvasWidth - 240 && s.y() > theClient().canvasHeight - 320;
}

const Spot* firstInPanel() {
    const Spot* best = nullptr;
    for (const Spot& s : s_spots)
        if (inPanel(s) && (!best || s.rect.top < best->rect.top - 4 || (s.rect.top <= best->rect.top + 4 && s.rect.left < best->rect.left))) best = &s;
    return best;
}

void tell(const std::string& what) {
    s_note = what;
    s_noteFor = 2.5;
}

// The wheel is for what is under the pointer: with the focus on a button beside a list, the list next to it.
const Area* besideFocus() {
    const Area* best = nullptr;
    double least = 0.0;
    for (const Area& a : s_areas) {
        if (a.window != s_at.window || a.id >> 16 != s_at.id >> 16) continue;
        const double dx = std::max(0, std::max(a.rect.left - s_at.x(), s_at.x() - a.rect.right)), dy = std::max(0, std::max(a.rect.top - s_at.y(), s_at.y() - a.rect.bottom));
        if (best && dx * dx + dy * dy >= least) continue;
        best = &a;
        least = dx * dx + dy * dy;
    }
    return best;
}

bool canScroll(const Spot& s, int way) {
    if (s.scroller == nullptr) return false;
    if (way == Overlay::UP) return s.scroller->scrollY > 0;
    return way == Overlay::DOWN && s.scroller->scrollY < s.scroller->contentHeight - s.scroller->height;
}

void move(int way, bool mayScroll) {
    std::vector<PadFocus::Rect> all;
    std::vector<const Spot*> spots;
    for (const Spot& s : s_spots) {
        // in a window, not out to the buttons round the screen: only it and, for a bank or a shop, the items
        if (s_windowMode && !s.window && !inPanel(s)) continue;
        all.push_back(s.rect);
        spots.push_back(&s);
    }
    const int to = PadFocus::nearest(all, s_at.rect, way);
    // to the end of a list before out of it
    if (mayScroll && canScroll(s_at, way) && (to == -1 || spots[(size_t)to]->scroller != s_at.scroller)) {
        s_wheel += way == Overlay::UP ? -1.0 : 1.0;
        s_afterScroll = way;
        return;
    }
    if (to != -1) s_at = *spots[(size_t)to];
}

void zoomMap(int by) {
    static const int LEVELS[] = {37, 50, 75, 100, 200};
    int at = 0;
    while (at < 4 && LEVELS[at] < theClient().worldMap.zoomPercent()) at++;
    theClient().worldMap.setZoomPercent(LEVELS[std::max(0, std::min(4, at + by))]);
}

bool usable(const Ref<Component>& c) {
    // what the game would list with the pointer there, but over no item
    const int size = theClient().miniMenu.size();
    const Ref<Component> over = theClient().heldItem.hovered;
    MenuEntries::addComponent(*c, -1000, -1000);
    const bool some = theClient().miniMenu.size() > size;
    theClient().miniMenu.truncate(size);
    theClient().heldItem.hovered = over;
    // some do their own thing when clicked; those that do it while held are scroll bars
    return some || (c->isNewer && c->onClickRepeat != nullptr && c->onHold == nullptr && c->onDrag == nullptr);
}

void note(const Ref<Component>& c, int slot, const PadFocus::Rect& r) {
    if (r.right - r.left < 4 || r.bottom - r.top < 4) return;
    Spot s;
    s.rect = r;
    s.id = c->id;
    s.child = c->childId;
    s.slot = slot;
    s.window = s_depth > 0;
    s.item = slot != -1 || c->objId != -1;
    Ref<Component> up = c;
    for (int i = 0; i < 10 && up != nullptr && up->layer != -1; i++) {
        up = theClient().interfaces.getComponent(up->layer);
        if (up != nullptr && up->type == Component::LAYER && up->contentHeight > up->height) {
            s.scroller = up;
            break;
        }
    }
    // of two in one place, only the upper gets the click
    for (size_t i = 0; i < s_found.size();) {
        const PadFocus::Rect& o = s_found[i].rect;
        if (o.left == r.left && o.top == r.top && o.right == r.right && o.bottom == r.bottom) s_found.erase(s_found.begin() + (std::ptrdiff_t)i);
        else i++;
    }
    s_found.push_back(s);
}

void drawFocus() {
    s_drawn = PadFocus::Rect{0, 0, 0, 0};
    if (!PadFocus::active() || theClient().miniMenu.isOpen || s_opening > 0.0) return;
    const PadFocus::Rect r = s_at.rect;
    PadDraw::frame(r.left - 3, r.top - 3, r.right - r.left + 6, r.bottom - r.top + 6, 0x101010);
    PadDraw::frame(r.left - 2, r.top - 2, r.right - r.left + 4, r.bottom - r.top + 4, 0xFFC83C);
    PadDraw::frame(r.left - 1, r.top - 1, r.right - r.left + 2, r.bottom - r.top + 2, 0xFFC83C);
    s_drawn = PadFocus::Rect{r.left - 3, r.top - 3, r.right + 3, r.bottom + 3};
    if (!login() && theClient().miniMenu.size() > 1 && !s_pressed) {
        static const Text MORE = "More", WORLD = "World";
        const Text what = theClient().miniMenu.entries.back().text();
        const bool more = theClient().miniMenu.size() > 2, world = armed() && !s_windowMode;
        const int gap = 5;
        auto part = [&](Gamepad::Button b, const Text& s) { return PadDraw::buttonWidth(b) + gap + PadDraw::textWidth(s); };
        const int width = part(Gamepad::A, what) + (more ? gap * 3 + part(Gamepad::X, MORE) : 0) + (world ? gap * 3 + part(Gamepad::Y, WORLD) : 0);
        int x = std::max(6, std::min((r.left + r.right - width) / 2, theClient().canvasWidth - width - 6));
        const int y = r.top - PadDraw::HEIGHT - 9 >= 0 ? r.top - PadDraw::HEIGHT - 7 : r.bottom + 7;
        PadDraw::fill(x - 4, y - 3, width + 8, PadDraw::HEIGHT + 6, 0, 200);
        s_drawn = PadFocus::Rect{std::min(s_drawn.left, x - 4), std::min(s_drawn.top, y - 3), std::max(s_drawn.right, x + width + 4), std::max(s_drawn.bottom, y + PadDraw::HEIGHT + 3)};
        auto show = [&](Gamepad::Button b, const Text& s, int colour) {
            x += PadDraw::button(b, x, y) + gap;
            PadDraw::text(s, x, y, colour);
            x += PadDraw::textWidth(s) + gap * 3;
        };
        show(Gamepad::A, what, 0xFFFFFF);
        if (more) show(Gamepad::X, MORE, 0xC8C8C8);
        if (world) show(Gamepad::Y, WORLD, 0xC8C8C8);
    }
    PadDraw::changed(s_drawn.left, s_drawn.top, s_drawn.right - s_drawn.left, s_drawn.bottom - s_drawn.top);
}

} // namespace

bool PadFocus::active() { return s_active && watching(); }

int PadFocus::nearest(const std::vector<Rect>& all, const Rect& from, int way) {
    const bool level = way == Overlay::LEFT || way == Overlay::RIGHT, onward = way == Overlay::RIGHT || way == Overlay::DOWN;
    // two passes: rather what is about that way, then anything further on
    for (int pass = 0; pass < 2; pass++) {
        int best = -1;
        double least = 0.0;
        for (size_t i = 0; i < all.size(); i++) {
            const Rect& r = all[i];
            const double middle = level ? (r.left + r.right) / 2.0 : (r.top + r.bottom) / 2.0, mine = level ? (from.left + from.right) / 2.0 : (from.top + from.bottom) / 2.0;
            const double on = onward ? middle - mine : mine - middle;
            if (on <= 2.0) continue;
            const double gap = std::max(0.0, (double)(level ? (onward ? r.left - from.right : from.left - r.right) : (onward ? r.top - from.bottom : from.top - r.bottom)));
            const double aside = std::max(0.0, (double)(level ? std::max(r.top - from.bottom, from.top - r.bottom) : std::max(r.left - from.right, from.left - r.right)));
            const double off = std::fabs(level ? (r.top + r.bottom - from.top - from.bottom) / 2.0 : (r.left + r.right - from.left - from.right) / 2.0);
            if (pass == 0 && aside > gap * 1.5) continue;
            const double cost = gap + on * 0.1 + aside * 2.0 + off * 0.3;
            if (best == -1 || cost < least) {
                best = (int)i;
                least = cost;
            }
        }
        if (best != -1) return best;
    }
    return -1;
}

void PadFocus::begin() {
    if (!watching() || theClient().miniMenu.isOpen) return;
    s_found.clear();
    s_depth = 0;
    s_foundInventory = false;
    s_foundTabs.clear();
    s_foundAreas.clear();
}

void PadFocus::window(bool entered) { s_depth += entered ? 1 : -1; }

void PadFocus::cover(int left, int top, int right, int bottom) {
    if (!watching() || theClient().miniMenu.isOpen) return;
    for (size_t i = 0; i < s_found.size();) {
        const int x = s_found[i].x(), y = s_found[i].y();
        if (x >= left && x < right && y >= top && y < bottom) s_found.erase(s_found.begin() + (std::ptrdiff_t)i);
        else i++;
    }
}

void PadFocus::found(const Ref<Component>& c, int x, int y, int left, int top, int right, int bottom) {
    if (!watching() || theClient().miniMenu.isOpen) return;
    if (c->id >> 16 == INVENTORY) s_foundInventory = true;
    if (c->type == Component::LAYER && c->contentHeight > c->height && right - left > 8 && bottom - top > 8)
        s_foundAreas.push_back(Area{Rect{left, top, right, bottom}, c->id, s_depth > 0});
    if (c->clientCode == Component::GAME || c->clientCode == Component::LOGIN_SCENE || c->clientCode == Component::MINI_MAP || c->clientCode == Component::WORLD_MAP) return;
    if (c->type == Component::INVENTORY) {
        const bool carrying = s_pressed && s_pressedFor > CARRY_AFTER;
        int slot = 0;
        for (int row = 0; row < c->baseHeight; row++) {
            for (int column = 0; column < c->baseWidth; column++, slot++) {
                if (c->objTypes.at(slot) <= 0 && !(carrying && c->id == s_at.id)) continue;
                int sx = x + column * (c->invMarginX + 32), sy = y + row * (c->invMarginY + 32);
                if (slot < 20) {
                    sx += c->invOffsetX.at(slot);
                    sy += c->invOffsetY.at(slot);
                }
                if (sx + 16 < left || sx + 16 >= right || sy + 16 < top || sy + 16 >= bottom) continue;
                note(c, slot, Rect{sx, sy, sx + 32, sy + 32});
            }
        }
    }
    if (!usable(c)) return;
    note(c, -1, Rect{left, top, right, bottom});
    if (s_depth > 0 || !c->isNewer || c->id >> 16 != theClient().interfaces.topLevelInterface || s_found.empty()) return;
    const Text op = theClient().interfaces.getOp(*c, 0);
    if (op != nullptr) s_foundTabs.push_back(Tab{s_found.back(), op});
}

void PadFocus::end() {
    if (!watching() || theClient().miniMenu.isOpen) return;
    s_spots.swap(s_found);
    s_tabs.swap(s_foundTabs);
    s_areas.swap(s_foundAreas);
    const bool map = theClient().worldMap.component != nullptr, mapGone = s_map && !map;
    s_map = map;
    s_inventoryShown = s_foundInventory;
    bool window = false;
    std::vector<int> windows;
    int opened = -1;  // one that wasn't there: it takes the focus, as a message over a shop
    for (const Spot& s : s_spots) {
        window = window || s.window;
        if (!s.window || std::find(windows.begin(), windows.end(), s.id >> 16) != windows.end()) continue;
        windows.push_back(s.id >> 16);
        if (std::find(s_windows.begin(), s_windows.end(), s.id >> 16) == s_windows.end()) opened = s.id >> 16;
    }
    s_windows.swap(windows);
    if (login()) {
        if (!s_active || !find(s_at)) {
            const Spot* at = s_active ? closest(false) : first(false, -1);
            if (at) enter(*at, false);
            else s_active = false;
        }
    } else if (s_map) {
        if ((!s_active || s_opening > 0.0) && !s_spots.empty()) enter(*first(false, -1), false);
    } else if (mapGone) {
        leave();
    } else if (window && !s_windowMode && !s_dismissed) {
        enter(*first(true, -1), true);
    } else if (s_windowMode && opened != -1) {
        enter(*first(true, opened), true);
    } else if (!window) {
        s_dismissed = false;
        if (s_windowMode) leave();
    }
    if (!s_active) return;
    if (const Spot* at = find(s_at)) s_at = *at;  // it may have moved
    else if (const Spot* near_ = closest(s_windowMode)) s_at = *near_;
    else if (s_opening <= 0.0) leave();
}

void PadFocus::leave() {
    release();
    s_active = s_windowMode = s_openedTab = false;
    s_opening = 0.0;
    s_afterScroll = -1;
}

bool PadFocus::map() { return s_map && active(); }

void PadFocus::openTab(const Text& name, bool panel) {
    for (const Tab& t : s_tabs) {
        if (!t.op.equalsIgnoreCase(name)) continue;
        // a spell for someone in the world is let go of, or it would lead straight back there
        if (panel && theClient().selection.kind == Selection::COMPONENT && !theClient().selection.isUsableOn(Selection::ITEMS) && !theClient().selection.isUsableOn(Selection::COMPONENTS)) PadControls::cancelUse();
        s_tab = t.spot;
        enter(s_tab, false);
        press(1, s_tab);
        s_openedTab = theClient().gl.enabled && panel;  // there a tab can be closed again
        s_opening = OPEN_TIME;
        s_again = !theClient().gl.enabled || !panel;
        return;
    }
}

void PadFocus::assign(int way) {
    if (!active() || login() || way < 0 || way > 3) return;
    PadSettings::Shortcut c;
    c.component = s_at.id;
    c.child = s_at.child;
    const Ref<Component> in = theClient().interfaces.getComponent(s_at.id);
    if (s_at.slot != -1 && in != nullptr) c.item = in->objTypes.at(s_at.slot) - 1;
    PadSettings::now().shortcuts[way] = c;
    PadSettings::save();
    static const char* const NAMES[] = {"up", "down", "left", "right"};
    tell(std::string("On the D-pad now: ") + NAMES[way]);
}

void PadFocus::shortcut(int way) {
    if (way < 0 || way > 3) return;
    const PadSettings::Shortcut& s = PadSettings::now().shortcuts[way];
    if (s.component == -1) {
        tell("Hold LT and press the D-pad on an item or a spell to put it here");
        return;
    }
    Ref<Component> c;
    if (theClient().interfaces.load(s.component >> 16)) c = theClient().interfaces.getComponent(s.component);
    if (c != nullptr && s.child != -1) c = c->children != nullptr && s.child < c->children.length() ? c->children.at(s.child) : Ref<Component>();
    int x = -1000, y = -1000;
    if (c != nullptr && s.item != -1) {
        int slot = 0;
        while (slot < c->objTypes.length() && c->objTypes.at(slot) != s.item + 1) slot++;
        if (slot == c->objTypes.length()) {
            tell("You have none of that");
            return;
        }
        x = slot % c->baseWidth * (c->invMarginX + 32) + 16 + (slot < 20 ? c->invOffsetX.at(slot) : 0);
        y = slot / c->baseWidth * (c->invMarginY + 32) + 16 + (slot < 20 ? c->invOffsetY.at(slot) : 0);
    }
    if (c == nullptr) {
        tell("That isn't there now");
        return;
    }
    // its first option, as the game would list them with the pointer there
    const int size = theClient().miniMenu.size();
    MenuEntries::addComponent(*c, x, y);
    if (theClient().miniMenu.size() > size) {
        theClient().miniMenu.sort();
        MenuActions::run(theClient().miniMenu.top());
    } else {
        tell("That can't be used now");
    }
    theClient().miniMenu.truncate(size);
}

void PadFocus::inventory() {
    if (s_inventoryShown) {
        if (const Spot* at = first(false, INVENTORY)) enter(*at, false);
        return;
    }
    openTab(PadDraw::string("Inventory"));
}

void PadFocus::frame(double seconds, int way) {
    s_noteFor = std::max(0.0, s_noteFor - seconds);
    if (!active()) {
        if (s_active) leave();
        return;
    }
    if (s_pressed) {
        s_pressedFor += seconds;
        if (s_pressedFor >= PRESS_TIME && !Gamepad::held(Gamepad::A)) release();
    }
    if (s_opening > 0.0) {
        s_opening -= seconds;
        const double since = OPEN_TIME - s_opening;
        const Spot* at = since > SETTLE_TIME ? firstInPanel() : nullptr;
        if (at) {
            s_at = *at;
            s_opening = 0.0;
        } else if (since > TOGGLED_TIME && !s_again) {
            press(1, s_tab);
            s_again = true;
            s_opening = OPEN_TIME;
        } else if (s_opening <= 0.0) {
            leave();
            return;
        }
        point(s_at.x(), s_at.y());
        return;
    }
    if (s_map) {
        const Gamepad::Stick l = Gamepad::leftStick();
        s_panX += l.x * MAP_SPEED * seconds / theClient().worldMap.zoom;
        s_panY -= l.y * MAP_SPEED * seconds / theClient().worldMap.zoom;
        const int x = (int)s_panX, y = (int)s_panY;
        s_panX -= x;
        s_panY -= y;
        if (x != 0 || y != 0) theClient().worldMap.moveTo(theClient().worldMap.viewX + x, theClient().worldMap.viewY + y);
    }
    // a spell for someone in the world: on to there
    if (!s_windowMode && !login() && theClient().selection.kind == Selection::COMPONENT && !theClient().selection.isUsableOn(Selection::ITEMS) && !theClient().selection.isUsableOn(Selection::COMPONENTS)) {
        leave();
        return;
    }
    if (s_afterScroll != -1) {
        move(s_afterScroll, false);
        s_afterScroll = -1;
    }
    if (way != -1) move(way, true);
    const float push = Gamepad::rightStick().y;
    s_wheel -= push * SCROLL_SPEED * seconds;
    s_aimFor = push != 0.0f ? 0.15 : s_aimFor - seconds;
    if (s_aimFor > 0.0 && s_at.scroller == nullptr && !s_pressed) {
        if (const Area* a = besideFocus()) {
            point((a->rect.left + a->rect.right) / 2, (a->rect.top + a->rect.bottom) / 2);
            return;
        }
    }
    point(s_at.x(), s_at.y());
}

int PadFocus::takeWheel() {
    const int whole = (int)s_wheel;
    s_wheel -= whole;
    return whole;
}

void PadFocus::button(Gamepad::Button button) {
    if (s_opening > 0.0) return;
    switch (button) {
        case Gamepad::A: press(1, s_at); return;
        case Gamepad::X:
            if (!login()) press(2, s_at);
            return;
        case Gamepad::Y:
            if (login() || s_windowMode || s_map) PadKeys::open();
            else leave();
            return;
        case Gamepad::B:
            if (login() || PadControls::cancelUse()) return;
            if (s_windowMode) {
                ClientProt::closeWidget();
                leave();
                s_dismissed = true;
                return;
            }
            if (s_map) {
                openTab(PadDraw::string("Close"), false);
                return;
            }
            if (s_openedTab) press(1, s_tab);
            leave();
            return;
        case Gamepad::LB:
        case Gamepad::RB:
            if (s_map) zoomMap(button == Gamepad::RB ? 1 : -1);
            return;
        default: return;
    }
}

void PadFocus::draw() {
    if (s_drawn.right > s_drawn.left) PadDraw::changed(s_drawn.left, s_drawn.top, s_drawn.right - s_drawn.left, s_drawn.bottom - s_drawn.top);
    drawFocus();
    if (s_noteFor > 0.0) {
        const Text s = PadDraw::string(s_note);
        const int width = PadDraw::textWidth(s) + 16, x = (theClient().canvasWidth - width) / 2, y = theClient().canvasHeight / 4;
        PadDraw::fill(x, y, width, 23, 0, 200);
        PadDraw::text(s, x + 8, y + 3, 0xFFC83C);
        PadDraw::changed(x, y, width, 23);
    }
    PadWheel::draw();
    PadKeys::draw();
}

} // namespace rt4
