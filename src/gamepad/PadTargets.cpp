// See PadTargets.h.
#include "gamepad/PadTargets.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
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
#include "gamepad/PadSettings.h"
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
#include "config/ConsoleProfile.h"
#include "ui/NativeLayout.h"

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
    float cost, edge;  // edge: from the sky cursor
    bool operator<(const Target& other) const { return cost < other.cost; }
};

} // namespace

struct PadTargets::Hidden {
    // In tiles from the player: as far as the sky cursor goes (FURTHEST in PadSky.cpp) while it is away.
    int range = 0;  // instead, while not 0
    std::vector<Target> near;  // as of the last frame, the best first
    int64_t key = 0;             // the target's; 0 for none
    bool chosen = false;       // by the player, with next(): it stays
    int chosenX = 0, chosenY = 0;  // where the player was then
    float east = 0.0f, north = 1.0f;
    int x = -1, y = -1;  // the target's label on the canvas
    int left = 0, top = 0, width = 0, height = 0;
    // What can be done with each kind of scenery. All that is about is looked at for each picture, which is more than the
    // list of types keeps on a console: it would read their files again and again.
    enum Use : uint8_t { VARIES = 1, HAS_OPTIONS = 2, CLOSES = 4, TAKES_ITEMS = 8 };
    std::unordered_map<int, uint8_t> uses;
    int usesVersion = -1;
};

