#include "world/PathFinder.h"

#include "client/Client.h"
#include <algorithm>

#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "core/Arithmetic.h"
#include "net/ClientProt.h"
#include "ui/Cross.h"
#include "ui/Mouse.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/User.h"

namespace rt4 {


namespace {

typedef CollisionMap::Target Target;
typedef PathFinder::Turn Tile;

const int MAP_SIZE = 104;

struct Direction {
    int x, y;
};
// In this order; it decides between ways that are as long.
const Direction DIRECTIONS[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};

class Search {
public:
    Search(const CollisionMap& map, Tile start, int size) : map_(map), start_(start), size_(size) {
        for (auto& column : visits_)
            for (Visit& visit : column) visit = {NOT_VISITED, 0};
        at(start) = {0, 0};
        queue_.reserve(MAP_SIZE * MAP_SIZE);
        queue_.push_back(start);
    }

    bool findTarget(const Target& target, Tile& end) {
        for (size_t next = 0; next < queue_.size(); next++) {
            const Tile tile = queue_[next];
            if (map_.reaches(tile.x, tile.y, size_, target)) {
                end = tile;
                return true;
            }
            const int steps = at(tile).steps + 1;
            for (int i = 0; i < 8; i++) {
                const Tile to = {tile.x + DIRECTIONS[i].x, tile.y + DIRECTIONS[i].y};
                const int last = size_ == 1 ? MAP_SIZE - 1 : MAP_SIZE - 2;
                if (to.x < 0 || to.y < 0 || (to.x > last && to.x > tile.x) || (to.y > last && to.y > tile.y)) continue;
                if (at(to).steps != NOT_VISITED || !canStep(tile, to, DIRECTIONS[i])) continue;
                at(to) = {steps, i};
                queue_.push_back(to);
            }
        }
        return false;
    }

    // After a search that found nothing: the tile within 10 of the target that is nearest to it, and then
    // the one that takes the fewest steps, less than 100.
    bool findNearest(const Target& target, Tile& end) {
        int nearest = 1000, fewest = 100;
        for (int x = std::max(target.x - 10, 0); x <= std::min(target.x + 10, MAP_SIZE - 1); x++) {
            for (int y = std::max(target.y - 10, 0); y <= std::min(target.y + 10, MAP_SIZE - 1); y++) {
                const int steps = visits_[x][y].steps;
                if (steps >= 100) continue;
                const int awayX = away(x, target.x, target.width), awayY = away(y, target.y, target.length);
                const int distance = awayX * awayX + awayY * awayY;
                if (distance < nearest || (distance == nearest && steps < fewest)) {
                    nearest = distance;
                    fewest = steps;
                    end = {x, y};
                }
            }
        }
        return nearest != 1000 && !isStart(end);
    }

    std::vector<Tile> turnsTo(Tile end) const {
        std::vector<Tile> turns(1, end);
        int direction = at(end).direction;
        while (!isStart(end)) {
            if (at(end).direction != direction) {
                direction = at(end).direction;
                turns.push_back(end);
            }
            end.x -= DIRECTIONS[direction].x;
            end.y -= DIRECTIONS[direction].y;
        }
        return turns;
    }

private:
    enum { NOT_VISITED = 99999999 };
    struct Visit {
        int steps, direction;  // the last step's
    };

    const CollisionMap& map_;
    const Tile start_;
    const int size_;
    Visit visits_[MAP_SIZE][MAP_SIZE];
    std::vector<Tile> queue_;

    Visit& at(Tile tile) { return visits_[tile.x][tile.y]; }
    const Visit& at(Tile tile) const { return visits_[tile.x][tile.y]; }
    bool isStart(Tile tile) const { return tile.x == start_.x && tile.y == start_.y; }

    // A target without a size counts as one step farther to the north and east, as in the original game.
    static int away(int at, int target, int size) { return at < target ? target - at : std::max(at + 1 - size - target, 0); }

    bool isFree(int x, int y, int mask) const { return (map_.flags.at(x, y) & mask) == 0; }

