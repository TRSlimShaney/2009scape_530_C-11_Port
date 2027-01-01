#include "world/Occlusion.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

#include "core/Arithmetic.h"
#include "core/Array.h"
#include "world/Roofs.h"
#include "world/SceneGraph.h"
#include "world/SceneRenderer.h"
#include "world/Tile.h"

namespace rt4 {

namespace {

struct Occluder {
    Occlusion::Kind kind;
    Occlusion::Box box;
};

// What an occluder hides from the camera: behind it, a part of the world that widens with the distance
struct Shade {
    int axis;       // the one it is flat along: x, y or height
    int direction;  // away from the camera on that axis: 1 or -1
    int at;
    struct Range {
        int axis;
        int min, max;
        int minSlope, maxSlope;  // in 256ths
    } ranges[2];
};

const int SIZE = SceneGraph::SIZE;

bool isRoofLeftOut(Client& client, const Occlusion::Box& box) {
    const int top = std::min(box.minHeight, box.maxHeight);
    for (const Roofs::Group& roof : client.roofs.groups) {
        if (roof.maxHeight != Roofs::NONE && top <= roof.maxHeight && box.minX <= roof.maxX && box.maxX >= roof.minX && box.minY <= roof.maxY && box.maxY >= roof.minY) {
            return true;
        }
    }
    return false;
}

} // namespace

struct Occlusion::Hidden {
    std::vector<Occluder> occluders;
    std::vector<Shade> shades;
    int camera[3];
    int drawing = 0;  // counts them up to 127, and then from 1 again
    int8_t ground[4][SIZE][SIZE] = {};  // drawing if a tile's ground is hidden, -drawing if not
};

namespace {

typedef Occlusion::Hidden Hidden;

// Adds its shade, unless the camera is almost level with it
void addShade(Hidden& my, const Occluder& occluder) {
    const Occlusion::Box& box = occluder.box;
    const int min[] = {box.minX, box.minY, box.minHeight}, max[] = {box.maxX, box.maxY, box.maxHeight};
    Shade shade;
    shade.axis = occluder.kind;
    shade.at = min[shade.axis];
    int distance = shade.at - my.camera[shade.axis];
    shade.direction = distance < 0 ? -1 : 1;
    distance *= shade.direction;
    // A floor only hides what is below it.
    if (occluder.kind == Occlusion::FLOOR ? shade.direction < 0 || distance <= 128 : distance <= 32) return;
    Shade::Range* range = shade.ranges;
    for (int axis = 0; axis < 3; axis++) {
        if (axis == shade.axis) continue;
        *range++ = {axis, min[axis], max[axis], divide((min[axis] - my.camera[axis]) << 8, distance), divide((max[axis] - my.camera[axis]) << 8, distance)};
    }
    my.shades.push_back(shade);
}

} // namespace

Occlusion::Occlusion(Client& client) : client_(client), hidden(new Hidden()) {}
Occlusion::~Occlusion() = default;

void Occlusion::clear() {
    Hidden& my = *hidden;
    my.occluders.clear();
    my.shades.clear();
}

void Occlusion::add(Kind kind, const Box& box) { Hidden& my = *hidden; my.occluders.push_back({kind, box}); }

int Occlusion::count() { Hidden& my = *hidden; return (int)my.occluders.size(); }

void Occlusion::setCamera(int x, int y, int height) {
    Hidden& my = *hidden;
    my.camera[0] = x;
    my.camera[1] = y;
    my.camera[2] = height;
    my.shades.clear();
    for (const Occluder& occluder : my.occluders) {
        const Box& box = occluder.box;
        if (!isRoofLeftOut(client_, box) && client_.sceneRenderer.isAnyInView(box.minX / 128, box.maxX / 128, box.minY / 128, box.maxY / 128)) addShade(my, occluder);
    }
}

void Occlusion::startDrawing() {
    Hidden& my = *hidden;
    if (++my.drawing <= 127) return;
    my.drawing = 1;
    std::memset(my.ground, 0, sizeof my.ground);
}

bool Occlusion::isHidden(int x, int y, int height) {
    Hidden& my = *hidden;
    const int place[] = {x, y, height};
    for (const Shade& shade : my.shades) {
        const int behind = (place[shade.axis] - shade.at) * shade.direction;
        if (behind <= 0) continue;
        const Shade::Range &a = shade.ranges[0], &b = shade.ranges[1];
        const int atA = place[a.axis], atB = place[b.axis];
        if (atA >= a.min + ((a.minSlope * behind) >> 8) && atA <= a.max + ((a.maxSlope * behind) >> 8) &&
            atB >= b.min + ((b.minSlope * behind) >> 8) && atB <= b.max + ((b.maxSlope * behind) >> 8)) return true;
    }
    return false;
}

namespace {

// The four corners of a tile, at a height from the ground
bool areCornersHidden(Client& client, int level, int x, int y, int height) {
    const Grid<int>& heights = client.scene.tileHeights()[level];
    const int west = x * 128 + 1, east = x * 128 + 127, south = y * 128 + 1, north = y * 128 + 127;
    return client.occlusion.isHidden(west, south, heights.at(x, y) + height) && client.occlusion.isHidden(east, south, heights.at(x + 1, y) + height) &&
           client.occlusion.isHidden(east, north, heights.at(x + 1, y + 1) + height) && client.occlusion.isHidden(west, north, heights.at(x, y + 1) + height);
}

} // namespace

bool Occlusion::isGroundHidden(int level, int x, int y) {
    Hidden& my = *hidden;
    int8_t& known = my.ground[level][x][y];
    if (known != my.drawing && known != -my.drawing) known = (int8_t)(areCornersHidden(client_, level, x, y, 0) ? my.drawing : -my.drawing);
    return known == my.drawing;
}

bool Occlusion::isHiddenAbove(int level, int x, int y, int height) {
    return isGroundHidden(level, x, y) && areCornersHidden(client_, level, x, y, height);
}

bool Occlusion::isWallHidden(int level, int x, int y, int side) {
    Hidden& my = *hidden;
    if (!isGroundHidden(level, x, y)) return false;
    const int west = x * 128, south = y * 128, east = west + 128, north = south + 128;
    const int ground = client_.scene.tileHeights().at(level, x, y) - 1;
    const int middle = ground - 120, top = ground - 230, peak = ground - 238;
    const auto isLineHidden = [&](int fromX, int fromY, int toX, int toY, bool isBottomSeen) {
        const auto isHiddenAt = [&](int height) { return isHidden(fromX, fromY, height) && isHidden(toX, toY, height); };
        return (!isBottomSeen || isHiddenAt(ground)) && (level == 0 || isHiddenAt(middle)) && isHiddenAt(top);
    };
    switch (side) {
        case WEST: return isLineHidden(west, south, west, north, west > my.camera[0]);
        case NORTH: return isLineHidden(west, north, east, north, south < my.camera[1]);
        case EAST: return isLineHidden(east, south, east, north, west < my.camera[0]);
        case SOUTH: return isLineHidden(west, south, east, south, south > my.camera[1]);
        default: break;
    }
    if (!isHidden(west + 64, south + 64, peak)) return false;
    switch (side) {
        case NORTH_WEST: return isHidden(west, north, top);
        case NORTH_EAST: return isHidden(east, north, top);
        case SOUTH_EAST: return isHidden(east, south, top);
        case SOUTH_WEST: return isHidden(west, south, top);
        default: return true;
    }
}

bool Occlusion::isAreaHidden(int level, int xMin, int xMax, int yMin, int yMax, int height) {
    Hidden& my = *hidden;
    if (xMin == xMax && yMin == yMax) return isHiddenAbove(level, xMin, yMin, height);
    for (int x = xMin; x <= xMax; x++) {
        for (int y = yMin; y <= yMax; y++) {
            if (my.ground[level][x][y] == -my.drawing) return false;
        }
    }
    const int west = xMin * 128 + 1, south = yMin * 128 + 2, east = xMax * 128 - 1, north = yMax * 128 - 1;
    const int top = client_.scene.tileHeights().at(level, xMin, yMin) + height;
    return isHidden(west, south, top) && isHidden(east, south, top) && isHidden(west, north, top) && isHidden(east, north, top);
}

} // namespace rt4
