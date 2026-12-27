#ifndef RT4_EFFECTS_H
#define RT4_EFFECTS_H

#include <cstdint>
#include <list>

#include "config/SeqType.h"
#include "core/Object.h"
#include "world/Entity.h"

namespace rt4 {

class Client;

// Something shown for a moment, a SpotAnimType
class Effect : public Entity {
public:
    Effect(Client& client, int id, int level, int start);

    int level, start;  // the cycle from which it is there

    int getMinY() override { return minY_; }
    void updateModel(Client& client, int, int, int, int, int) override {}
    void render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int level) override;

protected:
    int id_;
    Ref<SeqType> seq_;  // may be null
    int frame_ = 0, nextFrame_ = -1, time_ = 0;
    int pitch_ = 0;

private:
    int minY_ = -32768;
};

// In one place, once
class SpotEffect : public Effect {
public:
    SpotEffect(Client& client, int id, int level, int x, int y, int height, int start) : Effect(client, id, level, start), x(x), y(y), height(height), isOver(seq_ == nullptr) {}

    int x, y, height;
    bool isOver;

    void advance(int cycles);
};

// An arrow, a spell
class Projectile : public Effect {
public:
    struct Path {
        int fromX, fromY, height;
        int offset;     // begins this far from there
        int elevation;  // the angle it leaves at, in 256ths of a turn, or -1 to go straight
        int target;     // follows an NPC (from 1) or a player (from -1 down), or neither (0)
        int targetHeight;
    };
    Projectile(Client& client, int id, int level, int start, int end, const Path& path) : Effect(client, id, level, start), end(end), path(path) {}

    int end;
    Path path;
    double x = 0.0, y = 0.0, height = 0.0;
    int yaw = 0;

    // Where it has to be at the end
    void aimAt(int toX, int toY, int toHeight, int cycle);
    void advance(int cycles);
    // Where it was, not much earlier
    struct Place {
        int x, y, height;
    };
    Place before(double cycles) const;

private:
    bool isMoving_ = false;
    double velocityX_ = 0.0, velocityY_ = 0.0, velocity_ = 0.0;  // on the map
    double velocityUp_ = 0.0, acceleration_ = 0.0;
};

class Effects {
    Client& client_;


public:
    explicit Effects(Client& client);

    std::list<Ref<Projectile>> projectiles;
    std::list<Ref<SpotEffect>> spots;

    void clear();
    // On the user's level, in 128ths of a tile. Heights are above the ground, and times from now.
    void show(int id, int level, int x, int y, int height, int delay);
    void shoot(int id, int delay, int duration, Projectile::Path path, int toX, int toY);

    // To be drawn; what is over goes away.
    void addProjectilesToScene(int cycles);
    void addSpotsToScene(int cycles);
};

} // namespace rt4

#endif
