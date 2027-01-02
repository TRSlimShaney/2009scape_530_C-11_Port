#include "world/SmoothMotion.h"

#include <cmath>
#include <vector>

#include "client/Client.h"
#include "config/Preferences.h"
#include "ui/WorldMap.h"
#include "world/Camera.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

const int JUMP = 100;  // whoever goes farther than this in a step isn't walking there

struct Moved {
    Ref<PathingEntity> entity;
    int x, y, angle;
};

template <typename Do>
void forEveryone(Client& client, const Do& act) {
    if (client.players.self != nullptr) act(client.players.self);
    for (int i = 0; i < client.players.size; i++) {
        const Ref<Player>& player = client.players.players.at(client.players.ids[i]);
        if (player != nullptr && player != client.players.self) act(player);
    }
    for (int i = 0; i < client.npcs.size; i++) {
        const Ref<Npc>& npc = client.npcs.npcs.at(client.npcs.ids[i]);
        if (npc != nullptr) act(npc);
    }
}

int rounded(double value) { return (int)std::floor(value + 0.5); }

} // namespace

struct SmoothMotion::Hidden {
    double part = 1.0;
    bool isRunning = false;
    std::vector<Moved> moved;
};

namespace {

typedef SmoothMotion::Hidden Hidden;

void moveBack(Client& client, Hidden& my, const Ref<PathingEntity>& entity) {
    // In places of the world, as the map can begin somewhere else since
    const PathingEntity::Before& before = entity->before;
    const int fromX = before.x - client.camera.originX * 128, fromY = before.y - client.camera.originY * 128;
    if (!before.isKnown || std::abs(entity->xFine - fromX) > JUMP || std::abs(entity->yFine - fromY) > JUMP) return;
    if (fromX == entity->xFine && fromY == entity->yFine && before.angle == entity->currentAngle) return;
    my.moved.push_back(Moved{entity, entity->xFine, entity->yFine, entity->currentAngle});
    entity->xFine = rounded(client.smoothMotion.between(fromX, entity->xFine));
    entity->yFine = rounded(client.smoothMotion.between(fromY, entity->yFine));
    entity->currentAngle = rounded(client.smoothMotion.turnBetween(before.angle, entity->currentAngle)) & 2047;
}

} // namespace

SmoothMotion::SmoothMotion(Client& client) : client_(client), hidden(new Hidden()) {}
SmoothMotion::~SmoothMotion() = default;

void SmoothMotion::beforeStep() {
    if (client_.state == Client::PLAYING) {
        forEveryone(client_, [this](const Ref<PathingEntity>& entity) {
            entity->before = {true, entity->xFine + client_.camera.originX * 128, entity->yFine + client_.camera.originY * 128, entity->currentAngle};
        });
    }
    client_.camera.beforeStep();
    client_.worldMap.beforeStep();
}

void SmoothMotion::setPart(double newPart) {
    Hidden& my = *hidden;
    my.isRunning = true;
    my.part = std::fmax(0.0, std::fmin(newPart, 1.0));
}

bool SmoothMotion::isOn() { Hidden& my = *hidden; return my.isRunning && client_.preferences.smoothMotion; }
double SmoothMotion::part() { Hidden& my = *hidden; return isOn() ? my.part : 1.0; }

double SmoothMotion::turnBetween(double from, double to) {
    double turn = std::fmod(to - from, 2048.0);
    if (turn > 1024.0) turn -= 2048.0;
    if (turn < -1024.0) turn += 2048.0;
    return from + turn * part();
}

SmoothMotion::Scope::Scope(Client& client) : client_(client) {
    SmoothMotion::Hidden& my = *client_.smoothMotion.hidden;
    if (client_.smoothMotion.isOn() && client_.state == Client::PLAYING) forEveryone(client_, [&my, this](const Ref<PathingEntity>& entity) { moveBack(client_, my, entity); });
}

SmoothMotion::Scope::~Scope() {
    SmoothMotion::Hidden& my = *client_.smoothMotion.hidden;
    for (const Moved& moved : my.moved) {
        moved.entity->xFine = moved.x;
        moved.entity->yFine = moved.y;
        moved.entity->currentAngle = moved.angle;
    }
    my.moved.clear();
}

} // namespace rt4
