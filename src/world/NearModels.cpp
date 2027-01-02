#include "world/NearModels.h"

#include <algorithm>

#include "cache/MediaFiles.h"
#include "client/Client.h"
#include "client/MemoryMeter.h"
#include "config/ConsoleProfile.h"
#include "core/MonotonicClock.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "graphics/SoftwareModel.h"
#include "world/Camera.h"
#include "world/LeaningModel.h"
#include "world/LocModels.h"
#include "world/MapLocs.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/Tile.h"

namespace rt4 {

namespace {

const int SIZE = SceneGraph::SIZE;

struct WithoutModel : Entity {
    explicit WithoutModel(int minY) : minY(minY) {}
    const int minY;

    virtual void updateModel(Client&, int, int, int, int, int) override {}
    virtual void render(Client&, int, int, int, int, int, int, int, int, int64_t, int) override {}
    virtual int getMinY() override { return minY; }
    virtual bool isWithoutModel() const override { return true; }
};

bool isMissing(const Ref<Entity>& entity) { return entity != nullptr && entity->isWithoutModel(); }

// A model of an object, and where it is kept
struct Place {
    Ref<Entity>* entity;
    int64_t key;
    int layer;
    bool isSecond;
    int xMin, yMin, xMax, yMax;
};

// Those on a tile
template <typename Use>
void forEachPlace(Tile& tile, Use use) {
    const int x = tile.x, y = tile.y;
    if (Wall* const wall = tile.wall.get()) {
        use(Place{&wall->primary, wall->key, MapLocs::WALL, false, x, y, x, y});
        use(Place{&wall->secondary, wall->key, MapLocs::WALL, true, x, y, x, y});
    }
    if (WallDecor* const decor = tile.wallDecor()) {
        use(Place{&decor->primary, decor->key, MapLocs::WALL_DECOR, false, x, y, x, y});
        use(Place{&decor->secondary, decor->key, MapLocs::WALL_DECOR, true, x, y, x, y});
    }
    if (GroundDecor* const decor = tile.groundDecor()) use(Place{&decor->entity, decor->key, MapLocs::GROUND_DECOR, false, x, y, x, y});
    for (int i = 0; i < tile.sceneryLen; i++) {
        Scenery& it = *tile.scenery[i];
        if (it.isLoc()) use(Place{&it.entity, it.key, MapLocs::SCENERY, false, it.xMin, it.yMin, it.xMax, it.yMax});
    }
}

int64_t withoutPlace(int64_t key) { return key & ~INT64_C(0x3FFF); }  // wherever it is on the map

} // namespace

NearModels::NearModels(Client& client) : client_(client), isWanted(ConsoleProfile::isOn()) {}
NearModels::~NearModels() = default;

void NearModels::clear() {
    isOn_ = isWanted;
    made = dropped = 0;
    std::fill(&isThere_[0][0], &isThere_[0][0] + BLOCKS * BLOCKS, false);
    missing_.clear();
    changed_.clear();
    waitingOf_ = {-1, -1};
    waiting_.clear();
    client_.locModels.clearDecorations(kept_.empty());
    if (kept_.empty()) pool_.clear();
    else pool_.forgetUnused();
    originX_ = client_.camera.originX;
    originY_ = client_.camera.originY;
    isPutTogether_ = client_.scene.dynamicMapRegion;
}

void NearModels::keepForNextMap() {
    const int NEAR = 5;  // blocks around the player's
    kept_.clear();
    const int acrossX = client_.camera.originX - originX_, acrossY = client_.camera.originY - originY_;  // tiles, from there to here
    if (!isOn_ || client_.gl.enabled || !ConsoleProfile::isSd() || client_.players.self == nullptr || client_.scene.isBehindLogin) return;
    // At the same place it is loaded because something about it is different.
    if (isPutTogether_ || client_.scene.dynamicMapRegion || !client_.scene.allLevelsAreVisible() || (acrossX == 0 && acrossY == 0)) return;
    const int playerX = client_.players.self->steps[0].x / BLOCK, playerY = client_.players.self->steps[0].y / BLOCK;
    // At the edge of a map there is nothing beyond it that could have shared its light.
    const auto isInside = [](int block) { return block > 0 && block < BLOCKS - 1; };
    for (int blockX = std::max(playerX - NEAR, 1); blockX <= std::min(playerX + NEAR, BLOCKS - 2); blockX++) {
        for (int blockY = std::max(playerY - NEAR, 1); blockY <= std::min(playerY + NEAR, BLOCKS - 2); blockY++) {
            const int oldX = blockX + acrossX / BLOCK, oldY = blockY + acrossY / BLOCK;
            if (!isInside(oldX) || !isInside(oldY) || !isThere_[oldX][oldY]) continue;
            std::vector<Kept>& all = kept_[std::make_pair(blockX, blockY)];
            for (int level = 0; level < 4; level++) {
                for (int x = oldX * BLOCK; x < (oldX + 1) * BLOCK; x++) {
                    for (int y = oldY * BLOCK; y < (oldY + 1) * BLOCK; y++) {
                        Tile* const tile = client_.scene.tileOfGround(level, x, y);
                        if (tile == nullptr) continue;
                        const int changed = client_.scene.isBridge(x, y) ? level - 1 : level;
                        forEachPlace(*tile, [&](const Place& place) {
                            if (place.xMin != x || place.yMin != y || *place.entity == nullptr || changed_.count({changed, place.layer, x, y}) != 0) return;
                            all.push_back({level, x - acrossX, y - acrossY, place.layer, withoutPlace(place.key), place.isSecond, *place.entity});
                        });
                    }
                }
            }
        }
    }
}

// Each block that is all there; the others are made as always.
void NearModels::putBack() {
    for (auto& block : kept_) {
        std::vector<std::pair<Ref<Entity>*, const Kept*>> found;
        bool isWhole = true;
        std::vector<Kept>& all = block.second;
        size_t next = 0;  // they come in nearly the same order
        for (int level = 0; level < 4 && isWhole; level++) {
            for (int x = block.first.first * BLOCK; x < (block.first.first + 1) * BLOCK; x++) {
                for (int y = block.first.second * BLOCK; y < (block.first.second + 1) * BLOCK; y++) {
                    Tile* const tile = client_.scene.tileOfGround(level, x, y);
                    if (tile == nullptr) continue;
                    forEachPlace(*tile, [&](const Place& place) {
                        if (place.xMin != x || place.yMin != y || !isMissing(*place.entity)) return;
                        const auto isIt = [&](const Kept& kept) {
                            return kept.level == level && kept.x == x && kept.y == y && kept.layer == place.layer && kept.isSecond == place.isSecond && kept.key == withoutPlace(place.key) && !isMissing(kept.entity);
                        };
                        auto kept = std::find_if(all.begin() + (ptrdiff_t)next, all.end(), isIt);
                        if (kept == all.end()) kept = std::find_if(all.begin(), all.end(), isIt);
                        if (kept == all.end()) {
                            isWhole = false;
                            return;
                        }
                        next = (size_t)(kept - all.begin()) + 1;
                        found.push_back({place.entity, &*kept});
                    });
                }
            }
        }
        if (!isWhole) continue;
        isThere_[block.first.first][block.first.second] = true;
        for (const auto& one : found) *one.first = one.second->entity;
    }
    KeptBlocks().swap(kept_);
    pool_.forgetUnused();
}

Ref<Entity> NearModels::withoutModel(const Ref<Entity>& entity) {
    if (dynamic_cast<const Mesh*>(entity.get()) == nullptr && dynamic_cast<const LeaningModel*>(entity.get()) == nullptr) return entity;  // none, or one that changes
    return withoutModel(entity->getMinY());
}

Ref<Entity> NearModels::withoutModel(int minY) {
    Ref<Entity>& missing = missing_[minY];
    if (missing == nullptr) missing = makeRef<WithoutModel>(minY);
    return missing;
}

void NearModels::setChanged(int level, int layer, int x, int y) {
    if (isOn_) changed_.insert({level, layer, x, y});
}

void NearModels::drop(int blockX, int blockY) {
    isThere_[blockX][blockY] = false;
    dropped++;
    for (int level = 0; level < 4; level++) {
        for (int x = blockX * BLOCK; x < (blockX + 1) * BLOCK; x++) {
            for (int y = blockY * BLOCK; y < (blockY + 1) * BLOCK; y++) {
                Tile* const tile = client_.scene.tileOfGround(level, x, y);
                if (tile == nullptr) continue;
                const int kept = client_.scene.isBridge(x, y) ? level - 1 : level;
                forEachPlace(*tile, [&](const Place& place) {
                    if (place.xMin != x || place.yMin != y || changed_.count({kept, place.layer, x, y}) != 0) return;
                    *place.entity = withoutModel(*place.entity);
                });
            }
        }
    }
    client_.locModels.clearDecorations(false);
}

// The light on a model depends on those it touches. So they are made, too, and what was there is put back afterwards.
void NearModels::make(const std::vector<std::pair<int, int>>& blocks) {
    struct Made {
        bool isNeeded;
        Ref<Entity> before;
    };
    std::map<Ref<Entity>*, Made> made;
    std::set<std::vector<int>> tiles;  // in the order in which the light is spread
    // What each block is made of comes from the disk in one piece, with what is around it.
    PlaceFiles& places = client_.mediaFiles.places;
    std::vector<std::pair<int64_t, bool>> ofPlace;
    const auto end = [&] {
        if (places.isActive() && (places.isRead() || places.isNew())) for (const auto& one : ofPlace) MapLocs::keepSources(client_, one.first, one.second);
        ofPlace.clear();
        places.end();
    };
    // The two passes below use the same pack: for a single block it is only read once.
    int packOf = -1;
    const auto begin = [&](int block) {
        if (block == packOf) return;
        end();
        packOf = block;
        const int x = blocks[(size_t)block].first * BLOCK, y = blocks[(size_t)block].second * BLOCK;
        if (!client_.scene.dynamicMapRegion) places.begin(PlaceFiles::OBJECTS, client_.camera.originX + x, client_.camera.originY + y);
    };
    const auto put = [&](const Place& place, int level, bool isNeeded) {
        if (*place.entity == nullptr || made.count(place.entity) != 0) return false;
        if (!isNeeded && !MapLocs::sharesLight(client_, place.key)) return false;
        const Ref<Entity> model = MapLocs::makeModel(client_, place.key, level, place.isSecond);
        if (places.isActive()) ofPlace.push_back({place.key, place.isSecond});
        if (model == nullptr) return false;
        if (!isNeeded && !model->canMerge()) return false;
        made[place.entity] = {isNeeded, *place.entity};
        *place.entity = model;
        tiles.insert({level, place.xMin, place.yMin});
        return model->canMerge();
    };
    const auto putNeighbor = [&](Tile& tile, int level) {
        const int kept = client_.scene.isBridge(tile.x, tile.y) ? level - 1 : level;
        forEachPlace(tile, [&](const Place& place) {
            const bool hasModel = isMissing(*place.entity) || dynamic_cast<const Model*>(place.entity->get()) != nullptr;
            if (hasModel && place.layer != MapLocs::WALL_DECOR && changed_.count({kept, place.layer, place.xMin, place.yMin}) == 0) put(place, level, false);
        });
    };

    // First all that are needed, then what they touch
    struct Merging {
        int block, level;
        Place place;
    };
    std::vector<Merging> merging;
    for (int number = 0; number < (int)blocks.size(); number++) {
        const std::pair<int, int>& block = blocks[(size_t)number];
        begin(number);
        isThere_[block.first][block.second] = true;
        this->made++;
        for (int level = 0; level < 4; level++) {
            for (int x = block.first * BLOCK; x < (block.first + 1) * BLOCK; x++) {
                for (int y = block.second * BLOCK; y < (block.second + 1) * BLOCK; y++) {
                    Tile* const tile = client_.scene.tileOfGround(level, x, y);
                    if (tile == nullptr) continue;
                    forEachPlace(*tile, [&](const Place& place) {
                        if (place.xMin == x && place.yMin == y && isMissing(*place.entity) && put(place, level, true)) merging.push_back({number, level, place});
                    });
                }
            }
        }
    }
    for (const Merging& one : merging) {
        begin(one.block);
        const Place& place = one.place;
        for (int level = std::max(one.level - 1, 0); level <= std::min(one.level + 1, 3); level++) {
            for (int x = std::max(place.xMin - 1, 0); x <= std::min(place.xMax + 1, SIZE - 1); x++) {
                for (int y = std::max(place.yMin - 1, 0); y <= std::min(place.yMax + 1, SIZE - 1); y++) {
                    if (Tile* const tile = client_.scene.tileOfGround(level, x, y)) putNeighbor(*tile, level);
                }
            }
        }
    }

    end();

    const auto finish = [&](Ref<Entity>& entity) {
        const auto found = made.find(&entity);
        entity = found == made.end() || found->second.isNeeded ? entity->createModel(client_) : found->second.before;
    };
    for (const std::vector<int>& tile : tiles) client_.scene.mergeNormals(tile[0], tile[1], tile[2], true, finish);
    for (auto& one : made) {
        if (!one.second.isNeeded) *one.first = one.second.before;
    }

    client_.locModels.clearStill();  // so that no model is still to be changed
    client_.locModels.clearDecorations(false);
    if (client_.gl.enabled) {
        // Without HD's lighting, copies of a model share their colours, and the one that is drawn first decides what light is
        // in them. At least those of an earlier time shouldn't.
        client_.locModels.clearSources();
        return;
    }
    hasSources_ = true;
    SoftwareModel::Packing packing;
    for (auto& one : made) {
        if (!one.second.isNeeded) continue;
        if (SoftwareModel* const model = dynamic_cast<SoftwareModel*>(one.first->get())) model->pack(packing);
    }
    packing.vertices.clear();
    packing.colors.clear();
    for (auto& one : made) {
        if (!one.second.isNeeded) continue;
        if (SoftwareModel* const model = dynamic_cast<SoftwareModel*>(one.first->get())) *one.first = pool_.share(Ref<SoftwareModel>(model));
    }
}

bool NearModels::prepareNext(const std::pair<int, int>& block) {
    const int MOST = 4;  // ms in a frame
    if (client_.gl.enabled || client_.scene.dynamicMapRegion) return true;
    PlaceFiles& places = client_.mediaFiles.places;
    if (block != waitingOf_) {
        waitingOf_ = block;
        waiting_.clear();
        // With the tiles around it, whose models may share its light
        for (int level = 0; level < 4; level++) {
            for (int x = std::max(block.first * BLOCK - 1, 0); x <= std::min((block.first + 1) * BLOCK, SIZE - 1); x++) {
                for (int y = std::max(block.second * BLOCK - 1, 0); y <= std::min((block.second + 1) * BLOCK, SIZE - 1); y++) {
                    Tile* const tile = client_.scene.tileOfGround(level, x, y);
                    if (tile == nullptr) continue;
                    const bool isInside = x / BLOCK == block.first && y / BLOCK == block.second;
                    forEachPlace(*tile, [&](const Place& place) {
                        if (*place.entity == nullptr || (isInside ? !isMissing(*place.entity) : !MapLocs::sharesLight(client_, place.key))) return;
                        waiting_.push_back({withoutPlace(place.key), place.isSecond});
                    });
                }
            }
        }
        std::sort(waiting_.begin(), waiting_.end());
        waiting_.erase(std::unique(waiting_.begin(), waiting_.end(), [](const Waiting& a, const Waiting& b) { return !(a < b) && !(b < a); }), waiting_.end());
        places.begin(PlaceFiles::OBJECTS, client_.camera.originX + block.first * BLOCK, client_.camera.originY + block.second * BLOCK);
        if (places.isActive() && places.isNew()) waiting_.clear();  // make puts together what it will have
        places.pause();
    }
    if (waiting_.empty()) return true;
    if (!places.resume()) places.begin(PlaceFiles::OBJECTS, client_.camera.originX + block.first * BLOCK, client_.camera.originY + block.second * BLOCK);
    const int64_t start = MonotonicClock::currentTimeMillis();
    while (!waiting_.empty() && MonotonicClock::currentTimeMillis() - start < MOST) {
        MapLocs::prepareModel(client_, waiting_.back().key, waiting_.back().isSecond);
        waiting_.pop_back();
    }
    hasSources_ = true;
    places.pause();
    if (waiting_.empty()) places.end();
    return false;
}

void NearModels::prepare(int fromX, int toX, int fromY, int toY) {
    if (!isOn_ || client_.scene.isUnderwater()) return;
    if (!kept_.empty()) putBack();
    const auto distance = [](int block, int from, int to) { return std::max(std::max(from - (block * BLOCK + BLOCK - 1), block * BLOCK - (to - 1)), 0); };
    std::vector<std::pair<int, int>> blocks;
    std::pair<int, int> next;
    const bool isSd = !client_.gl.enabled, isFull = client_.memoryMeter.isAlmostFull();
    // With much room also what it can come to by circling around the player, which it does quickly
    const int ahead = !isSd || isFull ? +AHEAD : client_.memoryMeter.hasRoomToKeep(0) ? +WITH_MUCH_ROOM : +FAR_AHEAD;
    int nearest = ahead + 1;
    const int droppedBefore = dropped, behind = isSd ? +FAR_BEHIND : +BEHIND;
    int farthest = BEHIND;
    std::pair<int, int> last = {-1, -1};
    for (int x = 0; x < BLOCKS; x++) {
        for (int y = 0; y < BLOCKS; y++) {
            const int away = std::max(distance(x, fromX, toX), distance(y, fromY, toY));
            if (isThere_[x][y]) {
                if (away > behind) {
                    drop(x, y);
                } else if (away > farthest) {
                    farthest = away;
                    last = {x, y};
                }
            } else if (away == 0) {
                blocks.push_back({x, y});
            } else if (away < nearest || (away == nearest && std::make_pair(x, y) == waitingOf_)) {
                nearest = away;
                next = {x, y};
            }
        }
    }
    if (isSd && isFull && last.first >= 0 && dropped == droppedBefore) drop(last.first, last.second);
    if (dropped != droppedBefore) pool_.forgetUnused();
    if (blocks.empty() && nearest <= ahead) {  // only one in a frame
        if (!prepareNext(next)) return;
        blocks.push_back(next);
    }
    waitingOf_ = {-1, -1};
    waiting_.clear();
    if (!blocks.empty()) {
        // After a map was loaded there are many at once, and what all of them are made from would be a lot of memory.
        const size_t atOnce = ConsoleProfile::isSd() ? 6 : blocks.size();
        for (size_t from = 0; from < blocks.size(); from += atOnce) {
            if (from > 0) client_.locModels.clearSources();
            make(std::vector<std::pair<int, int>>(blocks.begin() + (ptrdiff_t)from, blocks.begin() + (ptrdiff_t)std::min(from + atOnce, blocks.size())));
        }
    } else if (hasSources_) {
        client_.locModels.clearSources();
        hasSources_ = false;
    }
}

void NearModels::need(int x, int y) {
    if (isOn_ && x >= 0 && y >= 0 && x < SIZE && y < SIZE && !isThere_[x / BLOCK][y / BLOCK]) make({{x / BLOCK, y / BLOCK}});
}

} // namespace rt4
