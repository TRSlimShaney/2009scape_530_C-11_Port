#include "world/Occlusion.h"

#include "client/Client.h"
#include <algorithm>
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

std::vector<Occluder> s_occluders;
std::vector<Shade> s_shades;
int s_camera[3];

const int SIZE = SceneGraph::SIZE;
int s_drawing = 0;
int s_ground[4][SIZE][SIZE];  // s_drawing if a tile's ground is hidden, -s_drawing if not

bool isRoofLeftOut(const Occlusion::Box& box) {
    const int top = std::min(box.minHeight, box.maxHeight);
    for (const Roofs::Group& roof : theClient().roofs.groups) {
        if (roof.maxHeight != Roofs::NONE && top <= roof.maxHeight && box.minX <= roof.maxX && box.maxX >= roof.minX && box.minY <= roof.maxY && box.maxY >= roof.minY) {
            return true;
        }
    }
    return false;
}

// Adds its shade, unless the camera is almost level with it
void addShade(const Occluder& occluder) {
    const Occlusion::Box& box = occluder.box;
    const int min[] = {box.minX, box.minY, box.minHeight}, max[] = {box.maxX, box.maxY, box.maxHeight};
    Shade shade;
    shade.axis = occluder.kind;
    shade.at = min[shade.axis];
    int distance = shade.at - s_camera[shade.axis];
    shade.direction = distance < 0 ? -1 : 1;
    distance *= shade.direction;
    // A floor only hides what is below it.
    if (occluder.kind == Occlusion::FLOOR ? shade.direction < 0 || distance <= 128 : distance <= 32) return;
    Shade::Range* range = shade.ranges;
    for (int axis = 0; axis < 3; axis++) {
        if (axis == shade.axis) continue;
        *range++ = {axis, min[axis], max[axis], divide((min[axis] - s_camera[axis]) << 8, distance), divide((max[axis] - s_camera[axis]) << 8, distance)};
    }
    s_shades.push_back(shade);
}

} // namespace

void Occlusion::clear() {
    s_occluders.clear();
    s_shades.clear();
}

void Occlusion::add(Kind kind, const Box& box) { s_occluders.push_back({kind, box}); }

int Occlusion::count() { return (int)s_occluders.size(); }

void Occlusion::setCamera(int x, int y, int height) {
    s_camera[0] = x;
    s_camera[1] = y;
    s_camera[2] = height;
    s_shades.clear();
    for (const Occluder& occluder : s_occluders) {
        const Box& box = occluder.box;
        if (!isRoofLeftOut(box) && theClient().sceneRenderer.isAnyInView(box.minX / 128, box.maxX / 128, box.minY / 128, box.maxY / 128)) addShade(occluder);
    }
}

void Occlusion::startDrawing() { s_drawing++; }

bool Occlusion::isHidden(int x, int y, int height) {
    const int place[] = {x, y, height};
    for (const Shade& shade : s_shades) {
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
bool areCornersHidden(int level, int x, int y, int height) {
    const Grid<int>& heights = theClient().scene.tileHeights()[level];
    const int west = x * 128 + 1, east = x * 128 + 127, south = y * 128 + 1, north = y * 128 + 127;
    return Occlusion::isHidden(west, south, heights.at(x, y) + height) && Occlusion::isHidden(east, south, heights.at(x + 1, y) + height) &&
           Occlusion::isHidden(east, north, heights.at(x + 1, y + 1) + height) && Occlusion::isHidden(west, north, heights.at(x, y + 1) + height);
}

} // namespace

bool Occlusion::isGroundHidden(int level, int x, int y) {
    int& known = s_ground[level][x][y];
    if (known != s_drawing && known != -s_drawing) known = areCornersHidden(level, x, y, 0) ? s_drawing : -s_drawing;
    return known == s_drawing;
}

bool Occlusion::isHiddenAbove(int level, int x, int y, int height) {
    return isGroundHidden(level, x, y) && areCornersHidden(level, x, y, height);
}

bool Occlusion::isWallHidden(int level, int x, int y, int side) {
    if (!isGroundHidden(level, x, y)) return false;
    const int west = x * 128, south = y * 128, east = west + 128, north = south + 128;
    const int ground = theClient().scene.tileHeights().at(level, x, y) - 1;
    const int middle = ground - 120, top = ground - 230, peak = ground - 238;
    const auto isLineHidden = [&](int fromX, int fromY, int toX, int toY, bool isBottomSeen) {
        const auto isHiddenAt = [&](int height) { return isHidden(fromX, fromY, height) && isHidden(toX, toY, height); };
        return (!isBottomSeen || isHiddenAt(ground)) && (level == 0 || isHiddenAt(middle)) && isHiddenAt(top);
    };
    switch (side) {
        case WEST: return isLineHidden(west, south, west, north, west > s_camera[0]);
        case NORTH: return isLineHidden(west, north, east, north, south < s_camera[1]);
        case EAST: return isLineHidden(east, south, east, north, west < s_camera[0]);
        case SOUTH: return isLineHidden(west, south, east, south, south > s_camera[1]);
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
    if (xMin == xMax && yMin == yMax) return isHiddenAbove(level, xMin, yMin, height);
    for (int x = xMin; x <= xMax; x++) {
        for (int y = yMin; y <= yMax; y++) {
            if (s_ground[level][x][y] == -s_drawing) return false;
        }
    }
    const int west = xMin * 128 + 1, south = yMin * 128 + 2, east = xMax * 128 - 1, north = yMax * 128 - 1;
    const int top = theClient().scene.tileHeights().at(level, xMin, yMin) + height;
    return isHidden(west, south, top) && isHidden(east, south, top) && isHidden(west, north, top) && isHidden(east, north, top);
}

} // namespace rt4
