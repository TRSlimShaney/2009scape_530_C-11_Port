#include "world/Effects.h"

#include <cmath>
#include <cstdint>

#include "client/Client.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimType.h"
#include "config/SpotAnimTypeList.h"
#include "core/Arithmetic.h"
#include "core/Object.h"
#include "graphics/Model.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/SmoothMotion.h"

namespace rt4 {

std::list<Ref<Projectile>> Effects::projectiles;
std::list<Ref<SpotEffect>> Effects::spots;

Effect::Effect(int id, int level, int start) : level(level), start(start), id_(id) {
    const int seq = SpotAnimTypeList::get(id)->seqId;
    if (seq != -1) seq_ = SeqTypeList::get(seq);
}

void Effect::render(int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int height, int y, int64_t key, int drawnLevel) {
    const Ref<Model> model = SpotAnimTypeList::get(id_)->getModel(nextFrame_, frame_, time_);
    if (model == nullptr) return;
    if (pitch_ != 0) model->rotateX(pitch_);
    model->render(yaw, pitchSin, pitchCos, cameraYawSin, cameraYawCos, x, height, y, key, drawnLevel);
    minY_ = model->getMinY();
}

void SpotEffect::advance(int cycles) {
    time_ += cycles;
    while (time_ > seq_->frameDelay.at(frame_)) {
        time_ -= seq_->frameDelay.at(frame_);
        if (++frame_ < seq_->frames.length()) continue;
        isOver = true;
        frame_ = -1;  // as the model is without an animation, if it is still drawn
        time_ = 0;
        return;
    }
}

void Projectile::aimAt(int toX, int toY, int toHeight, int cycle) {
    if (!isMoving_) {
        const double dx = toX - path.fromX, dy = toY - path.fromY, distance = std::sqrt(dx * dx + dy * dy);
        x = (double)path.offset * dx / distance + (double)path.fromX;
        y = dy * (double)path.offset / distance + (double)path.fromY;
        height = path.height;
    }
    const double left = end + 1 - cycle;
    velocityX_ = ((double)toX - x) / left;
    velocityY_ = ((double)toY - y) / left;
    velocity_ = std::sqrt(velocityY_ * velocityY_ + velocityX_ * velocityX_);
    if (path.elevation == -1) {
        velocityUp_ = ((double)toHeight - height) / left;
        return;
    }
    if (!isMoving_) velocityUp_ = -velocity_ * std::tan((double)path.elevation * 0.02454369);
    acceleration_ = ((double)toHeight - height - velocityUp_ * left) * 2.0 / (left * left);
}

void Projectile::advance(int cycles) {
    isMoving_ = true;
    x += velocityX_ * (double)cycles;
    y += velocityY_ * (double)cycles;
    if (path.elevation == -1) {
        height += velocityUp_ * (double)cycles;
    } else {
        height += (double)cycles * acceleration_ * 0.5 * (double)cycles + (double)cycles * velocityUp_;
        velocityUp_ += acceleration_ * (double)cycles;
    }
    yaw = (truncToInt(std::atan2(velocityX_, velocityY_) * 325.949) + 1024) & 2047;
    pitch_ = truncToInt(std::atan2(velocityUp_, velocity_) * 325.949) & 2047;
    if (seq_ == nullptr) return;
    const int count = seq_->frames.length();
    time_ += cycles;
    while (time_ > seq_->frameDelay.at(frame_)) {
        time_ -= seq_->frameDelay.at(frame_);
        if (++frame_ >= count) {
            frame_ -= seq_->replayoff;
            if (frame_ < 0 || frame_ >= count) frame_ = 0;
        }
        nextFrame_ = frame_ + 1;
        if (nextFrame_ >= count) {
            nextFrame_ -= seq_->replayoff;
            if (nextFrame_ < 0 || nextFrame_ >= count) nextFrame_ = -1;
        }
    }
}

Projectile::Place Projectile::before(double cycles) const {
    const double bend = path.elevation == -1 ? 0.0 : acceleration_ * 0.5 * cycles * cycles;
    return {truncToInt(x - velocityX_ * cycles), truncToInt(y - velocityY_ * cycles), truncToInt(height - velocityUp_ * cycles + bend)};
}

void Effects::clear() {
    projectiles.clear();
    spots.clear();
}

void Effects::show(int id, int level, int x, int y, int height, int delay) {
    spots.push_back(makeRef<SpotEffect>(id, level, x, y, SceneGraph::getTileHeight(level, x, y) - height, Client::cycle + delay));
}

void Effects::shoot(int id, int delay, int duration, Projectile::Path path, int toX, int toY) {
    const int level = Player::plane, start = Client::cycle + delay;
    path.height = SceneGraph::getTileHeight(level, path.fromX, path.fromY) - path.height;
    const Ref<Projectile> projectile = makeRef<Projectile>(id, level, start, Client::cycle + duration, path);
    projectile->aimAt(toX, toY, SceneGraph::getTileHeight(level, toX, toY) - path.targetHeight, start);
    projectiles.push_back(projectile);
}

void Effects::addProjectilesToScene(int cycles) {
    projectiles.remove_if([](const Ref<Projectile>& projectile) { return projectile->level != Player::plane || projectile->end < Client::cycle; });
    for (const Ref<Projectile>& projectile : projectiles) {
        if (Client::cycle < projectile->start) continue;
        const int target = projectile->path.target;
        Ref<PathingEntity> entity;
        if (target > 0) entity = NpcList::npcs.at(target - 1);
        else if (target < 0) entity = PlayerList::withServerId(-target - 1);
        if (entity != nullptr && entity->xFine >= 0 && entity->xFine < SceneGraph::SIZE * 128 && entity->yFine >= 0 && entity->yFine < SceneGraph::SIZE * 128) {
            const int height = SceneGraph::getTileHeight(projectile->level, entity->xFine, entity->yFine) - projectile->path.targetHeight;
            projectile->aimAt(entity->xFine, entity->yFine, height, Client::cycle);
        }
        projectile->advance(cycles);
        // Not from before it was shot
        const Projectile::Place place = projectile->before(Client::cycle > projectile->start ? 1.0 - SmoothMotion::part() : 0.0);
        SceneGraph::addMoving(Player::plane, place.x, place.y, place.height, 60, projectile, projectile->yaw, -1, false);
    }
}

void Effects::addSpotsToScene(int cycles) {
    for (const Ref<SpotEffect>& spot : spots) {
        if (spot->level != Player::plane) spot->isOver = true;
        if (spot->isOver || Client::cycle < spot->start) continue;
        spot->advance(cycles);
        if (!spot->isOver) SceneGraph::addMoving(spot->level, spot->x, spot->y, spot->height, 60, spot, 0, -1, false);
    }
    spots.remove_if([](const Ref<SpotEffect>& spot) { return spot->isOver; });
}

} // namespace rt4
