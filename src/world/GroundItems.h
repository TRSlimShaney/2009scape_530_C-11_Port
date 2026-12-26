#ifndef RT4_GROUNDITEMS_H
#define RT4_GROUNDITEMS_H

#include <cstdint>
#include <vector>

#include "core/Object.h"
#include "world/Entity.h"

namespace rt4 {

class GroundItem : public Entity {
public:
    GroundItem(int obj, int amount) : obj(obj), amount(amount) {}

    int obj, amount;

    int getMinY() override { return minY_; }
    void updateModel(int, int, int, int, int) override {}
    void render(int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) override;

private:
    int minY_ = -32768;
};

// The items that lie on each tile. Changes are on the player's level.
class GroundItems {
public:
    typedef std::vector<Ref<GroundItem>> Items;

    static const Items& at(int level, int x, int y);
    static void add(int x, int y, int obj, int amount);
    static void setAmount(int x, int y, int obj, int from, int to);
    static void remove(int x, int y, int obj);
    static void clear(int x, int y);
    static void clear();
    static void shift(int x, int y);  // when the map begins somewhere else
    static void show(int x, int y);   // puts them in the scene, the most valuable on top
};

} // namespace rt4

#endif
