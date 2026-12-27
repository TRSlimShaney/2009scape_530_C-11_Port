#include "world/Roofs.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdlib>

#include "config/LocType.h"
#include "config/Preferences.h"
#include "core/Arithmetic.h"
#include "gamepad/PadSky.h"
#include "ui/GameView.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/SceneGraph.h"
#include "world/Tile.h"
#include "world/User.h"

namespace rt4 {


namespace {

const int SIZE = SceneGraph::SIZE;

enum Mode { SHOW_ALL, REMOVE_ALL, REMOVE_NEAR };

Mode modeNow(Client& client) {
    if (client.roofs.neverRemove) return SHOW_ALL;
    return client.scene.allLevelsAreVisible() && client.preferences.removeRoofsSelectively ? REMOVE_NEAR : REMOVE_ALL;
}

// What roofs that are left out now are marked with. With REMOVE_NEAR it is another number every frame,
// so that the marks of the last one don't count.
int8_t currentMark(Client& client) { return modeNow(client) == REMOVE_NEAR ? (int8_t)client.gameView.frame : (int8_t)1; }
int8_t oldMark(Client& client) { return (int8_t)(client.gameView.frame - 4); }

bool isRoofed(Client& client, int level, int x, int y) { return (client.scene.renderFlags.at(level, x, y) & 4) != 0; }

// The parts of a roof's edge, as a form: the shape, and the rotation above it
constexpr int form(int shape, int rotation) { return shape | rotation << 6; }
constexpr int straight(int rotation) { return form(LocType::ROOFEDGE_STRAIGHT, rotation); }
constexpr int corner(int rotation) { return form(LocType::ROOFEDGE_DIAGONALCORNER, rotation); }

// Where a roof can go on from a tile, and the forms its edge can have there
struct Neighbor {
    int dx, dy;
    int edges[3];
};
const Neighbor NEIGHBORS[] = {
    {-1, 0, {straight(0), corner(3), corner(0)}}, {-1, 1, {straight(0), straight(1), corner(0)}}, {0, 1, {straight(1), corner(0), corner(1)}},
    {1, 1, {straight(1), straight(2), corner(1)}}, {1, 0, {straight(2), corner(1), corner(2)}}, {-1, -1, {straight(3), straight(0), corner(3)}},
    {0, -1, {straight(3), corner(2), corner(3)}}, {1, -1, {straight(2), straight(3), corner(2)}},
};

// The side of a tile a wall with that form is on
int sideOf(int form) { return (form & 63) == LocType::ROOFEDGE_STRAIGHT ? WEST << (form >> 6) : NORTH_WEST << (form >> 6); }

// Whether one of the three is on a tile, which is then no longer below the roof
bool hasEdge(const Tile& tile, const int* edges) {
    for (int i = 0; i < 3; i++) {
        if (tile.wall != nullptr && (tile.wall->primaryFlags == sideOf(edges[i]) || tile.wall->secondaryFlags == sideOf(edges[i]))) return true;
        for (int j = 0; j < tile.sceneryLen; j++) {
            const int64_t key = tile.scenery[j]->key;
            const int shape = (int)(key >> 14 & 63);
            if (form(shape == LocType::ROOFEDGE_SQUARECORNER ? LocType::ROOFEDGE_DIAGONALCORNER : shape, (int)(key >> 20 & 3)) == edges[i]) return true;
        }
    }
    return false;
}

// Marks what is above a tile, with all of an object that starts there
void markAbove(Client& client, int level, int x, int y, int8_t mark) {
    if (const Tile* const tile = client.scene.tiles().at(level, x, y).get()) {
        for (int i = 0; i < tile->sceneryLen; i++) {
            const Scenery& scenery = *tile->scenery[i];
            for (int atX = scenery.xMin; atX <= scenery.xMax; atX++) {
                for (int atY = scenery.yMin; atY <= scenery.yMax; atY++) client.roofs.marks.at(level, atX, atY) = mark;
            }
        }
    }
    client.roofs.marks.at(level, x, y) = mark;
}

// Marks the whole roof above a tile. False if there is none, or it was already.
bool leaveOut(Client& client, int fromX, int fromY, Roofs::Group& group) {
    const int level = client.user.plane;
    if (level < 0 || level >= 3) return false;
    const int8_t mark = currentMark(client);
    Grid<int8_t>& below = client.roofs.marks[level];
    if (below.at(fromX, fromY) == mark || !isRoofed(client, level, fromX, fromY)) return false;

    struct Place {
        int x, y;
        const int* edges;  // how the roof can end here
    };
    std::vector<Place> places(1, Place{fromX, fromY, nullptr});
    below.at(fromX, fromY) = mark;
    for (size_t next = 0; next < places.size(); next++) {
        const Place at = places[next];
        const bool isInside = isRoofed(client, level, at.x, at.y);
        bool hasRoof = false;
        for (int above = level + 1; above <= 3; above++) {
            if ((client.scene.renderFlags.at(above, at.x, at.y) & 8) != 0) continue;
            const Tile* const tile = client.scene.tiles().at(above, at.x, at.y).get();
            if (!isInside && tile != nullptr && hasEdge(*tile, at.edges)) continue;
            hasRoof = true;
            markAbove(client, above, at.x, at.y, mark);
        }
        if (hasRoof) {
            group.maxHeight = std::max(group.maxHeight, client.scene.tileHeights().at(level + 1, at.x, at.y));
            // A place that sets a new minimum doesn't count for the maximum: it is so in the original.
            const int x = at.x * 128, y = at.y * 128;
            if (x < group.minX) group.minX = x;
            else group.maxX = std::max(group.maxX, x);
            if (y < group.minY) group.minY = y;
            else group.maxY = std::max(group.maxY, y);
        }
        if (!isInside) continue;
        for (const Neighbor& neighbor : NEIGHBORS) {
            const int x = at.x + neighbor.dx, y = at.y + neighbor.dy;
            if (x < 0 || y < 0 || x >= SIZE || y >= SIZE || below.at(x, y) == mark) continue;
            const bool isDiagonal = neighbor.dx != 0 && neighbor.dy != 0;
            if (isDiagonal && (isRoofed(client, level, at.x, y) || isRoofed(client, level, x, at.y))) continue;
            below.at(x, y) = mark;
            places.push_back({x, y, neighbor.edges});
        }
    }
    if (group.maxHeight != Roofs::NONE) {
        group.maxHeight += 10;
        group.minX -= 50;
        group.maxX += 50;
        group.minY -= 50;
        group.maxY += 50;
    }
    return true;
}

bool leaveOutIfRoofed(Client& client, int x, int y, Roofs::Group& group) {
    if (x < 0 || y < 0 || x >= SIZE || y >= SIZE || !isRoofed(client, client.user.plane, x, y)) return false;
    leaveOut(client, x, y, group);
    return true;
}

// Leaves out the first roof on the line from one tile to another
void leaveOutBetween(Client& client, int x, int y, int toX, int toY, Roofs::Group& group) {
    int deltaX = std::abs(toX - x), deltaY = std::abs(toY - y);
    const bool isSteep = deltaX <= deltaY;
    int& along = isSteep ? y : x;
    int& across = isSteep ? x : y;
    const int alongEnd = isSteep ? toY : toX, acrossEnd = isSteep ? toX : toY;
    if (along == alongEnd) return;
    const int slope = isSteep ? divide(deltaX << 16, deltaY) : divide(deltaY << 16, deltaX);
    const auto step = [](int& at, int end) { at += at < end ? 1 : at > end ? -1 : 0; };
    int part = 32768;
    while (along != alongEnd) {
        step(along, alongEnd);
        if (leaveOutIfRoofed(client, x, y, group)) return;
        part += slope;
        if (part < 65536) continue;
        part -= 65536;
        step(across, acrossEnd);
        if (leaveOutIfRoofed(client, x, y, group)) return;
    }
}

} // namespace

void Roofs::reset() {
    const Mode mode = modeNow(client_);
    groups.clear();
    marks = LevelGrids<int8_t>();
    if (mode == SHOW_ALL) return;
    marks = LevelGrids<int8_t>(4, SIZE, SIZE);
    if (mode == REMOVE_NEAR) {
        marks.fill(oldMark(client_));
        groups.resize(2);
        return;
    }
    groups.resize(512);
    size_t count = 0;
    for (int x = 0; x < SIZE; x++) {
        for (int y = 0; y < SIZE; y++) {
            if (leaveOut(client_, x, y, groups[count]) && ++count == groups.size()) return;
        }
    }
}

void Roofs::update() {
    if (modeNow(client_) != REMOVE_NEAR || marks.empty()) return;
    // Marks come back after 256 frames; the old ones have to be gone by then.
    for (Grid<int8_t>& level : marks) level.fillColumn(client_.gameView.frame % SIZE, oldMark(client_));
    if (client_.user.plane == 3) return;
    for (Group& group : groups) group = {1000000, 0, 1000000, 0, NONE};

    const int cameraX = client_.camera.view.x >> 7, cameraY = client_.camera.view.y >> 7;
    if (client_.camera.mode != Camera::FOLLOW) {
        const int ground = client_.scene.getTileHeight(client_.user.plane, client_.camera.view.x, client_.camera.view.y);
        if (ground - client_.camera.view.height < 800) leaveOutIfRoofed(client_, cameraX, cameraY, groups[1]);
        return;
    }
    const int playerX = client_.padSky.x() >> 7, playerY = client_.padSky.y() >> 7;
    leaveOutIfRoofed(client_, playerX, playerY, groups[0]);
    if (client_.camera.view.pitch < 310) leaveOutBetween(client_, cameraX, cameraY, playerX, playerY, groups[1]);
}

bool Roofs::isLeftOut(int level, int x, int y) { return !marks.empty() && level > client_.user.plane && marks.at(level, x, y) == currentMark(client_); }

} // namespace rt4
