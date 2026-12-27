#ifndef RT4_GROUNDITEMS_H
#define RT4_GROUNDITEMS_H

#include <memory>
#include <cstdint>
#include <vector>

#include "core/Object.h"
#include "world/Entity.h"

namespace rt4 {

class Client;

class GroundItem : public Entity {
public:
    GroundItem(int obj, int amount) : obj(obj), amount(amount) {}

    int obj, amount;

    int getMinY() override { return minY_; }
    void updateModel(Client& client, int, int, int, int, int) override {}
    void render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) override;

private:
    int minY_ = -32768;
};

// The items that lie on each tile. Changes are on the player's level.
class GroundItems {
    Client& client_;

public:
    explicit GroundItems(Client& client);
    ~GroundItems();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only GroundItems.cpp knows

    typedef std::vector<Ref<GroundItem>> Items;

    const Items& at(int level, int x, int y);
    void add(int x, int y, int obj, int amount);
    void setAmount(int x, int y, int obj, int from, int to);
    void remove(int x, int y, int obj);
    void clear(int x, int y);
    void clear();
    void shift(int x, int y);  // when the map begins somewhere else
    void show(int x, int y);   // puts them in the scene, the most valuable on top
};

} // namespace rt4

#endif
