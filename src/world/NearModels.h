// Not in the original: on a console only the objects near the camera have models. The others are made when it comes nearer,
// with their light as if all had been there from the start.
#ifndef RT4_NEARMODELS_H
#define RT4_NEARMODELS_H

#include <map>
#include <set>
#include <vector>

#include "core/Object.h"
#include "graphics/ModelPool.h"

namespace rt4 {

class Client;
class Entity;

class NearModels {
    Client& client_;

public:
    explicit NearModels(Client& client);
    ~NearModels();

    bool isWanted;  // from the next map on; in the console profile it is

    void clear();  // before a map is loaded
    // Before the old map is gone, when it is known where the next one is: what is around the player there can stay as it is,
    // when they have walked on. Of a console in SD only.
    void keepForNextMap();
    bool isOn() const { return isOn_; }
    int made = 0, dropped = 0;  // blocks of 8x8 tiles since then, for the tests

    // What stands in the scene for a model that isn't there. It has its height, and isn't drawn.
    Ref<Entity> withoutModel(const Ref<Entity>& entity);
    Ref<Entity> withoutModel(int minY);
    // Changed since the map was loaded: stays as it is.
    void setChanged(int level, int layer, int x, int y);

    // Before these tiles are drawn, without the last ones. Makes what is missing there, and a little of what is around them.
    void prepare(int fromX, int toX, int fromY, int toY);
    void need(int x, int y);  // of the objects that start near this tile

private:
    static const int BLOCK = 8, BLOCKS = 13;  // in tiles, and of the map's width
    // How far around what is drawn models are made, and from where on they are dropped. In between nothing happens, so that
    // turning the camera doesn't make the same ones again and again. In SD they take less memory (ModelPool), and all stay
    // while the camera goes round. When memory gets short the farthest go, one in a frame.
    static const int AHEAD = 4, BEHIND = 8, FAR_AHEAD = 6, FAR_BEHIND = 40, WITH_MUCH_ROOM = 12;

    bool isOn_ = false;
    bool hasSources_ = false;                // LocModels may have some that aren't needed any more
    bool isThere_[BLOCKS][BLOCKS] = {};
    std::map<int, Ref<Entity>> missing_;     // by their height
    std::set<std::vector<int>> changed_;
    ModelPool pool_;

    struct Kept {
        int level, x, y, layer;  // on the next map
        int64_t key;
        bool isSecond;
        Ref<Entity> entity;
    };
    typedef std::map<std::pair<int, int>, std::vector<Kept>> KeptBlocks;
    KeptBlocks kept_;
    int originX_ = 0, originY_ = 0;  // of this map, in tiles of the world
    bool isPutTogether_ = false;     // from parts of others: nothing is where it seems to be
    void putBack();

    // The next block before it is needed, in small parts, so that no frame takes much longer. True when only make is left.
    bool prepareNext(const std::pair<int, int>& block);
    struct Waiting {
        int64_t key;
        bool isSecond;
        bool operator<(const Waiting& other) const { return key != other.key ? key < other.key : isSecond < other.isSecond; }
    };
    std::pair<int, int> waitingOf_{-1, -1};
    std::vector<Waiting> waiting_;
    void drop(int blockX, int blockY);
    void make(const std::vector<std::pair<int, int>>& blocks);
};

} // namespace rt4

#endif