    bool canStep(Tile from, Tile to, Direction direction) const {
        const int dx = direction.x, dy = direction.y, end = size_ - 1;
        if (size_ == 1) {
            const int alongX = dx < 0 ? CollisionMap::FROM_EAST : CollisionMap::FROM_WEST, alongY = dy < 0 ? CollisionMap::FROM_NORTH : CollisionMap::FROM_SOUTH;
            if (dy == 0) return isFree(to.x, to.y, alongX);
            if (dx == 0) return isFree(to.x, to.y, alongY);
            // Not around a corner
            const int corner = dx < 0 ? (dy < 0 ? CollisionMap::SOUTH_WEST_TILE : CollisionMap::NORTH_WEST_TILE) : (dy < 0 ? CollisionMap::SOUTH_EAST_TILE : CollisionMap::NORTH_EAST_TILE);
            return isFree(to.x, to.y, corner) && isFree(to.x, from.y, alongX) && isFree(from.x, to.y, alongY);
        }
        // The corners of their square that are new, and then the tiles between those
        if ((dx < 0 || dy < 0) && !isFree(to.x, to.y, CollisionMap::SOUTH_WEST_TILE)) return false;
        if ((dx < 0 || dy > 0) && !isFree(to.x, to.y + end, CollisionMap::NORTH_WEST_TILE)) return false;
        if ((dx > 0 || dy < 0) && !isFree(to.x + end, to.y, CollisionMap::SOUTH_EAST_TILE)) return false;
        if (dx > 0 || dy > 0) {
            // To the north-west the original game looks at the second tile instead; that differs from size 3 on.
            const int x = dx < 0 ? to.x + 1 : to.x + end;
            if (!isFree(x, to.y + end, CollisionMap::NORTH_EAST_TILE)) return false;
        }
        for (int i = 1; i < end; i++) {
            if (dx != 0 && !isFree(dx < 0 ? to.x : to.x + end, to.y + i, dx < 0 ? CollisionMap::WEST_TILE : CollisionMap::EAST_TILE)) return false;
            if (dy != 0 && !isFree(to.x + i, dy < 0 ? to.y : to.y + end, dy < 0 ? CollisionMap::SOUTH_TILE : CollisionMap::NORTH_TILE)) return false;
        }
        return true;
    }
};

} // namespace

PathFinder::PathFinder(Client& client) : client_(client) {}

bool PathFinder::walk(const Target& target, bool orNear, Reason reason) {
    Player& self = *client_.players.self;
    const Tile start = {self.steps[0].x, self.steps[0].y};
    if (start.x < 0 || start.y < 0 || start.x >= MAP_SIZE || start.y >= MAP_SIZE) return false;
    Search search(*collisionMaps.at(client_.user.plane), start, std::max(self.getSize(client_), 1));
    Tile end;
    const bool found = search.findTarget(target, end);
    endsNearby = false;
    if (!found) {
        if (!orNear || !search.findNearest(target, end)) return false;
        endsNearby = true;
    }
    path = search.turnsTo(end);
    ClientProt::sendMovePacket(client_, reason);
    return true;
}

bool PathFinder::walkTo(int x, int y, Reason reason) { return walk({x, y, 0, 0, 0, -1, 0}, false, reason); }
bool PathFinder::walkToOrNear(int x, int y, Reason reason) { return walk({x, y, 0, 0, 0, -1, 0}, true, reason); }
bool PathFinder::walkNextTo(int x, int y) { return walk({x, y, 1, 1, 0, -1, 0}, false, USE); }

void PathFinder::walkToOrNextTo(int x, int y) {
    if (!walkTo(x, y, USE)) walkNextTo(x, y);
}

bool PathFinder::walkToLoc(int64_t key, int x, int y) {
    const int shape = (int)key >> 14 & 0x1F, angle = (int)key >> 20 & 0x3;
    if (shape == 10 || shape == 11 || shape == 22) {
        const Ref<LocType> type = client_.locTypes.get((int)ushr64(key, 32) & 0x7FFFFFFF);
        const bool turned = (angle & 1) != 0;
        const int closed = type->blocksides;
        const int turnedClosed = angle == 0 ? closed : (closed << angle & 0xF) + (closed >> (4 - angle));
        walk({x, y, turned ? type->length : type->width, turned ? type->width : type->length, turnedClosed, -1, 0}, true, USE);
    } else {
        walk({x, y, 0, 0, 0, shape, angle}, true, USE);
    }
    client_.cross.x = client_.mouse.clickX;
    client_.cross.y = client_.mouse.clickY;
    client_.cross.type = 2;
    client_.cross.milliseconds = 0;
    return true;
}

} // namespace rt4