namespace {

typedef PadTargets::Hidden Hidden;

int range(Client& client, Hidden& my) { return my.range != 0 ? my.range : client.padSky.away() ? 15 : 10; }
// Of the sky cursor, from its middle to their edge. Without the snap, which brings it over what it reached, its middle
// has to be on them: or it would act on something beside it.
float reach(Client& client) { return client.padSettings.now().snap ? 0.9f : 0.0f; }

bool usingSomething(Client& client) { return client.selection.kind != Selection::NONE; }

// A spell says what it can be cast on; an item can be tried on anything.
bool fits(Client& client, Kind kind) {
    if (client.selection.kind != Selection::COMPONENT) return true;
    return client.selection.isUsableOn(kind == PLAYER ? Selection::PLAYERS : kind == NPC ? Selection::NPCS : kind == LOC ? Selection::LOCS : Selection::GROUND_ITEMS);
}

bool hasOption(ArrayView<const Text> ops, const Text& which = nullptr) {
    for (int i = 0; i < ops.length(); i++)
        if (ops.at(i) != nullptr && (which == nullptr || ops.at(i).equalsIgnoreCase(which))) return true;
    return false;
}

// By how far it is from the sky cursor instead, which has to be about over it.
void addNearCursor(Client& client, Hidden& my, Target t, float extra) {
    const float x = client.padSky.x() / 128.0f, y = client.padSky.y() / 128.0f;
    const bool moving = t.kind == NPC || t.kind == PLAYER;
    const float w = (t.x1 - t.x0) / 2.0f, h = (t.y1 - t.y0) / 2.0f;
    const float middleX = moving ? t.xFine / 128.0f : (t.x0 + t.x1) / 2.0f, middleY = moving ? t.yFine / 128.0f : (t.y0 + t.y1) / 2.0f;
    const float dx = std::max(0.0f, std::fabs(x - middleX) - w), dy = std::max(0.0f, std::fabs(y - middleY) - h);
    t.edge = std::sqrt(dx * dx + dy * dy);
    // of two it is over, the one it is nearer the middle of
    t.cost = t.edge + 0.3f * std::sqrt((x - middleX) * (x - middleX) + (y - middleY) * (y - middleY)) + extra * 0.1f;
    my.near.push_back(t);
}

void add(Client& client, Hidden& my, int64_t key, Kind kind, int x0, int y0, int x1, int y1, int xFine, int yFine, int above, bool enemy, float extra) {
    if (!fits(client, kind)) return;
    const int px = client.players.self->steps[0].x, py = client.players.self->steps[0].y;
    // from the nearest of its tiles
    const int x = std::max(x0, std::min(px, x1 - 1)), y = std::max(y0, std::min(py, y1 - 1));
    if (std::abs(x - px) > range(client, my) || std::abs(y - py) > range(client, my)) return;
    const float middleX = xFine / 128.0f - 0.5f - px, middleY = yFine / 128.0f - 0.5f - py;
    // near by its edge, but in the way of its middle
    const float far = std::sqrt((float)(x - px) * (x - px) + (y - py) * (y - py)), middle = std::sqrt(middleX * middleX + middleY * middleY);
    const float scale = middle > 0.0f ? far / middle : 0.0f;
    float cost = PadTargets::cost(middleX * scale, middleY * scale, my.east, my.north);
    if (far == 0.0f && middle > 0.0f) cost = 0.5f;
    Target t = {key, kind, x0, y0, x1, y1, xFine, yFine, above, enemy, cost + extra, 0.0f};
    if (client.padSky.away()) addNearCursor(client, my, t, extra);
    else my.near.push_back(t);
}

int useOf(const LocType* type) {
    static const Text CLOSE = "Close";
    if (type == nullptr) return 0;
    return (hasOption(type->ops) ? Hidden::HAS_OPTIONS : 0) | (hasOption(type->ops, CLOSE) ? Hidden::CLOSES : 0) | (type->interactable != 0 ? Hidden::TAKES_ITEMS : 0);
}

int useOf(Client& client, Hidden& my, int id) {
    if (my.usesVersion != client.locTypes.version) {
        my.usesVersion = client.locTypes.version;
        my.uses.clear();
    }
    const auto known = my.uses.find(id);
    if (known != my.uses.end() && known->second != Hidden::VARIES) return known->second;
    const Ref<LocType> type = client.locTypes.get(id);
    if (type != nullptr && type->variants) {  // what it is now can change at any time
        my.uses[id] = Hidden::VARIES;
        return useOf(type->getVariant(client).get());
    }
    if (my.uses.size() > 1000) my.uses.clear();
    return my.uses[id] = (uint8_t)useOf(type.get());
}

void addLoc(Client& client, Hidden& my, int64_t key, int x, int y, int xFine, int yFine, int above, int x0, int y0, int x1, int y1) {
    if (key == 0 || (((int)key >> 29) & 3) != LOC) return;
    // scenery is on each of its tiles
    if (((int)key & 0x7F) != x || ((int)key >> 7 & 0x7F) != y) return;
    const int use = useOf(client, my, (int)ushr64(key, 32) & 2147483647);
    if ((use & Hidden::HAS_OPTIONS) == 0 && !(usingSomething(client) && (use & Hidden::TAKES_ITEMS) != 0)) return;
    add(client, my, key, LOC, x0, y0, x1, y1, xFine, yFine, above, false, (use & Hidden::CLOSES) != 0 ? 3.0f : 0.5f);
}

void addLocs(Client& client, Hidden& my, int x, int y) {
    const Owned<Tile>& tile = client.scene.tiles().at(client.user.plane, x, y);
    if (tile == nullptr) return;
    const int middleX = x * 128 + 64, middleY = y * 128 + 64;
    if (tile->wall != nullptr) addLoc(client, my, tile->wall->key, x, y, middleX, middleY, 180, x, y, x + 1, y + 1);
    if (tile->wallDecor() != nullptr) addLoc(client, my, tile->wallDecor()->key, x, y, middleX, middleY, 160, x, y, x + 1, y + 1);
    if (tile->groundDecor() != nullptr) addLoc(client, my, tile->groundDecor()->key, x, y, middleX, middleY, 40, x, y, x + 1, y + 1);
    for (int i = 0; i < tile->sceneryLen; i++) {
        const Ref<Scenery>& s = tile->scenery[i];
        if (s != nullptr) addLoc(client, my, s->key, x, y, (s->xMin + s->xMax + 1) * 64, (s->yMin + s->yMax + 1) * 64, 130, s->xMin, s->yMin, s->xMax + 1, s->yMax + 1);
    }
}

void look(Client& client, Hidden& my) {
    my.near.clear();
    const int px = client.players.self->steps[0].x, py = client.players.self->steps[0].y, most = range(client, my);
    const bool fighting = client.players.self->hitpointsBarVisibleUntil > client.cycle;
    for (int x = std::max(0, px - most - 4); x <= std::min(103, px + most); x++) {
        for (int y = std::max(0, py - most - 4); y <= std::min(103, py + most); y++) {
            addLocs(client, my, x, y);
            if (!client.groundItems.at(client.user.plane, x, y).empty())
                add(client, my, (int64_t)(x | y << 7 | ITEM << 29), ITEM, x, y, x + 1, y + 1, x * 128 + 64, y * 128 + 64, 30, false, 0.0f);
        }
    }
    auto entity = [&my, &client](const Ref<PathingEntity>& e, int64_t key, Kind kind, bool enemy, float extra) {
        const int size = e->getSize(client), x = (e->xFine - size * 64) >> 7, y = (e->yFine - size * 64) >> 7;
        if (x < 0 || y < 0 || x > 103 || y > 103) return;
        add(client, my, key | (int64_t)((x + (size >> 1)) & 0x7F) | (int64_t)((y + (size >> 1)) & 0x7F) << 7, kind, x, y, x + size, y + size, e->xFine, e->yFine, e->getModelHeight() + 40, enemy, extra);
    };
    for (int i = 0; i < client.npcs.size; i++) {
        const Ref<Npc>& npc = client.npcs.npcs.at(client.npcs.ids[i]);
        if (npc == nullptr || !npc->isVisible() || npc->isLeftOut) continue;
        Ref<NpcType> type = npc->type;
        if (type->variants) type = type->getVariant(client);
        if (type == nullptr || !type->interactive || (!hasOption(type->ops) && !usingSomething(client))) continue;
        const bool enemy = hasOption(type->ops, LocalizedText::of(Phrase::ATTACK));
        entity(Ref<PathingEntity>(npc), (int64_t)client.npcs.ids[i] << 32 | (int64_t)NPC << 29, NPC, enemy, enemy && fighting ? -4.0f : 0.0f);
    }
    if (hasOption(client.user.options) || usingSomething(client)) {
        for (int i = 0; i < client.players.size; i++) {
            const Ref<Player>& player = client.players.players.at(client.players.ids[i]);
            if (player == nullptr || player == client.players.self || !player->isVisible() || player->isLeftOut || player->isUnder) continue;
            const bool enemy = hasOption(client.user.options, LocalizedText::of(Phrase::ATTACK));
            // behind everything else: they stand about where one is busy
            entity(Ref<PathingEntity>(player), (int64_t)client.players.ids[i] << 32, PLAYER, enemy, enemy && fighting ? -4.0f : 2.5f);
        }
    }
    std::sort(my.near.begin(), my.near.end());
}

// The same one, though it moved: without the tile in its key.
bool same(int64_t a, int64_t b) {
    if (((int)a >> 29 & 3) == NPC || ((int)a >> 29 & 3) == PLAYER) return (a | 0x3FFF) == (b | 0x3FFF);
    return a == b;
}

const Target* find(Hidden& my, int64_t key) {
    if (key == 0) return nullptr;
    for (const Target& t : my.near)
        if (same(t.key, key)) return &t;
    return nullptr;
}

const Target* choose(Client& client, Hidden& my) {
    const Target* now = find(my, my.key);
    if (client.padSky.away()) {
        // only what it is over; the last one stays a little longer
        const float most = reach(client);
        const Target* best = my.near.empty() ? nullptr : &my.near[0];
        for (const Target& t : my.near)
            if (t.edge <= most && best->edge > most) best = &t;
        if (now && now->edge > most * 1.3f) now = nullptr;
        if (best && best->edge <= most && (!now || best->cost < now->cost - 0.2f)) now = best;
        my.key = now ? now->key : 0;
        return now;
    }
    const int x = client.camera.originX + client.players.self->steps[0].x, y = client.camera.originY + client.players.self->steps[0].y;
    if (my.chosen && (!now || std::max(std::abs(x - my.chosenX), std::abs(y - my.chosenY)) > 3)) my.chosen = false;
    // another has to be clearly better, or it would go back and forth between two
    if (!my.chosen && !my.near.empty() && (!now || my.near[0].cost < now->cost - 0.75f)) now = &my.near[0];
    my.key = now ? now->key : 0;
    return now;
}

// Lists it as the game does what is under the pointer.
void list(Client& client, Hidden& my, const Target& t) {
    const int size = client.miniMenu.size();
    std::vector<int64_t> picked = {t.key};
    picked.swap(client.picks.keys);
    MenuEntries::addScene(client, my.left, my.top, my.width, my.height, my.x, my.y);
    picked.swap(client.picks.keys);
    // not the ground under the pointer, which there is none of
    std::vector<MiniMenu::Entry>& all = client.miniMenu.entries;
    all.erase(std::remove_if(all.begin() + size, all.end(), [](const MiniMenu::Entry& e) {
        return e.action == MenuActions::WALK || e.action == MenuActions::FACE_TILE || e.action == MenuActions::COMPONENT_ON_TILE;
    }), all.end());
    client.miniMenu.sort();
}

void outline(Client& client, const Target& t, bool faint = false) {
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
            const bool seen = client.padTargets.project(x, y, 0, sx, sy);
            if (seen && last && i > 0) {
                PadDraw::line(client, lastX, lastY + 1, sx, sy + 1, 0);
                PadDraw::line(client, lastX, lastY, sx, sy, colour);
                if (!faint) PadDraw::line(client, lastX, lastY - 1, sx, sy - 1, colour);
            }
            last = seen;
            lastX = sx;
            lastY = sy;
        }
    }
}

