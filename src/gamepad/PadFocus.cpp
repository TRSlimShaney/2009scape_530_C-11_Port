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
#include "config/ConsoleProfile.h"
#include "ui/DisplayMode.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMap.h"
#include "ui/HeldItem.h"
#include "ui/MenuActions.h"
#include "ui/MenuEntries.h"
#include "ui/MiniMenu.h"
#include "ui/NativeLayout.h"
#include "ui/Selection.h"
#include "ui/Mouse.h"
#include "ui/WorldMap.h"
#include "world/SmoothMotion.h"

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
    PadFocus::Rect windowRect;  // if it is in one
    Ref<Component> scroller;
    bool is(const Spot& o) const { return id == o.id && child == o.child && slot == o.slot; }
    int x() const { return (rect.left + rect.right) / 2; }
    int y() const { return (rect.top + rect.bottom) / 2; }
};

struct Tab { Spot spot; Text op; };
struct Area { PadFocus::Rect rect; int id; bool window; };

bool login(Client& client) { return client.state == Client::TITLE; }
bool armed(Client& client) { return client.selection.kind != Selection::NONE; }
bool watching(Client& client) { return Gamepad::inUse() && (login(client) || client.state == Client::PLAYING); }

void point(Client& client, int x, int y) {
    client.mouse.moveTo(x, y);
}

} // namespace

struct PadFocus::Hidden {
    std::vector<Spot> spots, found;
    std::vector<PadFocus::Rect> inside;  // the windows it is in, while drawing
    bool active = false, windowMode = false, dismissed = false;
    Spot at;
    std::vector<Tab> tabs, foundTabs;  // the buttons round the screen
    Spot tab;                            // the one last pressed
    bool inventoryShown = false, foundInventory = false, openedTab = false, again = false;
    bool map = false, toPanel = false;  // on to the panel, as soon as it is there
    double opening = 0.0, panX = 0.0, panY = 0.0;
    std::string note;
    double noteFor = 0.0;
    bool pressed = false;
    double pressedFor = 0.0;
    std::vector<int> windows;  // the interfaces that are in windows
    double wheel = 0.0;
    std::vector<Area> areas, foundAreas;  // that scroll
    double aimFor = 0.0;                    // the pointer is over one of them, for the wheel
    int afterScroll = -1;
    PadFocus::Rect drawn = {0, 0, 0, 0};  // where the ring and the label were
};

