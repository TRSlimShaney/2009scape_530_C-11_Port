#include "world/SmoothMotion.h"

#include <cmath>
#include <vector>

#include "client/Client.h"
#include "config/Preferences.h"
#include "world/Camera.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

const int JUMP = 100;  // whoever goes farther than this in a step isn't walking there

double s_part = 1.0;
bool s_isRunning = false;

struct Moved {
    Ref<PathingEntity> entity;
    int x, y, angle;
};
std::vector<Moved> s_moved;

template <typename Do>
void forEveryone(const Do& act) {
    if (PlayerList::self != nullptr) act(PlayerList::self);
    for (int i = 0; i < PlayerList::size; i++) {
        const Ref<Player>& player = PlayerList::players.at(PlayerList::ids[i]);
        if (player != nullptr && player != PlayerList::self) act(player);
    }
    for (int i = 0; i < NpcList::size; i++) {
        const Ref<Npc>& npc = NpcList::npcs.at(NpcList::ids[i]);
        if (npc != nullptr) act(npc);
    }
}

int rounded(double value) { return (int)std::floor(value + 0.5); }

void moveBack(const Ref<PathingEntity>& entity) {
    // In places of the world, as the map can begin somewhere else since
    const PathingEntity::Before& before = entity->before;
    const int fromX = before.x - Camera::originX * 128, fromY = before.y - Camera::originY * 128;
    if (!before.isKnown || std::abs(entity->xFine - fromX) > JUMP || std::abs(entity->yFine - fromY) > JUMP) return;
    if (fromX == entity->xFine && fromY == entity->yFine && before.angle == entity->currentAngle) return;
    s_moved.push_back(Moved{entity, entity->xFine, entity->yFine, entity->currentAngle});
    entity->xFine = rounded(SmoothMotion::between(fromX, entity->xFine));
    entity->yFine = rounded(SmoothMotion::between(fromY, entity->yFine));
    entity->currentAngle = rounded(SmoothMotion::turnBetween(before.angle, entity->currentAngle)) & 2047;
}

} // namespace

void SmoothMotion::beforeStep() {
    if (Client::state == Client::PLAYING) {
        forEveryone([](const Ref<PathingEntity>& entity) {
            entity->before = {true, entity->xFine + Camera::originX * 128, entity->yFine + Camera::originY * 128, entity->currentAngle};
        });
    }
    Camera::beforeStep();
}

void SmoothMotion::setPart(double newPart) {
    s_isRunning = true;
    s_part = std::fmax(0.0, std::fmin(newPart, 1.0));
}

bool SmoothMotion::isOn() { return s_isRunning && Preferences::smoothMotion; }
double SmoothMotion::part() { return isOn() ? s_part : 1.0; }

double SmoothMotion::turnBetween(double from, double to) {
    double turn = std::fmod(to - from, 2048.0);
    if (turn > 1024.0) turn -= 2048.0;
    if (turn < -1024.0) turn += 2048.0;
    return from + turn * part();
}

SmoothMotion::Scope::Scope() {
    if (isOn() && Client::state == Client::PLAYING) forEveryone(moveBack);
}

SmoothMotion::Scope::~Scope() {
    for (const Moved& moved : s_moved) {
        moved.entity->xFine = moved.x;
        moved.entity->yFine = moved.y;
        moved.entity->currentAngle = moved.angle;
    }
    s_moved.clear();
}

} // namespace rt4
