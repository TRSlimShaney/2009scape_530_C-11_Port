#include "world/Loc.h"

#include <cstdint>

#include "audio/SoundPlayer.h"
#include "client/Client.h"
#include "config/Animation.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Random.h"
#include "graphics/GlRenderer.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "world/LocModels.h"
#include "world/MapLocs.h"
#include "world/SceneGraph.h"
#include "world/ShadowMap.h"

namespace rt4 {


Loc::Loc(Client& client, int id, int shape, int rotation, int level, int x, int y, int seqId, bool startsAnywhere, const Ref<Entity>& previous)
    : id_(id), shape_(shape), rotation_(rotation), level_(level), x_(x), y_(y) {
    Loc* const previousLoc = dynamic_cast<Loc*>(previous.get());
    if (client.gl.enabled && previousLoc != nullptr) {
        previousLoc->removeShadow(client);
    } else if (client.gl.enabled && previous != nullptr) {
        Ref<LocType> type = client.locTypes.get(id);
        if (type->variants) type = type->getVariant(client);
        if (type != nullptr) removeStaticShadow(client, *type, shape, rotation, level, x, y);
    }
    if (seqId != -1) {
        seq_ = client.seqTypes.get(seqId);
        const int count = seq_->frames.length();
        nextFrame_ = count <= 1 ? 0 : 1;
        frameTime_ = 1;
        frameStart_ = client.cycle - 1;
        if (seq_->exactmove == 0 && previousLoc != nullptr && previousLoc->seq_ == seq_) {
            frame_ = previousLoc->frame_;
            nextFrame_ = previousLoc->nextFrame_;
            frameTime_ = previousLoc->frameTime_;
            frameStart_ = previousLoc->frameStart_;
            return;
        }
        if (startsAnywhere && seq_->replayoff != -1) {
            frame_ = truncToInt(randomDouble() * count);
            nextFrame_ = frameAfter(frame_);
            frameTime_ = truncToInt(randomDouble() * seq_->frameDelay.at(frame_)) + 1;
            frameStart_ = client.cycle - frameTime_;
        }
    }
    if (previous == nullptr) {
        changesType_ = !client.locTypes.get(id)->variants.ids.empty();
    } else if (client.gl.enabled) {
        build(client, true);
    }
}

void Loc::removeStaticShadow(Client& client, const LocType& type, int shape, int rotation, int level, int x, int y, int offsetX, int offsetY) {
    const LocSite site(client, type, level, x, y, rotation);
    const LocModel built = client.locModels.getStill(type, shape, rotation, site, site.heightsAbove, false, true, nullptr);
    client.shadowMap.removeObject(built.shadow, site.fineX - offsetX, site.aboveGround, site.fineY - offsetY);
}

void Loc::removeShadow(Client& client) {
    if (shadow_ != nullptr) client.shadowMap.removeObject(shadow_, shadowX_, shadowHeight_, shadowY_);
    shadow_ = nullptr;
    shadowTypeId_ = shadowFrame_ = -1;
}

void Loc::updateModel(Client& client, int, int, int, int fineX, int fineY) {
    if (client.gl.enabled) build(client, true);
    else advance(client, fineX, fineY);
}

void Loc::render(Client& client, int pitch, int yaw, int roll, int cameraX, int cameraY, int cameraZ, int sinPitch, int cosPitch, int64_t key, int level) {
    if (const Ref<Entity> entity = getEntity(client)) entity->render(client, pitch, yaw, roll, cameraX, cameraY, cameraZ, sinPitch, cosPitch, key, level);
}

int Loc::frameAfter(int frame) const {
    const int count = seq_->frames.length();
    if (++frame < count) return frame;
    frame -= seq_->replayoff;
    return frame >= 0 && frame < count ? frame : -1;
}

void Loc::advance(Client& client, int soundX, int soundY) {
    if (seq_ == nullptr) return;
    const UniqueArray<int>& times = seq_->frameDelay;
    int elapsed = client.cycle - frameStart_;
    if (elapsed > 100 && seq_->replayoff > 0) {
        // It wasn't on the screen for a while: without the sounds, and not every repeat.
        const int count = seq_->frames.length(), repeatFrom = count - seq_->replayoff;
        while (frame_ < repeatFrom && times.at(frame_) < elapsed) elapsed -= times.at(frame_++);
        if (frame_ >= repeatFrom) {
            int repeatTime = 0;
            for (int i = repeatFrom; i < count; i++) repeatTime += times.at(i);
            elapsed = modulo(elapsed, repeatTime);
        }
        nextFrame_ = frameAfter(frame_);
    }
    while (elapsed > times.at(frame_)) {
        client.soundPlayer.playSeqSound(soundY, seq_, soundX, false, frame_);
        elapsed -= times.at(frame_);
        frame_ = frameAfter(frame_);
        if (frame_ == -1) {
            seq_ = nullptr;
            break;
        }
        nextFrame_ = frameAfter(frame_);
    }
    frameTime_ = elapsed;
    frameStart_ = client.cycle - elapsed;
}

void Loc::startSeqOf(Client& client, const LocType& type, int originalSeqId) {
    const int seqId = type.anim == -1 ? originalSeqId : type.anim;
    seq_ = seqId == -1 ? Ref<SeqType>() : client.seqTypes.get(seqId);
    if (seq_ == nullptr) return;
    if (type.allowrandomizedanimation && seq_->replayoff != -1) {
        frame_ = truncToInt(randomDouble() * seq_->frames.length());
        frameStart_ -= truncToInt(randomDouble() * seq_->frameDelay.at(frame_));
    } else {
        frame_ = 0;
        frameStart_ = client.cycle - 1;
    }
}

Ref<Entity> Loc::build(Client& client, bool onlyIfShadowChanges) {
    const bool isUnderwater = client.scene.isUnderwater();
    Ref<LocType> type = client.locTypes.get(id_);
    const int originalSeqId = type->anim;
    if (type->variants) type = type->getVariant(client);
    if (type == nullptr) {
        if (client.gl.enabled && !isUnderwater) removeShadow(client);
        return nullptr;
    }
    if (client.game != 0 && changesType_ && (seq_ == nullptr || seq_->id != type->anim)) startSeqOf(client, *type, originalSeqId);

    const LocSite site(client, *type, level_, x_, y_, rotation_);
    advance(client, (x_ + site.width / 2) * 128, (y_ + site.length / 2) * 128);

    bool shadowChanges = !isUnderwater && type->castshadow;
    if (shadowChanges && type->id == shadowTypeId_) {
        const bool isBetweenFrames = seq_ != nullptr && (seq_->updateShadows || client.seqTypes.applyTweening) && frame_ != nextFrame_;
        shadowChanges = (frame_ != shadowFrame_ || isBetweenFrames) && client.preferences.sceneryShadowsType >= 2;
    }
    if (onlyIfShadowChanges && !shadowChanges) return nullptr;

    if (client.gl.enabled && shadowChanges) client.shadowMap.removeObject(shadow_, shadowX_, shadowHeight_, shadowY_);
    const bool isFirstShadow = shadow_ == nullptr;
    const Ref<SoftwareIndexedSprite> reusable = isFirstShadow ? client.scene.spareShadow : shadow_;
    const Grid<int>* const heightsAbove = isUnderwater ? &client.scene.surface.heights[0] : site.heightsAbove;
    const LocModel built = seq_ == nullptr
        ? client.locModels.getStill(*type, shape_, rotation_, site, heightsAbove, false, shadowChanges, reusable)
        : client.locModels.getMoving(*type, shape_, rotation_, site, heightsAbove, AnimationFrame(seq_, frame_, nextFrame_, frameTime_), shadowChanges, reusable);
    if (seq_ != nullptr && built.entity == nullptr) return nullptr;

    if (client.gl.enabled && shadowChanges) {
        const Ref<SoftwareIndexedSprite> shadow = built.shadow;
        if (isFirstShadow) client.scene.spareShadow = shadow;
        // Its first shadow only comes when it can't be seen appearing.
        if (waitsForShadow_ && client.shadowMap.wouldShow(shadow, site.fineX, site.aboveGround, site.fineY)) waitsForShadow_ = false;
        if (!waitsForShadow_) {
            client.shadowMap.addObject(shadow, site.fineX, site.aboveGround, site.fineY);
            shadow_ = shadow;
            shadowX_ = site.fineX;
            shadowY_ = site.fineY;
            shadowHeight_ = site.aboveGround;
            if (isFirstShadow) client.scene.spareShadow = nullptr;
        }
        shadowTypeId_ = type->id;
        shadowFrame_ = frame_;
    }
    return built.entity;
}

} // namespace rt4