namespace {

typedef PadFocus::Hidden Hidden;

void release(Client& client, Hidden& my) {
    if (my.pressed) client.mouse.letGo();
    my.pressed = false;
}

const Spot* find(Hidden& my, const Spot& what) {
    for (const Spot& s : my.spots)
        if (s.is(what)) return &s;
    return nullptr;
}

double far(const Spot& a, const Spot& b) { return std::hypot((double)(a.x() - b.x()), (double)(a.y() - b.y())); }

// The nearest to where it was: what had the focus is gone.
const Spot* closest(Hidden& my, bool window) {
    const Spot* best = nullptr;
    for (const Spot& s : my.spots)
        if ((!window || s.window) && (!best || far(s, my.at) < far(*best, my.at))) best = &s;
    return best;
}

// The first as one reads, but in a bank or a shop an item rather than its buttons.
const Spot* first(Hidden& my, bool window, int interface_) {
    const Spot* best = nullptr;
    for (const Spot& s : my.spots) {
        if ((window && !s.window) || (interface_ != -1 && s.id >> 16 != interface_)) continue;
        if (best && best->item != s.item) {
            if (s.item) best = &s;
            continue;
        }
        if (!best || s.rect.top < best->rect.top - 4 || (s.rect.top <= best->rect.top + 4 && s.rect.left < best->rect.left)) best = &s;
    }
    return best;
}

void enter(Hidden& my, const Spot& at, bool window) {
    my.active = true;
    my.windowMode = window;
    my.at = at;
}

void press(Client& client, Hidden& my, int button, const Spot& at) {
    point(client, at.x(), at.y());
    client.padControls.click(button);
    if (button != 1) return;
    client.mouse.hold(1);
    my.pressed = true;
    my.pressedFor = 0.0;
}

// Whether it is in the panel the tabs open.
bool inPanel(Client& client, const Spot& s) {
    if (s.window || s.id >> 16 == client.interfaces.topLevelInterface) return false;
    if (!client.displayMode.hasHdView()) return s.x() > 516 && s.y() > 200;
    return s.x() > client.canvasWidth - 240 && s.y() > client.canvasHeight - 320 && !(ConsoleProfile::isNative() && NativeLayout::isOfChat(s.id >> 16));
}

const Spot* firstInPanel(Client& client, Hidden& my) {
    const Spot* best = nullptr;
    for (const Spot& s : my.spots)
        if (inPanel(client, s) && (!best || s.rect.top < best->rect.top - 4 || (s.rect.top <= best->rect.top + 4 && s.rect.left < best->rect.left))) best = &s;
    return best;
}

void tell(Hidden& my, const std::string& what) {
    my.note = what;
    my.noteFor = 2.5;
}

// The wheel is for what is under the pointer: with the focus on a button beside a list, the list next to it.
const Area* besideFocus(Hidden& my) {
    const Area* best = nullptr;
    double least = 0.0;
    for (const Area& a : my.areas) {
        if (a.window != my.at.window || a.id >> 16 != my.at.id >> 16) continue;
        const double dx = std::max(0, std::max(a.rect.left - my.at.x(), my.at.x() - a.rect.right)), dy = std::max(0, std::max(a.rect.top - my.at.y(), my.at.y() - a.rect.bottom));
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

void move(Client& client, Hidden& my, int way, bool mayScroll) {
    std::vector<PadFocus::Rect> all;
    std::vector<const Spot*> spots;
    for (const Spot& s : my.spots) {
        // in a window, not out to the buttons round the screen: only it and, for a bank or a shop, the items
        if (my.windowMode && !s.window && !inPanel(client, s)) continue;
        all.push_back(s.rect);
        spots.push_back(&s);
    }
    const int to = PadFocus::nearest(all, my.at.rect, way);
    // to the end of a list before out of it
    if (mayScroll && canScroll(my.at, way) && (to == -1 || spots[(size_t)to]->scroller != my.at.scroller)) {
        my.wheel += way == Overlay::UP ? -1.0 : 1.0;
        my.afterScroll = way;
        return;
    }
    if (to != -1) my.at = *spots[(size_t)to];
    else if (way == Overlay::RIGHT && my.windowMode && my.at.window) my.toPanel = NativeLayout::slideIn(client);
}

void zoomMap(Client& client, int by) {
    static const int LEVELS[] = {37, 50, 75, 100, 200};
    int at = 0;
    while (at < 4 && LEVELS[at] < client.worldMap.zoomPercent()) at++;
    client.worldMap.setZoomPercent(LEVELS[std::max(0, std::min(4, at + by))]);
}

bool usable(Client& client, const Ref<Component>& c) {
    // what the game would list with the pointer there, but over no item
    const int size = client.miniMenu.size();
    const Ref<Component> over = client.heldItem.hovered;
    MenuEntries::addComponent(client, *c, -1000, -1000);
    const bool some = client.miniMenu.size() > size;
    client.miniMenu.truncate(size);
    client.heldItem.hovered = over;
    // some do their own thing when clicked; those that do it while held are scroll bars
    return some || (c->isNewer && c->scripts.has(ScriptCalls::CLICK_REPEAT) && !c->scripts.has(ScriptCalls::HOLD) && !c->scripts.has(ScriptCalls::DRAG));
}

void note(Client& client, Hidden& my, const Ref<Component>& c, int slot, const PadFocus::Rect& r) {
    if (r.right - r.left < 4 || r.bottom - r.top < 4) return;
    Spot s;
    s.rect = r;
    s.id = c->id;
    s.child = c->childId;
    s.slot = slot;
    s.window = !my.inside.empty();
    if (s.window) s.windowRect = my.inside.back();
    s.item = slot != -1 || c->objId != -1;
    Ref<Component> up = c;
    for (int i = 0; i < 10 && up != nullptr && up->layer != -1; i++) {
        up = client.interfaces.getComponent(up->layer);
        if (up != nullptr && up->type == Component::LAYER && up->contentHeight > up->height) {
            s.scroller = up;
            break;
        }
    }
    // of two in one place, only the upper gets the click
    for (size_t i = 0; i < my.found.size();) {
        const PadFocus::Rect& o = my.found[i].rect;
        if (o.left == r.left && o.top == r.top && o.right == r.right && o.bottom == r.bottom) my.found.erase(my.found.begin() + (std::ptrdiff_t)i);
        else i++;
    }
    my.found.push_back(s);
}

void drawFocus(Client& client, Hidden& my) {
    my.drawn = PadFocus::Rect{0, 0, 0, 0};
    if (!client.padFocus.active() || client.miniMenu.isOpen || my.opening > 0.0) return;
    const PadFocus::Rect r = my.at.rect;
    PadDraw::frame(client, r.left - 3, r.top - 3, r.right - r.left + 6, r.bottom - r.top + 6, 0x101010);
    PadDraw::frame(client, r.left - 2, r.top - 2, r.right - r.left + 4, r.bottom - r.top + 4, 0xFFC83C);
    PadDraw::frame(client, r.left - 1, r.top - 1, r.right - r.left + 2, r.bottom - r.top + 2, 0xFFC83C);
    my.drawn = PadFocus::Rect{r.left - 3, r.top - 3, r.right + 3, r.bottom + 3};
    if (!login(client) && client.miniMenu.size() > 1 && !my.pressed) {
        static const Text MORE = "More", WORLD = "World";
        const Text what = client.miniMenu.entries.back().text();
        const bool more = client.miniMenu.size() > 2, world = armed(client) && !my.windowMode;
        const int gap = 5;
        auto part = [&](Gamepad::Button b, const Text& s) { return PadDraw::buttonWidth(client, b) + gap + PadDraw::textWidth(client, s); };
        const int width = part(Gamepad::A, what) + (more ? gap * 3 + part(Gamepad::X, MORE) : 0) + (world ? gap * 3 + part(Gamepad::Y, WORLD) : 0);
        const int edge = ConsoleProfile::isNative() ? +NativeLayout::EDGE : 6;
        int x = std::max(edge, std::min((r.left + r.right - width) / 2, client.canvasWidth - width - edge));
        const int hidden = ConsoleProfile::isNative() ? NativeLayout::EDGE - 6 : 0;  // at the top and the bottom
        const auto lower = [hidden](const PadFocus::Rect& one) { return PadFocus::Rect{one.left, one.top - hidden, one.right, one.bottom - hidden}; };
        const PadFocus::Rect window = lower(my.at.windowRect);
        const int y = hidden + PadFocus::labelTop(lower(r), my.at.window ? &window : nullptr, PadDraw::HEIGHT, client.canvasHeight - 2 * hidden);
        PadDraw::fill(client, x - 4, y - 3, width + 8, PadDraw::HEIGHT + 6, 0, 200);
        my.drawn = PadFocus::Rect{std::min(my.drawn.left, x - 4), std::min(my.drawn.top, y - 3), std::max(my.drawn.right, x + width + 4), std::max(my.drawn.bottom, y + PadDraw::HEIGHT + 3)};
        auto show = [&](Gamepad::Button b, const Text& s, int colour) {
            x += PadDraw::button(client, b, x, y) + gap;
            PadDraw::text(client, s, x, y, colour);
            x += PadDraw::textWidth(client, s) + gap * 3;
        };
        show(Gamepad::A, what, 0xFFFFFF);
        if (more) show(Gamepad::X, MORE, 0xC8C8C8);
        if (world) show(Gamepad::Y, WORLD, 0xC8C8C8);
    }
    PadDraw::changed(client, my.drawn.left, my.drawn.top, my.drawn.right - my.drawn.left, my.drawn.bottom - my.drawn.top);
}

} // namespace

PadFocus::PadFocus(Client& client) : client_(client), hidden(new Hidden()) {}
PadFocus::~PadFocus() = default;

bool PadFocus::active() { Hidden& my = *hidden; return my.active && watching(client_); }

int PadFocus::labelTop(const Rect& at, const Rect* window, int height, int canvasHeight) {
    const int GAP = 7, EDGE = 9;
    if (window != nullptr) {
        const bool fitsAbove = window->top - height - EDGE >= 0, fitsBelow = window->bottom + GAP + height + 3 <= canvasHeight;
        const bool isLow = window->top + window->bottom > canvasHeight;  // below it are the chat's buttons
        if (fitsAbove && (isLow || !fitsBelow)) return window->top - height - GAP;
        if (fitsBelow) return window->bottom + GAP;
    }
    return at.top - height - EDGE >= 0 ? at.top - height - GAP : at.bottom + GAP;
}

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
    Hidden& my = *hidden;
    if (!watching(client_) || client_.miniMenu.isOpen) return;
    my.found.clear();
    my.inside.clear();
    my.foundInventory = false;
    my.foundTabs.clear();
    my.foundAreas.clear();
}

void PadFocus::enterWindow(const Rect& rect) { hidden->inside.push_back(rect); }
void PadFocus::leaveWindow() { if (!hidden->inside.empty()) hidden->inside.pop_back(); }

void PadFocus::cover(int left, int top, int right, int bottom) {
    Hidden& my = *hidden;
    if (!watching(client_) || client_.miniMenu.isOpen) return;
    for (size_t i = 0; i < my.found.size();) {
        const int x = my.found[i].x(), y = my.found[i].y();
        if (x >= left && x < right && y >= top && y < bottom) my.found.erase(my.found.begin() + (std::ptrdiff_t)i);
        else i++;
    }
}

void PadFocus::found(const Ref<Component>& c, int x, int y, int left, int top, int right, int bottom) {
    Hidden& my = *hidden;
    if (!watching(client_) || client_.miniMenu.isOpen) return;
    if (c->id >> 16 == INVENTORY) my.foundInventory = true;
    if (c->type == Component::LAYER && c->contentHeight > c->height && right - left > 8 && bottom - top > 8)
        my.foundAreas.push_back(Area{Rect{left, top, right, bottom}, c->id, !my.inside.empty()});
    if (c->clientCode == Component::GAME || c->clientCode == Component::LOGIN_SCENE || c->clientCode == Component::MINI_MAP || c->clientCode == Component::WORLD_MAP) return;
    if (c->type == Component::INVENTORY) {
        const bool carrying = my.pressed && my.pressedFor > CARRY_AFTER;
        int slot = 0;
        for (int row = 0; row < c->baseHeight; row++) {
            for (int column = 0; column < c->baseWidth; column++, slot++) {
                if (c->items->objTypes.at(slot) <= 0 && !(carrying && c->id == my.at.id)) continue;
                int sx = x + column * (c->items->marginX + 32), sy = y + row * (c->items->marginY + 32);
                if (slot < 20) {
                    sx += c->items->offsetX.at(slot);
                    sy += c->items->offsetY.at(slot);
                }
                if (sx + 16 < left || sx + 16 >= right || sy + 16 < top || sy + 16 >= bottom) continue;
                note(client_, my, c, slot, Rect{sx, sy, sx + 32, sy + 32});
            }
        }
    }
    if (!usable(client_, c)) return;
    note(client_, my, c, -1, Rect{left, top, right, bottom});
    if (!my.inside.empty() || !c->isNewer || c->id >> 16 != client_.interfaces.topLevelInterface || my.found.empty()) return;
    const Text op = client_.interfaces.getOp(*c, 0);
    if (op != nullptr) my.foundTabs.push_back(Tab{my.found.back(), op});
}

void PadFocus::end() {
    Hidden& my = *hidden;
    if (!watching(client_) || client_.miniMenu.isOpen) return;
    my.spots.swap(my.found);
    my.tabs.swap(my.foundTabs);
    my.areas.swap(my.foundAreas);
    const bool map = client_.worldMap.component != nullptr, mapGone = my.map && !map;
    my.map = map;
    my.inventoryShown = my.foundInventory;
    bool window = false;
    std::vector<int> windows;
    int opened = -1;  // one that wasn't there: it takes the focus, as a message over a shop
    for (const Spot& s : my.spots) {
        window = window || s.window;
        if (!s.window || std::find(windows.begin(), windows.end(), s.id >> 16) != windows.end()) continue;
        windows.push_back(s.id >> 16);
        if (std::find(my.windows.begin(), my.windows.end(), s.id >> 16) == my.windows.end()) opened = s.id >> 16;
    }
    my.windows.swap(windows);
    if (login(client_)) {
        if (!my.active || !find(my, my.at)) {
            const Spot* at = my.active ? closest(my, false) : first(my, false, -1);
            if (at) enter(my, *at, false);
            else my.active = false;
        }
    } else if (my.map) {
        if ((!my.active || my.opening > 0.0) && !my.spots.empty()) enter(my, *first(my, false, -1), false);
    } else if (mapGone) {
        leave();
    } else if (window && !my.windowMode && !my.dismissed) {
        enter(my, *first(my, true, -1), true);
    } else if (my.windowMode && opened != -1) {
        enter(my, *first(my, true, opened), true);
    } else if (!window) {
        my.dismissed = false;
        if (my.windowMode) leave();
    }
    if (!my.active) my.toPanel = false;
    if (!my.active) return;
    if (const Spot* const at = my.toPanel && my.windowMode ? firstInPanel(client_, my) : nullptr) {
        my.at = *at;
        my.toPanel = false;
    }
    if (const Spot* at = find(my, my.at)) my.at = *at;  // it may have moved
    else if (const Spot* near_ = closest(my, my.windowMode)) my.at = *near_;
    else if (my.opening <= 0.0) leave();
}

void PadFocus::leave() {
    Hidden& my = *hidden;
    release(client_, my);
    my.active = my.windowMode = my.openedTab = false;
    my.opening = 0.0;
    my.afterScroll = -1;
}

void PadFocus::moveTo(int id) {
    Hidden& my = *hidden;
    for (const Spot& s : my.spots)
        if (s.id == id) return enter(my, s, my.windowMode);
}

bool PadFocus::map() { Hidden& my = *hidden; return my.map && active(); }

void PadFocus::openTab(const Text& name, bool panel) {
    Hidden& my = *hidden;
    for (const Tab& t : my.tabs) {
        if (!t.op.equalsIgnoreCase(name)) continue;
        // a spell for someone in the world is let go of, or it would lead straight back there
        if (panel && client_.selection.kind == Selection::COMPONENT && !client_.selection.isUsableOn(Selection::ITEMS) && !client_.selection.isUsableOn(Selection::COMPONENTS)) client_.padControls.cancelUse();
        my.tab = t.spot;
        enter(my, my.tab, false);
        press(client_, my, 1, my.tab);
        my.openedTab = client_.displayMode.hasHdView() && panel;  // there a tab can be closed again
        my.opening = OPEN_TIME;
        my.again = !client_.displayMode.hasHdView() || !panel;
        return;
    }
}

void PadFocus::assign(int way) {
    Hidden& my = *hidden;
    if (!active() || login(client_) || way < 0 || way > 3) return;
    PadSettings::Shortcut c;
    c.component = my.at.id;
    c.child = my.at.child;
    const Ref<Component> in = client_.interfaces.getComponent(my.at.id);
    if (my.at.slot != -1 && in != nullptr) c.item = in->items->objTypes.at(my.at.slot) - 1;
    client_.padSettings.now().shortcuts[way] = c;
    client_.padSettings.save();
    static const char* const NAMES[] = {"up", "down", "left", "right"};
    tell(my, std::string("On the D-pad now: ") + NAMES[way]);
}

void PadFocus::shortcut(int way) {
    Hidden& my = *hidden;
    if (way < 0 || way > 3) return;
    const PadSettings::Shortcut& s = client_.padSettings.now().shortcuts[way];
    if (s.component == -1) {
        tell(my, std::string("Hold ") + Gamepad::nameOf(Gamepad::LT) + " and press the D-pad on an item or a spell to put it here");
        return;
    }
    Ref<Component> c;
    if (client_.interfaces.load(s.component >> 16)) c = client_.interfaces.getComponent(s.component);
    if (c != nullptr && s.child != -1) c = c->children != nullptr && s.child < c->children.length() ? c->children.at(s.child) : Ref<Component>();
    int x = -1000, y = -1000;
    if (c != nullptr && s.item != -1) {
        int slot = 0;
        while (slot < c->items->objTypes.length() && c->items->objTypes.at(slot) != s.item + 1) slot++;
        if (slot == c->items->objTypes.length()) {
            tell(my, "You have none of that");
            return;
        }
        x = slot % c->baseWidth * (c->items->marginX + 32) + 16 + (slot < 20 ? c->items->offsetX.at(slot) : 0);
        y = slot / c->baseWidth * (c->items->marginY + 32) + 16 + (slot < 20 ? c->items->offsetY.at(slot) : 0);
    }
    if (c == nullptr) {
        tell(my, "That isn't there now");
        return;
    }
    // its first option, as the game would list them with the pointer there
    const int size = client_.miniMenu.size();
    MenuEntries::addComponent(client_, *c, x, y);
    if (client_.miniMenu.size() > size) {
        client_.miniMenu.sort();
        MenuActions::run(client_, client_.miniMenu.top());
    } else {
        tell(my, "That can't be used now");
    }
    client_.miniMenu.truncate(size);
}

void PadFocus::inventory() {
    Hidden& my = *hidden;
    if (my.inventoryShown) {
        if (const Spot* at = first(my, false, INVENTORY)) enter(my, *at, false);
        return;
    }
    openTab(PadDraw::string("Inventory"));
}

void PadFocus::frame(double seconds, int way) {
    Hidden& my = *hidden;
    my.noteFor = std::max(0.0, my.noteFor - seconds);
    if (!active()) {
        if (my.active) leave();
        return;
    }
    if (my.pressed) {
        my.pressedFor += seconds;
        if (my.pressedFor >= PRESS_TIME && !Gamepad::held(Gamepad::A)) release(client_, my);
    }
    if (my.opening > 0.0) {
        my.opening -= seconds;
        const double since = OPEN_TIME - my.opening;
        const Spot* at = since > SETTLE_TIME ? firstInPanel(client_, my) : nullptr;
        if (at) {
            my.at = *at;
            my.opening = 0.0;
        } else if (since > TOGGLED_TIME && !my.again) {
            press(client_, my, 1, my.tab);
            my.again = true;
            my.opening = OPEN_TIME;
        } else if (my.opening <= 0.0) {
            leave();
            return;
        }
        point(client_, my.at.x(), my.at.y());
        return;
    }
    if (my.map) {
        const Gamepad::Stick l = Gamepad::leftStick();
        my.panX += l.x * MAP_SPEED * seconds / client_.worldMap.zoom;
        my.panY -= l.y * MAP_SPEED * seconds / client_.worldMap.zoom;
        const bool isSmooth = client_.smoothMotion.isOn();
        if (isSmooth && (my.panX != 0 || my.panY != 0)) client_.worldMap.moveAtOnce(my.panX, my.panY);
        const int x = isSmooth ? 0 : (int)my.panX, y = isSmooth ? 0 : (int)my.panY;
        my.panX = isSmooth ? 0 : my.panX - x;
        my.panY = isSmooth ? 0 : my.panY - y;
        if (x != 0 || y != 0) client_.worldMap.moveTo(client_.worldMap.viewX + x, client_.worldMap.viewY + y);
    }
    // a spell for someone in the world: on to there
    if (!my.windowMode && !login(client_) && client_.selection.kind == Selection::COMPONENT && !client_.selection.isUsableOn(Selection::ITEMS) && !client_.selection.isUsableOn(Selection::COMPONENTS)) {
        leave();
        return;
    }
    if (my.afterScroll != -1) {
        move(client_, my, my.afterScroll, false);
        my.afterScroll = -1;
    }
    if (way != -1) move(client_, my, way, true);
    const float push = Gamepad::rightStick().y;
    my.wheel -= push * SCROLL_SPEED * seconds;
    my.aimFor = push != 0.0f ? 0.15 : my.aimFor - seconds;
    if (my.aimFor > 0.0 && my.at.scroller == nullptr && !my.pressed) {
        if (const Area* a = besideFocus(my)) {
            point(client_, (a->rect.left + a->rect.right) / 2, (a->rect.top + a->rect.bottom) / 2);
            return;
        }
    }
    point(client_, my.at.x(), my.at.y());
}

int PadFocus::takeWheel() {
    Hidden& my = *hidden;
    const int whole = (int)my.wheel;
    my.wheel -= whole;
    return whole;
}

void PadFocus::button(Gamepad::Button button) {
    Hidden& my = *hidden;
    if (my.opening > 0.0) return;
    switch (button) {
        case Gamepad::A:
            press(client_, my, 1, my.at);
            if (login(client_) && client_.padKeys.isField(my.at.id)) client_.padKeys.open();  // it may be typed in already
            return;
        case Gamepad::X:
            if (!login(client_)) press(client_, my, 2, my.at);
            return;
        case Gamepad::Y:
            if (login(client_) || my.windowMode || my.map) client_.padKeys.open();
            else leave();
            return;
        case Gamepad::B:
            if (login(client_) || client_.padControls.cancelUse()) return;
            if (my.windowMode) {
                ClientProt::closeWidget(client_);
                leave();
                my.dismissed = true;
                return;
            }
            if (my.map) {
                openTab(PadDraw::string("Close"), false);
                return;
            }
            if (my.openedTab) press(client_, my, 1, my.tab);
            leave();
            return;
        case Gamepad::LB:
        case Gamepad::RB:
            if (my.map) zoomMap(client_, button == Gamepad::RB ? 1 : -1);
            else if (my.windowMode && button == Gamepad::RB && my.at.window) my.toPanel = NativeLayout::slideIn(client_);
            else if (my.windowMode && button == Gamepad::LB && !my.at.window) enter(my, *first(my, true, -1), true);
            return;
        default: return;
    }
}

// On a console nothing else says which button opens the world map: it is on the map's icon.
void PadFocus::drawMapHint() {
    Hidden& my = *hidden;
    if (!ConsoleProfile::isOn() || !client_.padControls.playing() || my.windowMode || my.map || client_.miniMenu.isOpen) return;
    const Text name = PadDraw::string("World Map");
    for (const Tab& t : my.tabs) {
        if (!t.op.equalsIgnoreCase(name)) continue;
        const int width = PadDraw::buttonWidth(client_, Gamepad::VIEW), edge = ConsoleProfile::isNative() ? +NativeLayout::EDGE : 2;
        const int x = std::min(t.spot.x() - width / 2, client_.canvasWidth - edge - width), y = t.spot.rect.bottom - 7;
        PadDraw::button(client_, Gamepad::VIEW, x, y);
        if (!ConsoleProfile::hasLargeView()) PadDraw::changed(client_, x, y, width, PadDraw::HEIGHT);  // with it the scene is drawn there each time
        return;
    }
}

void PadFocus::draw() {
    Hidden& my = *hidden;
    drawMapHint();
    if (my.drawn.right > my.drawn.left) PadDraw::changed(client_, my.drawn.left, my.drawn.top, my.drawn.right - my.drawn.left, my.drawn.bottom - my.drawn.top);
    drawFocus(client_, my);
    if (my.noteFor > 0.0) {
        const Text s = PadDraw::string(my.note);
        const int width = PadDraw::textWidth(client_, s) + 16, x = (client_.canvasWidth - width) / 2, y = client_.canvasHeight / 4;
        PadDraw::fill(client_, x, y, width, 23, 0, 200);
        PadDraw::text(client_, s, x + 8, y + 3, 0xFFC83C);
        PadDraw::changed(client_, x, y, width, 23);
    }
    client_.padWheel.draw();
    client_.padKeys.draw();
}

} // namespace rt4
