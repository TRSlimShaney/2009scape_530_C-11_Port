// See PadTargets.h.
#include "gamepad/PadTargets.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "platform/Gamepad.h"
#include "client/Client.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/NpcType.h"
#include "core/Text.h"
#include "core/LocalizedText.h"
#include "gamepad/PadDraw.h"
#include "gamepad/PadFocus.h"
#include "gamepad/PadSky.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "ui/GameView.h"
#include "ui/InterfaceList.h"
#include "ui/MenuActions.h"
#include "ui/MenuEntries.h"
#include "ui/MiniMenu.h"
#include "ui/Selection.h"
#include "ui/Mouse.h"
#include "ui/InterfaceInput.h"
#include "world/Camera.h"
#include "world/GroundItems.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/Tile.h"
#include "world/User.h"
#include "graphics/ModelPicks.h"

namespace rt4 {

namespace {

using platform::Gamepad;

enum Kind { PLAYER, NPC, LOC, ITEM };  // a pick key's bits 29 and 30

struct Target {
    int64_t key;
    Kind kind;
    int x0, y0, x1, y1;  // the tiles it is on, the last not included
    int xFine, yFine, above;
    bool enemy;
    double cost, edge;  // edge: from the sky cursor
    bool operator<(const Target& other) const { return cost < other.cost; }
};

// In tiles from the player: as far as the sky cursor goes (FURTHEST in PadSky.cpp) while it is away.
int s_range = 0;  // instead, while not 0
int range() { return s_range != 0 ? s_range : PadSky::away() ? 15 : 10; }
const double REACH = 0.9;    // of the sky cursor, from its middle to their edge

std::vector<Target> s_near;  // as of the last frame, the best first
int64_t s_key = 0;             // the target's; 0 for none
bool s_chosen = false;       // by the player, with next(): it stays
int s_chosenX = 0, s_chosenY = 0;  // where the player was then
double s_east = 0.0, s_north = 1.0;
int s_x = -1, s_y = -1;  // the target's label on the canvas
int s_left = 0, s_top = 0, s_width = 0, s_height = 0;

bool usingSomething() { return theClient().selection.kind != Selection::NONE; }

// A spell says what it can be cast on; an item can be tried on anything.
bool fits(Kind kind) {
    if (theClient().selection.kind != Selection::COMPONENT) return true;
    return theClient().selection.isUsableOn(kind == PLAYER ? Selection::PLAYERS : kind == NPC ? Selection::NPCS : kind == LOC ? Selection::LOCS : Selection::GROUND_ITEMS);
}

bool hasOption(ArrayView<const Text> ops, const Text& which = nullptr) {
    for (int i = 0; i < ops.length(); i++)
        if (ops.at(i) != nullptr && (which == nullptr || ops.at(i).equalsIgnoreCase(which))) return true;
    return false;
}

// By how far it is from the sky cursor instead, which has to be about over it.
void addNearCursor(Target t, double extra) {
    const double x = PadSky::x() / 128.0, y = PadSky::y() / 128.0;
    const bool moving = t.kind == NPC || t.kind == PLAYER;
    const double w = (t.x1 - t.x0) / 2.0, h = (t.y1 - t.y0) / 2.0;
    const double middleX = moving ? t.xFine / 128.0 : (t.x0 + t.x1) / 2.0, middleY = moving ? t.yFine / 128.0 : (t.y0 + t.y1) / 2.0;
    const double dx = std::max(0.0, std::fabs(x - middleX) - w), dy = std::max(0.0, std::fabs(y - middleY) - h);
    t.edge = std::sqrt(dx * dx + dy * dy);
    // of two it is over, the one it is nearer the middle of
    t.cost = t.edge + 0.3 * std::sqrt((x - middleX) * (x - middleX) + (y - middleY) * (y - middleY)) + extra * 0.1;
    s_near.push_back(t);
}

void add(int64_t key, Kind kind, int x0, int y0, int x1, int y1, int xFine, int yFine, int above, bool enemy, double extra) {
    if (!fits(kind)) return;
    const int px = theClient().players.self->steps[0].x, py = theClient().players.self->steps[0].y;
    // from the nearest of its tiles
    const int x = std::max(x0, std::min(px, x1 - 1)), y = std::max(y0, std::min(py, y1 - 1));
    if (std::abs(x - px) > range() || std::abs(y - py) > range()) return;
    const double middleX = xFine / 128.0 - 0.5 - px, middleY = yFine / 128.0 - 0.5 - py;
    // near by its edge, but in the way of its middle
    const double far = std::sqrt((double)(x - px) * (x - px) + (y - py) * (y - py)), middle = std::sqrt(middleX * middleX + middleY * middleY);
    const double scale = middle > 0.0 ? far / middle : 0.0;
    double cost = PadTargets::cost(middleX * scale, middleY * scale, s_east, s_north);
    if (far == 0.0 && middle > 0.0) cost = 0.5;
    Target t = {key, kind, x0, y0, x1, y1, xFine, yFine, above, enemy, cost + extra, 0.0};
    if (PadSky::away()) addNearCursor(t, extra);
    else s_near.push_back(t);
}

void addLoc(int64_t key, int x, int y, int xFine, int yFine, int above, int x0, int y0, int x1, int y1) {
    if (key == 0 || (((int)key >> 29) & 3) != LOC) return;
    // scenery is on each of its tiles
    if (((int)key & 0x7F) != x || ((int)key >> 7 & 0x7F) != y) return;
    Ref<LocType> type = theClient().locTypes.get((int)ushr64(key, 32) & 2147483647);
    if (type != nullptr && type->variants) type = type->getVariant();
    if (type == nullptr) return;
    static const Text CLOSE = "Close";
    if (!hasOption(type->ops) && !(usingSomething() && type->interactable != 0)) return;
    add(key, LOC, x0, y0, x1, y1, xFine, yFine, above, false, hasOption(type->ops, CLOSE) ? 3.0 : 0.5);
}

void addLocs(int x, int y) {
    const Owned<Tile>& tile = theClient().scene.tiles().at(theClient().user.plane, x, y);
    if (tile == nullptr) return;
    const int middleX = x * 128 + 64, middleY = y * 128 + 64;
    if (tile->wall != nullptr) addLoc(tile->wall->key, x, y, middleX, middleY, 180, x, y, x + 1, y + 1);
    if (tile->wallDecor != nullptr) addLoc(tile->wallDecor->key, x, y, middleX, middleY, 160, x, y, x + 1, y + 1);
    if (tile->groundDecor != nullptr) addLoc(tile->groundDecor->key, x, y, middleX, middleY, 40, x, y, x + 1, y + 1);
    for (int i = 0; i < tile->sceneryLen; i++) {
        const Ref<Scenery> s = tile->scenery[i];
        if (s != nullptr) addLoc(s->key, x, y, (s->xMin + s->xMax + 1) * 64, (s->yMin + s->yMax + 1) * 64, 130, s->xMin, s->yMin, s->xMax + 1, s->yMax + 1);
    }
}

void look() {
    s_near.clear();
    const int px = theClient().players.self->steps[0].x, py = theClient().players.self->steps[0].y, most = range();
    const bool fighting = theClient().players.self->hitpointsBarVisibleUntil > theClient().cycle;
    for (int x = std::max(0, px - most - 4); x <= std::min(103, px + most); x++) {
        for (int y = std::max(0, py - most - 4); y <= std::min(103, py + most); y++) {
            addLocs(x, y);
            if (!GroundItems::at(theClient().user.plane, x, y).empty())
                add((int64_t)(x | y << 7 | ITEM << 29), ITEM, x, y, x + 1, y + 1, x * 128 + 64, y * 128 + 64, 30, false, 0.0);
        }
    }
    auto entity = [](const Ref<PathingEntity>& e, int64_t key, Kind kind, bool enemy, double extra) {
        const int size = e->getSize(), x = (e->xFine - size * 64) >> 7, y = (e->yFine - size * 64) >> 7;
        if (x < 0 || y < 0 || x > 103 || y > 103) return;
        add(key | (int64_t)((x + (size >> 1)) & 0x7F) | (int64_t)((y + (size >> 1)) & 0x7F) << 7, kind, x, y, x + size, y + size, e->xFine, e->yFine, e->getModelHeight() + 40, enemy, extra);
    };
    for (int i = 0; i < theClient().npcs.size; i++) {
        const Ref<Npc> npc = theClient().npcs.npcs.at(theClient().npcs.ids[i]);
        if (npc == nullptr || !npc->isVisible()) continue;
        Ref<NpcType> type = npc->type;
        if (type->variants) type = type->getVariant();
        if (type == nullptr || !type->interactive || (!hasOption(type->ops) && !usingSomething())) continue;
        const bool enemy = hasOption(type->ops, LocalizedText::of(Phrase::ATTACK));
        entity(Ref<PathingEntity>(npc), (int64_t)theClient().npcs.ids[i] << 32 | (int64_t)NPC << 29, NPC, enemy, enemy && fighting ? -4.0 : 0.0);
    }
    if (hasOption(theClient().user.options) || usingSomething()) {
        for (int i = 0; i < theClient().players.size; i++) {
            const Ref<Player> player = theClient().players.players.at(theClient().players.ids[i]);
            if (player == nullptr || player == theClient().players.self || !player->isVisible()) continue;
            const bool enemy = hasOption(theClient().user.options, LocalizedText::of(Phrase::ATTACK));
            // behind everything else: they stand about where one is busy
            entity(Ref<PathingEntity>(player), (int64_t)theClient().players.ids[i] << 32, PLAYER, enemy, enemy && fighting ? -4.0 : 2.5);
        }
    }
    std::sort(s_near.begin(), s_near.end());
}

// The same one, though it moved: without the tile in its key.
bool same(int64_t a, int64_t b) {
    if (((int)a >> 29 & 3) == NPC || ((int)a >> 29 & 3) == PLAYER) return (a | 0x3FFF) == (b | 0x3FFF);
    return a == b;
}

const Target* find(int64_t key) {
    if (key == 0) return nullptr;
    for (const Target& t : s_near)
        if (same(t.key, key)) return &t;
    return nullptr;
}

const Target* choose() {
    const Target* now = find(s_key);
    if (PadSky::away()) {
        // only what it is over; the last one stays a little longer
        const Target* best = s_near.empty() ? nullptr : &s_near[0];
        for (const Target& t : s_near)
            if (t.edge <= REACH && best->edge > REACH) best = &t;
        if (now && now->edge > REACH * 1.3) now = nullptr;
        if (best && best->edge <= REACH && (!now || best->cost < now->cost - 0.2)) now = best;
        s_key = now ? now->key : 0;
        return now;
    }
    const int x = theClient().camera.originX + theClient().players.self->steps[0].x, y = theClient().camera.originY + theClient().players.self->steps[0].y;
    if (s_chosen && (!now || std::max(std::abs(x - s_chosenX), std::abs(y - s_chosenY)) > 3)) s_chosen = false;
    // another has to be clearly better, or it would go back and forth between two
    if (!s_chosen && !s_near.empty() && (!now || s_near[0].cost < now->cost - 0.75)) now = &s_near[0];
    s_key = now ? now->key : 0;
    return now;
}

// Lists it as the game does what is under the pointer.
void list(const Target& t) {
    const int size = theClient().miniMenu.size();
    std::vector<int64_t> picked = {t.key};
    picked.swap(theClient().picks.keys);
    MenuEntries::addScene(s_left, s_top, s_width, s_height, s_x, s_y);
    picked.swap(theClient().picks.keys);
    // not the ground under the pointer, which there is none of
    std::vector<MiniMenu::Entry>& all = theClient().miniMenu.entries;
    all.erase(std::remove_if(all.begin() + size, all.end(), [](const MiniMenu::Entry& e) {
        return e.action == MenuActions::WALK || e.action == MenuActions::FACE_TILE || e.action == MenuActions::COMPONENT_ON_TILE;
    }), all.end());
    theClient().miniMenu.sort();
}

void outline(const Target& t, bool faint = false) {
    static const int STEPS = 4;  // to a side, for the ground's slopes
    const int x0 = t.kind == NPC || t.kind == PLAYER ? t.xFine - (t.x1 - t.x0) * 64 : t.x0 * 128;
    const int y0 = t.kind == NPC || t.kind == PLAYER ? t.yFine - (t.y1 - t.y0) * 64 : t.y0 * 128;
    const int w = (t.x1 - t.x0) * 128, h = (t.y1 - t.y0) * 128;
    const int colour = faint ? 0x907434 : t.enemy ? 0xFF5040 : 0xFFC83C;
    const int corners[5][2] = {{0, 0}, {w, 0}, {w, h}, {0, h}, {0, 0}};
    int lastX = 0, lastY = 0;
    bool last = false;
    for (int side = 0; side < 4; side++) {
        for (int i = 0; i <= STEPS; i++) {
            const int x = x0 + corners[side][0] + (corners[side + 1][0] - corners[side][0]) * i / STEPS;
            const int y = y0 + corners[side][1] + (corners[side + 1][1] - corners[side][1]) * i / STEPS;
            int sx, sy;
            const bool seen = PadTargets::project(x, y, 0, sx, sy);
            if (seen && last && i > 0) {
                PadDraw::line(lastX, lastY + 1, sx, sy + 1, 0);
                PadDraw::line(lastX, lastY, sx, sy, colour);
                if (!faint) PadDraw::line(lastX, lastY - 1, sx, sy - 1, colour);
            }
            last = seen;
            lastX = sx;
            lastY = sy;
        }
    }
}

void label() {
    static const Text MORE = "More", LATER = "queue";
    const bool later = PadQueue::busy();
    const Text what = theClient().miniMenu.entries.back().text();
    // more than its first option and Examine
    const bool more = theClient().miniMenu.size() > 3;
    const int gap = 5, width = PadDraw::buttonWidth(Gamepad::A) + gap + PadDraw::textWidth(what)
                                + (later ? gap + PadDraw::textWidth(LATER) : 0)
                                + (more ? gap * 3 + PadDraw::buttonWidth(Gamepad::X) + gap + PadDraw::textWidth(MORE) : 0);
    int x = std::max(s_left + 6, std::min(s_x - width / 2, s_left + s_width - width - 6));
    const int y = std::max(s_top + 24, std::min(s_y - PadDraw::HEIGHT, s_top + s_height - PadDraw::HEIGHT - 6));
    PadDraw::fill(x - 4, y - 3, width + 8, PadDraw::HEIGHT + 6, 0, 120);
    x += PadDraw::button(Gamepad::A, x, y) + gap;
    PadDraw::text(what, x, y, 0xFFFFFF);
    x += PadDraw::textWidth(what);
    if (later) {
        PadDraw::text(LATER, x + gap, y, 0xFFC83C);
        x += gap + PadDraw::textWidth(LATER);
    }
    if (!more) return;
    x += gap * 3;
    x += PadDraw::button(Gamepad::X, x, y) + gap;
    PadDraw::text(MORE, x, y, 0xC8C8C8);
}

} // namespace

double PadTargets::cost(double east, double north, double facingEast, double facingNorth) {
    const double far = std::sqrt(east * east + north * north), facing = std::sqrt(facingEast * facingEast + facingNorth * facingNorth);
    if (far == 0.0 || facing == 0.0) return far;
    return far + 1.75 * (1.0 - (east * facingEast + north * facingNorth) / (far * facing));
}

bool PadTargets::project(int xFine, int yFine, int above, int& x, int& y) {
    const GameView::Spot spot = theClient().gameView.project(xFine, yFine, above);
    x = s_left + spot.x;
    y = s_top + spot.y;
    return spot.isInFront;
}

void PadTargets::scene(int left, int top, int width, int height) {
    s_left = left;
    s_top = top;
    s_width = width;
    s_height = height;
    if (theClient().miniMenu.isOpen) {  // its options are what they were
        if (const Target* t = find(s_key)) outline(*t);
        PadQueue::draw(left, top);
        return;
    }
    PadQueue::run();
    look();
    PadQueue::draw(left, top);
    if (PadFocus::active()) return;
    const Target* t = choose();
    PadSky::draw(left, top, width, height, t != nullptr);
    if (!t) return;
    if (!project(t->xFine, t->yFine, t->above, s_x, s_y)) {  // behind the camera
        s_x = left + width / 2;
        s_y = top + height - 40;
    }
    const int size = theClient().miniMenu.size();
    list(*t);
    if (theClient().miniMenu.size() == size) {  // nothing to do with it after all
        s_key = 0;
        return;
    }
    outline(*t);
    label();
}

bool PadTargets::any() { return s_key != 0; }

bool PadTargets::where(int& xFine, int& yFine) {
    const Target* t = find(s_key);
    if (!t) return false;
    xFine = t->xFine;
    yFine = t->yFine;
    return true;
}

void PadTargets::act() {
    if (!any() || theClient().miniMenu.size() < 2) return;
    // what is done is marked where the mouse clicked
    theClient().mouse.clickX = s_x;
    theClient().mouse.clickY = s_y + PadDraw::HEIGHT;
    MenuActions::run(theClient().miniMenu.entries.back());
}

bool PadTargets::describe(int row, PadQueue::Entry& e) {
    const Target* t = find(s_key);
    const int i = theClient().miniMenu.size() - 1 - row;
    if (!t || i < 1 || i >= theClient().miniMenu.size() || usingSomething()) return false;
    const int action = theClient().miniMenu.entries[i].action % 2000;  // 2000 more only puts it further down
    if (action >= 1000) return false;
    e.walk = false;
    e.key = t->key;
    e.action = action;
    e.op = theClient().miniMenu.entries[i].text();
    e.fight = theClient().miniMenu.entries[i].op != nullptr && theClient().miniMenu.entries[i].op.equalsIgnoreCase(LocalizedText::of(Phrase::ATTACK));
    e.x0 = t->x0;
    e.y0 = t->y0;
    e.x1 = t->x1;
    e.y1 = t->y1;
    e.originX = theClient().camera.originX;
    e.originY = theClient().camera.originY;
    return true;
}

bool PadTargets::perform(const PadQueue::Entry& e) {
    s_range = 40;  // the player may be well away from it by now
    look();
    s_range = 0;
    const Target* t = find(e.key);
    if (!t) return false;
    if (!project(t->xFine, t->yFine, 0, s_x, s_y)) s_x = s_y = -100;
    const int size = theClient().miniMenu.size();
    list(*t);
    bool done = false;
    for (int i = theClient().miniMenu.size() - 1; i >= 0 && !done; i--) {
        if (theClient().miniMenu.entries[i].action % 2000 != e.action || theClient().miniMenu.entries[i].text() != e.op) continue;
        theClient().mouse.clickX = s_x;
        theClient().mouse.clickY = s_y;
        MenuActions::run(theClient().miniMenu.entries[i]);
        done = true;
    }
    theClient().miniMenu.truncate(size);
    return done;
}

void PadTargets::markWaiting(const PadQueue::Entry& e, const Text& number) {
    int x = (e.x0 + e.x1) * 64, y = (e.y0 + e.y1) * 64;
    if (!e.walk) {
        const Target* t = find(e.key);
        if (!t) return;  // out of reach for now
        outline(*t, true);
        x = t->xFine;
        y = t->yFine;
    }
    int sx, sy;
    if (!project(x, y, 0, sx, sy) || sx < s_left || sy < s_top || sx > s_left + s_width || sy > s_top + s_height) return;
    PadDraw::fill(sx - 7, sy - 9, 15, PadDraw::HEIGHT + 1, 0, 140);
    PadDraw::text(number, sx - PadDraw::textWidth(number) / 2, sy - 8, 0xFFC83C);
}

void PadTargets::options() {
    if (!any() || theClient().miniMenu.size() < 2) return;
    theClient().interfaceInput.mouseX = theClient().mouse.clickX = s_x;
    theClient().interfaceInput.mouseY = theClient().mouse.clickY = s_y;
    theClient().miniMenu.waiting = MiniMenu::NOTHING;
    theClient().miniMenu.open();
}

void PadTargets::next(int by) {
    if (s_near.empty()) return;
    int at = 0;
    while (at < (int)s_near.size() && !same(s_near[at].key, s_key)) at++;
    if (at == (int)s_near.size()) at = by > 0 ? -1 : 0;
    s_key = s_near[(at + by + s_near.size()) % s_near.size()].key;
    s_chosen = true;
    s_chosenX = theClient().camera.originX + theClient().players.self->steps[0].x;
    s_chosenY = theClient().camera.originY + theClient().players.self->steps[0].y;
    if (PadSky::on()) {  // the cursor goes there
        int x, y;
        if (where(x, y)) PadSky::moveTo(x, y);
    }
}

void PadTargets::forget() {
    s_near.clear();
    s_key = 0;
    s_chosen = false;
}

void PadTargets::facing(double east, double north) {
    if (east == 0.0 && north == 0.0) return;
    s_east = east;
    s_north = north;
}

} // namespace rt4
