// See PadTargets.h.
#include "rt4/PadTargets.h"

#include <algorithm>
#include <cmath>
#include <vector>
#include "platform/Gamepad.h"
#include "rt4/Camera.h"
#include "rt4/Cs1ScriptRunner.h"
#include "rt4/GlRenderer.h"
#include "rt4/GroundDecor.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/LinkedList.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/LocalizedText.h"
#include "rt4/MiniMenu.h"
#include "rt4/Model.h"
#include "rt4/Mouse.h"
#include "rt4/Npc.h"
#include "rt4/NpcList.h"
#include "rt4/NpcType.h"
#include "rt4/PadDraw.h"
#include "rt4/PadFocus.h"
#include "rt4/PadSky.h"
#include "rt4/Player.h"
#include "rt4/PlayerList.h"
#include "rt4/Scenery.h"
#include "rt4/SceneGraph.h"
#include "rt4/ScriptRunner.h"
#include "rt4/Tile.h"
#include "rt4/Wall.h"
#include "rt4/WallDecor.h"
#include "rt4/client.h"

namespace rt4 {

namespace {

using platform::Gamepad;

enum Kind { PLAYER, NPC, LOC, ITEM };  // a pick key's bits 29 and 30

struct Target {
    jlong key;
    Kind kind;
    jint x0, y0, x1, y1;  // the tiles it is on, the last not included
    jint xFine, yFine, above;
    bool enemy;
    double cost, edge;  // edge: from the sky cursor
    bool operator<(const Target& other) const { return cost < other.cost; }
};

// In tiles from the player: as far as the sky cursor goes (FURTHEST in PadSky.cpp) while it is away.
int s_range = 0;  // instead, while not 0
int range() { return s_range != 0 ? s_range : PadSky::away() ? 15 : 10; }
const double REACH = 0.9;    // of the sky cursor, from its middle to their edge

std::vector<Target> s_near;  // as of the last frame, the best first
jlong s_key = 0;             // the target's; 0 for none
bool s_chosen = false;       // by the player, with next(): it stays
jint s_chosenX = 0, s_chosenY = 0;  // where the player was then
double s_east = 0.0, s_north = 1.0;
jint s_x = -1, s_y = -1;  // the target's label on the canvas
jint s_left = 0, s_top = 0, s_width = 0, s_height = 0;

bool usingSomething() { return MiniMenu::itemTargetMode == 1 || MiniMenu::isTargeting; }

// A spell says what it can be cast on; an item can be tried on anything.
bool fits(Kind kind) {
    if (!MiniMenu::isTargeting) return true;
    const jint bit = kind == PLAYER ? 0x8 : kind == NPC ? 0x2 : kind == LOC ? 0x4 : 0x1;
    return (MiniMenu::targetMask & bit) != 0;
}

bool hasOption(const jvm::JArray<jvm::Ref<JagString> >& ops, const jvm::Ref<JagString>& which = nullptr) {
    if (ops == nullptr) return false;
    for (jint i = 0; i < ops.length(); i++)
        if (ops[i] != nullptr && (which == nullptr || ops[i]->equalsIgnoreCase(which))) return true;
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

void add(jlong key, Kind kind, jint x0, jint y0, jint x1, jint y1, jint xFine, jint yFine, jint above, bool enemy, double extra) {
    if (!fits(kind)) return;
    const jint px = PlayerList::self->movementQueueX[0], py = PlayerList::self->movementQueueY[0];
    // from the nearest of its tiles
    const jint x = std::max(x0, std::min(px, x1 - 1)), y = std::max(y0, std::min(py, y1 - 1));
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

void addLoc(jlong key, jint x, jint y, jint xFine, jint yFine, jint above, jint x0, jint y0, jint x1, jint y1) {
    if (key == 0 || (((jint)key >> 29) & 3) != LOC) return;
    // scenery is on each of its tiles
    if (((jint)key & 0x7F) != x || ((jint)key >> 7 & 0x7F) != y) return;
    jvm::Ref<LocType> type = LocTypeList::get((jint)jvm::lushr(key, 32) & 2147483647);
    if (type != nullptr && type->multiLocs != nullptr) type = type->getMultiLoc();
    if (type == nullptr) return;
    static const jvm::Ref<JagString> CLOSE = JagString::parse("Close");
    if (!hasOption(type->ops) && !(usingSomething() && type->interactable != 0)) return;
    add(key, LOC, x0, y0, x1, y1, xFine, yFine, above, false, hasOption(type->ops, CLOSE) ? 3.0 : 0.5);
}

void addLocs(jint x, jint y) {
    const jvm::Ref<Tile> tile = SceneGraph::tiles[Player::plane][x][y];
    if (tile == nullptr) return;
    const jint middleX = x * 128 + 64, middleY = y * 128 + 64;
    if (tile->wall != nullptr) addLoc(tile->wall->key, x, y, middleX, middleY, 180, x, y, x + 1, y + 1);
    if (tile->wallDecor != nullptr) addLoc(tile->wallDecor->key, x, y, middleX, middleY, 160, x, y, x + 1, y + 1);
    if (tile->groundDecor != nullptr) addLoc(tile->groundDecor->key, x, y, middleX, middleY, 40, x, y, x + 1, y + 1);
    for (jint i = 0; i < tile->sceneryLen; i++) {
        const jvm::Ref<Scenery> s = tile->scenery[i];
        if (s != nullptr) addLoc(s->key, x, y, (s->xMin + s->xMax + 1) * 64, (s->yMin + s->yMax + 1) * 64, 130, s->xMin, s->yMin, s->xMax + 1, s->yMax + 1);
    }
}

void look() {
    s_near.clear();
    const jint px = PlayerList::self->movementQueueX[0], py = PlayerList::self->movementQueueY[0], most = range();
    const bool fighting = PlayerList::self->hitpointsBarVisibleUntil > client::loop;
    for (jint x = std::max(0, px - most - 4); x <= std::min(103, px + most); x++) {
        for (jint y = std::max(0, py - most - 4); y <= std::min(103, py + most); y++) {
            addLocs(x, y);
            const jvm::Ref<LinkedList> stack = SceneGraph::objStacks[Player::plane][x][y];
            if (stack != nullptr && stack->tail() != nullptr)
                add((jlong)(x | y << 7 | ITEM << 29), ITEM, x, y, x + 1, y + 1, x * 128 + 64, y * 128 + 64, 30, false, 0.0);
        }
    }
    auto entity = [](const jvm::Ref<PathingEntity>& e, jlong key, Kind kind, bool enemy, double extra) {
        const jint size = e->getSize(), x = (e->xFine - size * 64) >> 7, y = (e->yFine - size * 64) >> 7;
        if (x < 0 || y < 0 || x > 103 || y > 103) return;
        add(key | (jlong)((x + (size >> 1)) & 0x7F) | (jlong)((y + (size >> 1)) & 0x7F) << 7, kind, x, y, x + size, y + size, e->xFine, e->yFine, e->getModelHeight() + 40, enemy, extra);
    };
    for (jint i = 0; i < NpcList::size; i++) {
        const jvm::Ref<Npc> npc = NpcList::npcs[NpcList::ids[i]];
        if (npc == nullptr || !npc->isVisible()) continue;
        jvm::Ref<NpcType> type = npc->type;
        if (type->multiNpcs != nullptr) type = type->getMultiNpc();
        if (type == nullptr || !type->interactive || (!hasOption(type->ops) && !usingSomething())) continue;
        const bool enemy = hasOption(type->ops, LocalizedText::ATTACK);
        entity(jvm::Ref<PathingEntity>(npc), (jlong)NpcList::ids[i] << 32 | (jlong)NPC << 29, NPC, enemy, enemy && fighting ? -4.0 : 0.0);
    }
    if (hasOption(Player::options) || usingSomething()) {
        for (jint i = 0; i < PlayerList::size; i++) {
            const jvm::Ref<Player> player = PlayerList::players[PlayerList::ids[i]];
            if (player == nullptr || player == PlayerList::self || !player->isVisible()) continue;
            const bool enemy = hasOption(Player::options, LocalizedText::ATTACK);
            // behind everything else: they stand about where one is busy
            entity(jvm::Ref<PathingEntity>(player), (jlong)PlayerList::ids[i] << 32, PLAYER, enemy, enemy && fighting ? -4.0 : 2.5);
        }
    }
    std::sort(s_near.begin(), s_near.end());
}

// The same one, though it moved: without the tile in its key.
bool same(jlong a, jlong b) {
    if (((jint)a >> 29 & 3) == NPC || ((jint)a >> 29 & 3) == PLAYER) return (a | 0x3FFF) == (b | 0x3FFF);
    return a == b;
}

const Target* find(jlong key) {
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
    const jint x = Camera::originX + PlayerList::self->movementQueueX[0], y = Camera::originY + PlayerList::self->movementQueueY[0];
    if (s_chosen && (!now || std::max(std::abs(x - s_chosenX), std::abs(y - s_chosenY)) > 3)) s_chosen = false;
    // another has to be clearly better, or it would go back and forth between two
    if (!s_chosen && !s_near.empty() && (!now || s_near[0].cost < now->cost - 0.75)) now = &s_near[0];
    s_key = now ? now->key : 0;
    return now;
}

// Lists it as the game does what is under the pointer.
void list(const Target& t) {
    const jint size = MiniMenu::size, picked = MiniMenu::pickResultCount;
    Model::pickResults[0] = t.key;
    MiniMenu::pickResultCount = 1;
    MiniMenu::addEntries(s_top, s_width, s_height, s_left, s_y, s_x);
    MiniMenu::pickResultCount = picked;
    for (jint i = MiniMenu::size - 1; i >= size; i--) {
        const jshort action = MiniMenu::actions[i];
        // the ground under the pointer, which there is none of
        if (action == 60 || action == 36 || action == 11) MiniMenu::remove(i);
    }
    MiniMenu::sort();
}

void outline(const Target& t, bool faint = false) {
    static const jint STEPS = 4;  // to a side, for the ground's slopes
    const jint x0 = t.kind == NPC || t.kind == PLAYER ? t.xFine - (t.x1 - t.x0) * 64 : t.x0 * 128;
    const jint y0 = t.kind == NPC || t.kind == PLAYER ? t.yFine - (t.y1 - t.y0) * 64 : t.y0 * 128;
    const jint w = (t.x1 - t.x0) * 128, h = (t.y1 - t.y0) * 128;
    const jint colour = faint ? 0x907434 : t.enemy ? 0xFF5040 : 0xFFC83C;
    const jint corners[5][2] = {{0, 0}, {w, 0}, {w, h}, {0, h}, {0, 0}};
    jint lastX = 0, lastY = 0;
    bool last = false;
    for (int side = 0; side < 4; side++) {
        for (jint i = 0; i <= STEPS; i++) {
            const jint x = x0 + corners[side][0] + (corners[side + 1][0] - corners[side][0]) * i / STEPS;
            const jint y = y0 + corners[side][1] + (corners[side + 1][1] - corners[side][1]) * i / STEPS;
            jint sx, sy;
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
    static const jvm::Ref<JagString> MORE = JagString::parse("More"), LATER = JagString::parse("queue");
    const bool later = PadQueue::busy();
    const jvm::Ref<JagString> what = MiniMenu::getOp(MiniMenu::size - 1);
    // more than its first option and Examine
    const bool more = MiniMenu::size > 3;
    const jint gap = 5, width = PadDraw::buttonWidth(Gamepad::A) + gap + PadDraw::textWidth(what)
                                + (later ? gap + PadDraw::textWidth(LATER) : 0)
                                + (more ? gap * 3 + PadDraw::buttonWidth(Gamepad::X) + gap + PadDraw::textWidth(MORE) : 0);
    jint x = std::max(s_left + 6, std::min(s_x - width / 2, s_left + s_width - width - 6));
    const jint y = std::max(s_top + 24, std::min(s_y - PadDraw::HEIGHT, s_top + s_height - PadDraw::HEIGHT - 6));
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

bool PadTargets::project(jint xFine, jint yFine, jint above, jint& x, jint& y) {
    const jint zoom = GlRenderer::enabled ? ScriptRunner::viewportZoom : 256;
    ScriptRunner::projectToScreen(s_width >> 1, zoom, yFine, above, s_height >> 1, xFine, zoom);
    x = s_left + ScriptRunner::screenX;
    y = s_top + ScriptRunner::screenY;
    return ScriptRunner::screenX != -1 || ScriptRunner::screenY != -1;
}

void PadTargets::scene(jint left, jint top, jint width, jint height) {
    s_left = left;
    s_top = top;
    s_width = width;
    s_height = height;
    if (Cs1ScriptRunner::isMenuOpen) {  // its options are what they were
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
    const jint size = MiniMenu::size;
    list(*t);
    if (MiniMenu::size == size) {  // nothing to do with it after all
        s_key = 0;
        return;
    }
    outline(*t);
    label();
}

bool PadTargets::any() { return s_key != 0; }

bool PadTargets::where(jint& xFine, jint& yFine) {
    const Target* t = find(s_key);
    if (!t) return false;
    xFine = t->xFine;
    yFine = t->yFine;
    return true;
}

void PadTargets::act() {
    if (!any() || MiniMenu::size < 2) return;
    // what is done is marked where the mouse clicked
    Mouse::clickX = s_x;
    Mouse::clickY = s_y + PadDraw::HEIGHT;
    MiniMenu::doAction(MiniMenu::size - 1);
}

bool PadTargets::describe(int row, PadQueue::Entry& e) {
    const Target* t = find(s_key);
    const jint i = MiniMenu::size - 1 - row;
    if (!t || i < 1 || i >= MiniMenu::size || usingSomething()) return false;
    const jint action = MiniMenu::actions[i] % 2000;  // 2000 more only puts it further down
    if (action >= 1000) return false;
    e.walk = false;
    e.key = t->key;
    e.action = action;
    e.op = MiniMenu::getOp(i);
    e.fight = MiniMenu::ops[i] != nullptr && MiniMenu::ops[i]->equalsIgnoreCase(LocalizedText::ATTACK);
    e.x0 = t->x0;
    e.y0 = t->y0;
    e.x1 = t->x1;
    e.y1 = t->y1;
    e.originX = Camera::originX;
    e.originY = Camera::originY;
    return true;
}

bool PadTargets::perform(const PadQueue::Entry& e) {
    s_range = 40;  // the player may be well away from it by now
    look();
    s_range = 0;
    const Target* t = find(e.key);
    if (!t) return false;
    if (!project(t->xFine, t->yFine, 0, s_x, s_y)) s_x = s_y = -100;
    const jint size = MiniMenu::size;
    list(*t);
    bool done = false;
    for (jint i = MiniMenu::size - 1; i >= 0 && !done; i--) {
        if (MiniMenu::actions[i] % 2000 != e.action || !MiniMenu::getOp(i)->strEquals(e.op)) continue;
        Mouse::clickX = s_x;
        Mouse::clickY = s_y;
        MiniMenu::doAction(i);
        done = true;
    }
    MiniMenu::size = size;
    return done;
}

void PadTargets::markWaiting(const PadQueue::Entry& e, const jvm::Ref<JagString>& number) {
    jint x = (e.x0 + e.x1) * 64, y = (e.y0 + e.y1) * 64;
    if (!e.walk) {
        const Target* t = find(e.key);
        if (!t) return;  // out of reach for now
        outline(*t, true);
        x = t->xFine;
        y = t->yFine;
    }
    jint sx, sy;
    if (!project(x, y, 0, sx, sy) || sx < s_left || sy < s_top || sx > s_left + s_width || sy > s_top + s_height) return;
    PadDraw::fill(sx - 7, sy - 9, 15, PadDraw::HEIGHT + 1, 0, 140);
    PadDraw::text(number, sx - PadDraw::textWidth(number) / 2, sy - 8, 0xFFC83C);
}

void PadTargets::options() {
    if (!any() || MiniMenu::size < 2) return;
    ScriptRunner::interfaceMouseX = Mouse::clickX = s_x;
    ScriptRunner::interfaceMouseY = Mouse::clickY = s_y;
    MiniMenu::clickProcessingState = 0;
    ScriptRunner::layoutMiniMenu();
}

void PadTargets::next(int by) {
    if (s_near.empty()) return;
    int at = 0;
    while (at < (int)s_near.size() && !same(s_near[at].key, s_key)) at++;
    if (at == (int)s_near.size()) at = by > 0 ? -1 : 0;
    s_key = s_near[(at + by + s_near.size()) % s_near.size()].key;
    s_chosen = true;
    s_chosenX = Camera::originX + PlayerList::self->movementQueueX[0];
    s_chosenY = Camera::originY + PlayerList::self->movementQueueY[0];
    if (PadSky::on()) {  // the cursor goes there
        jint x, y;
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
