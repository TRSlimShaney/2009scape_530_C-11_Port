#include "world/CollisionMap.h"

#include <algorithm>
#include <cstdlib>

#include "core/Arithmetic.h"

namespace rt4 {

CollisionMap::CollisionMap(int width, int length) : flags(newArray2D<int>(width, length)), width_(width), length_(length) { clear(); }

void CollisionMap::clear() {
    for (int x = 0; x < width_; x++) {
        for (int y = 0; y < length_; y++) {
            const bool atEdge = x == 0 || y == 0 || x >= width_ - 5 || y >= length_ - 5;
            flags[x][y] = atEdge ? 0xFFFFFF : UNKNOWN;
        }
    }
}

void CollisionMap::set(int x, int y, int mask, bool present) {
    if (present) flags[x][y] |= mask;
    else flags[x][y] &= ~mask;
}

namespace {

// To the next tile on that side
const int STEP_X[] = {-1, 0, 1, 1, 1, 0, -1, -1};
const int STEP_Y[] = {1, 1, 1, 0, -1, -1, -1, 0};

} // namespace

void CollisionMap::setWall(int x, int y, int shape, int angle, bool stopsProjectiles, bool present) {
    if (shape < 0 || shape > 3 || angle < 0 || angle > 3) return;
    const int each = stopsProjectiles ? 1 | 512 : 1;
    const auto setSide = [&](int side) {
        side &= 7;
        set(x + STEP_X[side], y + STEP_Y[side], flagOf(side + 4) * each, present);  // the same from there
    };
    if (shape == 0) {
        const int side = angle * 2 + WEST;
        set(x, y, flagOf(side) * each, present);
        setSide(side);
    } else if (shape == 2) {
        const int first = angle * 2 + WEST, second = angle * 2 + NORTH;
        set(x, y, (flagOf(first) | flagOf(second)) * each, present);
        setSide(first);
        setSide(second);
    } else {
        const int corner = angle * 2 + NORTH_WEST;
        set(x, y, flagOf(corner) * each, present);
        setSide(corner);
    }
}

void CollisionMap::setScenery(int x, int y, int width, int length, bool stopsProjectiles, bool present) {
    const int mask = stopsProjectiles ? SCENERY | PROJECTILES_SCENERY : SCENERY;
    for (int tileX = std::max(x, 0); tileX < std::min(x + width, width_); tileX++) {
        for (int tileY = std::max(y, 0); tileY < std::min(y + length, length_); tileY++) set(tileX, tileY, mask, present);
    }
}

bool CollisionMap::reaches(int x, int y, int size, const Target& target) const {
    if (x == target.x && y == target.y) return true;
    if (target.shape >= 0 && target.shape <= 9 && reachesWall(x, y, size, target)) return true;
    return target.width != 0 && target.length != 0 && reachesArea(x, y, size, target);
}

bool CollisionMap::reachesWall(int x, int y, int size, const Target& target) const {
    const int endX = x + size - 1, endY = y + size - 1;
    const bool sameColumn = x <= target.x && target.x <= endX, sameRow = y <= target.y && target.y <= endY;
    // The original game forgets the row here.
    if (size > 1 && sameColumn) return true;

    // On which side of the wall's tile they are, and their own tile next to it
    int side, ownX = target.x, ownY = target.y;
    if (sameRow && x == target.x - size) side = WEST, ownX = endX;
    else if (sameRow && x == target.x + 1) side = EAST, ownX = x;
    else if (sameColumn && y == target.y + 1) side = NORTH, ownY = y;
    else if (sameColumn && y == target.y - size) side = SOUTH, ownY = endY;
    else return false;
    const int wall = flagOf(side + 4);
    const auto isSide = [side](int other) { return side == (other & 7); };
    const int turned = target.angle * 2;

    switch (target.shape) {
        case 0:
            if (isSide(turned + WEST)) return true;
            return !isSide(turned + EAST) && isFree(ownX, ownY, BLOCKED | wall);
        case 2:
            return isSide(turned + WEST) || isSide(turned + NORTH) || isFree(ownX, ownY, BLOCKED | wall);
        case 9:
            return isFree(ownX, ownY, size == 1 ? wall : BLOCKED | wall);
        case 6:  // on the inside of a wall
            return (isSide(turned + EAST) || isSide(turned + SOUTH)) && isFree(ownX, ownY, wall);
        case 7:  // on the outside
            return (isSide(turned + WEST) || isSide(turned + NORTH)) && isFree(ownX, ownY, wall);
        case 8:
            return isFree(ownX, ownY, wall);
        default:
            return false;
    }
}

bool CollisionMap::reachesArea(int x, int y, int size, const Target& target) const {
    const int right = x + size, top = y + size;
    const int targetRight = target.x + target.width, targetTop = target.y + target.length;
    // The tiles they have in common in each direction
    const int fromX = std::max(x, target.x), toX = std::min(right, targetRight);
    const int fromY = std::max(y, target.y), toY = std::min(top, targetTop);
    if (fromX < toX && fromY < toY) return true;

    // Someone who sticks out on both sides doesn't count as next to it.
    if (fromX < toX && (x >= target.x || right <= targetRight)) {
        int ownY, wall;
        if (top == target.y && (target.closedSides & 4) == 0) ownY = top - 1, wall = flagOf(NORTH);
        else if (y == targetTop && (target.closedSides & 1) == 0) ownY = y, wall = flagOf(SOUTH);
        else return false;
        for (int tileX = fromX; tileX < toX; tileX++)
            if (isFree(tileX, ownY, wall)) return true;
    } else if (fromY < toY && (y >= target.y || top <= targetTop)) {
        int ownX, wall;
        if (right == target.x && (target.closedSides & 8) == 0) ownX = right - 1, wall = flagOf(EAST);
        else if (x == targetRight && (target.closedSides & 2) == 0) ownX = x, wall = flagOf(WEST);
        else return false;
        for (int tileY = fromY; tileY < toY; tileY++)
            if (isFree(ownX, tileY, wall)) return true;
    }
    return false;
}

bool CollisionMap::isClearLine(int fromX, int fromY, int toX, int toY) const {
    if (fromX == toX && fromY == toY) return true;
    if (toX < 0 || toX >= width_ || toY < 0 || toY >= length_) return false;
    const int distanceX = std::abs(toX - fromX), distanceY = std::abs(toY - fromY);
    const int sideX = toX > fromX ? EAST : WEST, sideY = toY > fromY ? NORTH : SOUTH;
    int x = fromX, y = fromY;
    const auto step = [&](int side) {
        if (!isFree(x, y, BLOCKED | flagOf(side))) return false;
        x += STEP_X[side];
        y += STEP_Y[side];
        return true;
    };
    const bool alongX = distanceX > distanceY;
    const int count = std::max(distanceX, distanceY), perStep = divide(std::min(distanceX, distanceY) * 65536, count);
    int aside = 32768;
    for (int i = 0; i < count; i++) {
        if (!step(alongX ? sideX : sideY)) return false;
        aside += perStep;
        if (aside >= 65536) {
            aside -= 65536;
            if (!step(alongX ? sideY : sideX)) return false;
        }
    }
    return isFree(toX, toY, UNKNOWN | FLOOR | GROUND_DECOR | SCENERY);
}

} // namespace rt4