void label(Client& client, Hidden& my) {
    static const Text MORE = "More", LATER = "queue";
    const bool later = client.padQueue.busy();
    const Text what = client.miniMenu.entries.back().text();
    // more than its first option and Examine
    const bool more = client.miniMenu.size() > 3;
    const int gap = 5, width = PadDraw::buttonWidth(client, Gamepad::A) + gap + PadDraw::textWidth(client, what)
                                + (later ? gap + PadDraw::textWidth(client, LATER) : 0)
                                + (more ? gap * 3 + PadDraw::buttonWidth(client, Gamepad::X) + gap + PadDraw::textWidth(client, MORE) : 0);
    // Not over the points at the top of the small layout, nor behind its minimap while that is there
    const bool isNative = ConsoleProfile::isNative();
    const int right = isNative && NativeLayout::hasMap() ? NativeLayout::rightOfHints() : my.left + my.width, highest = isNative ? std::max(NativeLayout::bottomOfPoints() + 4, NativeLayout::EDGE + 24) : 24;
    int x = std::max(my.left + 6, std::min(my.x - width / 2, right - width - 6));
    const int y = std::max(isNative ? highest : my.top + highest, std::min(my.y - PadDraw::HEIGHT, my.top + my.height - PadDraw::HEIGHT - 6));
    PadDraw::fill(client, x - 4, y - 3, width + 8, PadDraw::HEIGHT + 6, 0, 120);
    x += PadDraw::button(client, Gamepad::A, x, y) + gap;
    PadDraw::text(client, what, x, y, 0xFFFFFF);
    x += PadDraw::textWidth(client, what);
    if (later) {
        PadDraw::text(client, LATER, x + gap, y, 0xFFC83C);
        x += gap + PadDraw::textWidth(client, LATER);
    }
    if (!more) return;
    x += gap * 3;
    x += PadDraw::button(client, Gamepad::X, x, y) + gap;
    PadDraw::text(client, MORE, x, y, 0xC8C8C8);
}

} // namespace

