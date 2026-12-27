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


Loc::Loc(int id, int shape, int rotation, int level, int x, int y, int seqId, bool startsAnywhere, const Ref<Entity>& previous)
    : id_(id), shape_(shape), rotation_(rotation), level_(level), x_(x), y_(y) {
    Loc* const previousLoc = dynamic_cast<Loc*>(previous.get());
    if (theClient().gl.enabled && previousLoc != nullptr) {
        previousLoc->removeShadow();
    } else if (theClient().gl.enabled && previous != nullptr) {
        Ref<LocType> type = theClient().locTypes.get(id);
        if (type->variants) type = type->getVariant();
        if (type != nullptr) removeStaticShadow(*type, shape, rotation, level, x, y);
    }
    if (seqId != -1) {
        seq_ = theClient().seqTypes.get(seqId);
        const int count = seq_->frames.length();
        nextFrame_ = count <= 1 ? 0 : 1;
        frameTime_ = 1;
        frameStart_ = theClient().cycle - 1;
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
            frameStart_ = theClient().cycle - frameTime_;
        }
    }
    if (previous == nullptr) {
        changesType_ = !theClient().locTypes.get(id)->variants.ids.empty();
    } else if (theClient().gl.enabled) {
        build(true);
    }
}

void Loc::removeStaticShadow(const LocType& type, int shape, int rotation, int level, int x, int y, int offsetX, int offsetY) {
    const LocSite site(type, level, x, y, rotation);
    const LocModel built = theClient().locModels.getStill(type, shape, rotation, site, site.heightsAbove, false, true, nullptr);
    theClient().shadowMap.removeObject(built.shadow, site.fineX - offsetX, site.aboveGround, site.fineY - offsetY);
}

void Loc::removeShadow() {
    if (shadow_ != nullptr) theClient().shadowMap.removeObject(shadow_, shadowX_, shadowHeight_, shadowY_);
    shadow_ = nullptr;
    shadowTypeId_ = shadowFrame_ = -1;
}

void Loc::updateModel(int, int, int, int fineX, int fineY) {
    if (theClient().gl.enabled) build(true);
    else advance(fineX, fineY);
}

void Loc::render(int pitch, int yaw, int roll, int cameraX, int cameraY, int cameraZ, int sinPitch, int cosPitch, int64_t key, int level) {
    if (const Ref<Entity> entity = getEntity()) entity->render(pitch, yaw, roll, cameraX, cameraY, cameraZ, sinPitch, cosPitch, key, level);
}

int Loc::frameAfter(int frame) const {
    const int count = seq_->frames.length();
    if (++frame < count) return frame;
    frame -= seq_->replayoff;
    return frame >= 0 && frame < count ? frame : -1;
}

void Loc::advance(int soundX, int soundY) {
    if (seq_ == nullptr) return;
    const UniqueArray<int>& times = seq_->frameDelay;
    int elapsed = theClient().cycle - frameStart_;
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
        theClient().soundPlayer.playSeqSound(soundY, seq_, soundX, false, frame_);
        elapsed -= times.at(frame_);
        frame_ = frameAfter(frame_);
        if (frame_ == -1) {
            seq_ = nullptr;
            break;
        }
        nextFrame_ = frameAfter(frame_);
    }
    frameTime_ = elapsed;
    frameStart_ = theClient().cycle - elapsed;
}

void Loc::startSeqOf(const LocType& type, int originalSeqId) {
    const int seqId = type.anim == -1 ? originalSeqId : type.anim;
    seq_ = seqId == -1 ? Ref<SeqType>() : theClient().seqTypes.get(seqId);
    if (seq_ == nullptr) return;
    if (type.allowrandomizedanimation && seq_->replayoff != -1) {
        frame_ = truncToInt(randomDouble() * seq_->frames.length());
        frameStart_ -= truncToInt(randomDouble() * seq_->frameDelay.at(frame_));
    } else {
        frame_ = 0;
        frameStart_ = theClient().cycle - 1;
    }
}

Ref<Entity> Loc::build(bool onlyIfShadowChanges) {
    const bool isUnderwater = theClient().scene.isUnderwater();
    Ref<LocType> type = theClient().locTypes.get(id_);
    const int originalSeqId = type->anim;
    if (type->variants) type = type->getVariant();
    if (type == nullptr) {
        if (theClient().gl.enabled && !isUnderwater) removeShadow();
        return nullptr;
    }
    if (theClient().game != 0 && changesType_ && (seq_ == nullptr || seq_->id != type->anim)) startSeqOf(*type, originalSeqId);

    const LocSite site(*type, level_, x_, y_, rotation_);
    advance((x_ + site.width / 2) * 128, (y_ + site.length / 2) * 128);

    bool shadowChanges = !isUnderwater && type->castshadow;
    if (shadowChanges && type->id == shadowTypeId_) {
        const bool isBetweenFrames = seq_ != nullptr && (seq_->updateShadows || theClient().seqTypes.applyTweening) && frame_ != nextFrame_;
        shadowChanges = (frame_ != shadowFrame_ || isBetweenFrames) && theClient().preferences.sceneryShadowsType >= 2;
    }
    if (onlyIfShadowChanges && !shadowChanges) return nullptr;

    if (theClient().gl.enabled && shadowChanges) theClient().shadowMap.removeObject(shadow_, shadowX_, shadowHeight_, shadowY_);
    const bool isFirstShadow = shadow_ == nullptr;
    const Ref<SoftwareIndexedSprite> reusable = isFirstShadow ? theClient().scene.spareShadow : shadow_;
    const Grid<int>* const heightsAbove = isUnderwater ? &theClient().scene.surface.heights[0] : site.heightsAbove;
    const LocModel built = seq_ == nullptr
        ? theClient().locModels.getStill(*type, shape_, rotation_, site, heightsAbove, false, shadowChanges, reusable)
        : theClient().locModels.getMoving(*type, shape_, rotation_, site, heightsAbove, AnimationFrame(seq_, frame_, nextFrame_, frameTime_), shadowChanges, reusable);
    if (seq_ != nullptr && built.entity == nullptr) return nullptr;

    if (theClient().gl.enabled && shadowChanges) {
        const Ref<SoftwareIndexedSprite> shadow = built.shadow;
        if (isFirstShadow) theClient().scene.spareShadow = shadow;
        // Its first shadow only comes when it can't be seen appearing.
        if (waitsForShadow_ && theClient().shadowMap.wouldShow(shadow, site.fineX, site.aboveGround, site.fineY)) waitsForShadow_ = false;
        if (!waitsForShadow_) {
            theClient().shadowMap.addObject(shadow, site.fineX, site.aboveGround, site.fineY);
            shadow_ = shadow;
            shadowX_ = site.fineX;
            shadowY_ = site.fineY;
            shadowHeight_ = site.aboveGround;
            if (isFirstShadow) theClient().scene.spareShadow = nullptr;
        }
        shadowTypeId_ = type->id;
        shadowFrame_ = frame_;
    }
    return built.entity;
}

} // namespace rt4