PadTargets::PadTargets(Client& client) : client_(client), hidden(new Hidden()) {}
PadTargets::~PadTargets() = default;

float PadTargets::cost(float east, float north, float facingEast, float facingNorth) {
    const float far = std::sqrt(east * east + north * north), facing = std::sqrt(facingEast * facingEast + facingNorth * facingNorth);
    if (far == 0.0f || facing == 0.0f) return far;
    return far + 1.75f * (1.0f - (east * facingEast + north * facingNorth) / (far * facing));
}

bool PadTargets::project(int xFine, int yFine, int above, int& x, int& y) {
    Hidden& my = *hidden;
    const GameView::Spot spot = client_.gameView.project(xFine, yFine, above);
    x = my.left + spot.x;
    y = my.top + spot.y;
    return spot.isInFront;
}

void PadTargets::scene(int left, int top, int width, int height) {
    Hidden& my = *hidden;
    my.left = left;
    my.top = top;
    my.width = width;
    my.height = height;
    if (client_.miniMenu.isOpen) {  // its options are what they were
        if (const Target* t = find(my, my.key)) outline(client_, *t);
        client_.padQueue.draw(left, top);
        return;
    }
    client_.padQueue.run();
    look(client_, my);
    client_.padQueue.draw(left, top);
    if (client_.padFocus.active()) return;
    const Target* t = choose(client_, my);
    client_.padSky.draw(left, top, width, height, t != nullptr);
    if (!t) return;
    if (!project(t->xFine, t->yFine, t->above, my.x, my.y)) {  // behind the camera
        my.x = left + width / 2;
        my.y = top + height - 40;
    }
    const int size = client_.miniMenu.size();
    list(client_, my, *t);
    if (client_.miniMenu.size() == size) {  // nothing to do with it after all
        my.key = 0;
        return;
    }
    outline(client_, *t);
    label(client_, my);
}

bool PadTargets::any() { Hidden& my = *hidden; return my.key != 0; }

bool PadTargets::where(int& xFine, int& yFine) {
    Hidden& my = *hidden;
    const Target* t = find(my, my.key);
    if (!t) return false;
    xFine = t->xFine;
    yFine = t->yFine;
    return true;
}

void PadTargets::act() {
    Hidden& my = *hidden;
    if (!any() || client_.miniMenu.size() < 2) return;
    // what is done is marked where the mouse clicked
    client_.mouse.clickX = my.x;
    client_.mouse.clickY = my.y + PadDraw::HEIGHT;
    MenuActions::run(client_, client_.miniMenu.entries.back());
}

bool PadTargets::describe(int row, PadQueue::Entry& e) {
    Hidden& my = *hidden;
    const Target* t = find(my, my.key);
    const int i = client_.miniMenu.size() - 1 - row;
    if (!t || i < 1 || i >= client_.miniMenu.size() || usingSomething(client_)) return false;
    const int action = client_.miniMenu.entries[i].action % 2000;  // 2000 more only puts it further down
    if (action >= 1000) return false;
    e.walk = false;
    e.key = t->key;
    e.action = action;
    e.op = client_.miniMenu.entries[i].text();
    e.fight = client_.miniMenu.entries[i].op != nullptr && client_.miniMenu.entries[i].op.equalsIgnoreCase(LocalizedText::of(Phrase::ATTACK));
    e.x0 = t->x0;
    e.y0 = t->y0;
    e.x1 = t->x1;
    e.y1 = t->y1;
    e.originX = client_.camera.originX;
    e.originY = client_.camera.originY;
    return true;
}

bool PadTargets::perform(const PadQueue::Entry& e) {
    Hidden& my = *hidden;
    my.range = 40;  // the player may be well away from it by now
    look(client_, my);
    my.range = 0;
    const Target* t = find(my, e.key);
    if (!t) return false;
    if (!project(t->xFine, t->yFine, 0, my.x, my.y)) my.x = my.y = -100;
    const int size = client_.miniMenu.size();
    list(client_, my, *t);
    bool done = false;
    for (int i = client_.miniMenu.size() - 1; i >= 0 && !done; i--) {
        if (client_.miniMenu.entries[i].action % 2000 != e.action || client_.miniMenu.entries[i].text() != e.op) continue;
        client_.mouse.clickX = my.x;
        client_.mouse.clickY = my.y;
        MenuActions::run(client_, client_.miniMenu.entries[i]);
        done = true;
    }
    client_.miniMenu.truncate(size);
    return done;
}

void PadTargets::markWaiting(const PadQueue::Entry& e, const Text& number) {
    Hidden& my = *hidden;
    int x = (e.x0 + e.x1) * 64, y = (e.y0 + e.y1) * 64;
    if (!e.walk) {
        const Target* t = find(my, e.key);
        if (!t) return;  // out of reach for now
        outline(client_, *t, true);
        x = t->xFine;
        y = t->yFine;
    }
    int sx, sy;
    if (!project(x, y, 0, sx, sy) || sx < my.left || sy < my.top || sx > my.left + my.width || sy > my.top + my.height) return;
    PadDraw::fill(client_, sx - 7, sy - 9, 15, PadDraw::HEIGHT + 1, 0, 140);
    PadDraw::text(client_, number, sx - PadDraw::textWidth(client_, number) / 2, sy - 8, 0xFFC83C);
}

void PadTargets::options() {
    Hidden& my = *hidden;
    if (!any() || client_.miniMenu.size() < 2) return;
    client_.interfaceInput.mouseX = client_.mouse.clickX = my.x;
    client_.interfaceInput.mouseY = client_.mouse.clickY = my.y;
    client_.miniMenu.waiting = MiniMenu::NOTHING;
    client_.miniMenu.open();
}

void PadTargets::next(int by) {
    Hidden& my = *hidden;
    if (my.near.empty()) return;
    int at = 0;
    while (at < (int)my.near.size() && !same(my.near[at].key, my.key)) at++;
    if (at == (int)my.near.size()) at = by > 0 ? -1 : 0;
    my.key = my.near[(at + by + my.near.size()) % my.near.size()].key;
    my.chosen = true;
    my.chosenX = client_.camera.originX + client_.players.self->steps[0].x;
    my.chosenY = client_.camera.originY + client_.players.self->steps[0].y;
    if (client_.padSky.on()) {  // the cursor goes there
        int x, y;
        if (where(x, y)) client_.padSky.moveTo(x, y);
    }
}

void PadTargets::forget() {
    Hidden& my = *hidden;
    my.near.clear();
    my.key = 0;
    my.chosen = false;
}

void PadTargets::facing(float east, float north) {
    Hidden& my = *hidden;
    if (east == 0.0f && north == 0.0f) return;
    my.east = east;
    my.north = north;
}

} // namespace rt4
