#include "world/Loc.h"

#include "audio/SoundPlayer.h"
#include "client/client.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/Preferences.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "core/Arithmetic.h"
#include "core/Random.h"
#include "graphics/GlRenderer.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "world/LocEntity.h"
#include "world/MapLocs.h"
#include "world/ParticleSystem.h"
#include "world/SceneGraph.h"
#include "world/ShadowManager.h"

namespace rt4 {

Ref<SoftwareIndexedSprite> Loc::s_spareShadow;

Loc::Loc(int id, int shape, int rotation, int level, int x, int y, int seqId, bool startsAnywhere, const Ref<Entity>& previous)
    : id_(id), shape_(shape), rotation_(rotation), level_(level), x_(x), y_(y) {
    Loc* const previousLoc = dynamic_cast<Loc*>(previous.get());
    if (GlRenderer::enabled && previousLoc != nullptr) {
        previousLoc->removeShadow();
    } else if (GlRenderer::enabled && previous != nullptr) {
        Ref<LocType> type = LocTypeList::get(id);
        if (type->multiLocs != nullptr) type = type->getMultiLoc();
        if (type != nullptr) removeStaticShadow(*type, shape, rotation, level, x, y);
    }
    if (seqId != -1) {
        seq_ = SeqTypeList::get(seqId);
        const int count = seq_->frames.length();
        nextFrame_ = count <= 1 ? 0 : 1;
        frameTime_ = 1;
        frameStart_ = client::loop - 1;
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
            frameTime_ = truncToInt(randomDouble() * seq_->frameDelay[frame_]) + 1;
            frameStart_ = client::loop - frameTime_;
        }
    }
    if (previous == nullptr) {
        changesType_ = LocTypeList::get(id)->multiLocs != nullptr;
    } else if (GlRenderer::enabled) {
        build(true);
    }
}

void Loc::removeStaticShadow(const LocType& type, int shape, int rotation, int level, int x, int y, int offsetX, int offsetY) {
    const LocSite site(type, level, x, y, rotation);
    const Ref<LocEntity> built = const_cast<LocType&>(type).getStaticEntity(rotation, site.fineX, site.heights, shape, site.height, site.heightsAbove, false, nullptr, true, site.fineY);
    ShadowManager::removeObjectShadow(built->sprite, site.fineX - offsetX, site.aboveGround, site.fineY - offsetY);
}

void Loc::removeShadow() {
    if (shadow_ != nullptr) ShadowManager::removeObjectShadow(shadow_, shadowX_, shadowHeight_, shadowY_);
    shadow_ = nullptr;
    shadowTypeId_ = shadowFrame_ = -1;
}

void Loc::updateModel(int, int, int, int fineX, int fineY) {
    if (GlRenderer::enabled) build(true);
    else advance(fineX, fineY);
}

void Loc::render(int pitch, int yaw, int roll, int cameraX, int cameraY, int cameraZ, int sinPitch, int cosPitch, int64_t key, int level, Ref<ParticleSystem>) {
    if (const Ref<Entity> entity = getEntity()) entity->render(pitch, yaw, roll, cameraX, cameraY, cameraZ, sinPitch, cosPitch, key, level, nullptr);
}

int Loc::frameAfter(int frame) const {
    const int count = seq_->frames.length();
    if (++frame < count) return frame;
    frame -= seq_->replayoff;
    return frame >= 0 && frame < count ? frame : -1;
}

void Loc::advance(int soundX, int soundY) {
    if (seq_ == nullptr) return;
    const Array<int>& times = seq_->frameDelay;
    int elapsed = client::loop - frameStart_;
    if (elapsed > 100 && seq_->replayoff > 0) {
        // It wasn't on the screen for a while: without the sounds, and not every repeat.
        const int count = seq_->frames.length(), repeatFrom = count - seq_->replayoff;
        while (frame_ < repeatFrom && times[frame_] < elapsed) elapsed -= times[frame_++];
        if (frame_ >= repeatFrom) {
            int repeatTime = 0;
            for (int i = repeatFrom; i < count; i++) repeatTime += times[i];
            elapsed = modulo(elapsed, repeatTime);
        }
        nextFrame_ = frameAfter(frame_);
    }
    while (elapsed > times[frame_]) {
        SoundPlayer::playSeqSound(soundY, seq_, soundX, false, frame_);
        elapsed -= times[frame_];
        frame_ = frameAfter(frame_);
        if (frame_ == -1) {
            seq_ = nullptr;
            break;
        }
        nextFrame_ = frameAfter(frame_);
    }
    frameTime_ = elapsed;
    frameStart_ = client::loop - elapsed;
}

void Loc::startSeqOf(const LocType& type, int originalSeqId) {
    const int seqId = type.anim == -1 ? originalSeqId : type.anim;
    seq_ = seqId == -1 ? Ref<SeqType>() : SeqTypeList::get(seqId);
    if (seq_ == nullptr) return;
    if (type.allowrandomizedanimation && seq_->replayoff != -1) {
        frame_ = truncToInt(randomDouble() * seq_->frames.length());
        frameStart_ -= truncToInt(randomDouble() * seq_->frameDelay[frame_]);
    } else {
        frame_ = 0;
        frameStart_ = client::loop - 1;
    }
}

Ref<Entity> Loc::build(bool onlyIfShadowChanges) {
    const bool isUnderwater = SceneGraph::surfaceTileHeights != SceneGraph::tileHeights;
    Ref<LocType> type = LocTypeList::get(id_);
    const int originalSeqId = type->anim;
    if (type->multiLocs != nullptr) type = type->getMultiLoc();
    if (type == nullptr) {
        if (GlRenderer::enabled && !isUnderwater) removeShadow();
        return nullptr;
    }
    if (client::game != 0 && changesType_ && (seq_ == nullptr || seq_->id != type->anim)) startSeqOf(*type, originalSeqId);

    const LocSite site(*type, level_, x_, y_, rotation_);
    advance((x_ + site.width / 2) * 128, (y_ + site.length / 2) * 128);

    bool shadowChanges = !isUnderwater && type->castshadow;
    if (shadowChanges && type->id == shadowTypeId_) {
        const bool isBetweenFrames = seq_ != nullptr && (seq_->updateShadows || SeqType::applyTweening) && frame_ != nextFrame_;
        shadowChanges = (frame_ != shadowFrame_ || isBetweenFrames) && Preferences::sceneryShadowsType >= 2;
    }
    if (onlyIfShadowChanges && !shadowChanges) return nullptr;

    if (GlRenderer::enabled && shadowChanges) ShadowManager::removeObjectShadow(shadow_, shadowX_, shadowHeight_, shadowY_);
    const bool isFirstShadow = shadow_ == nullptr;
    const Ref<SoftwareIndexedSprite> reusable = isFirstShadow ? s_spareShadow : shadow_;
    const Array<Array<int>> heightsAbove = isUnderwater ? SceneGraph::surfaceTileHeights[0] : site.heightsAbove;
    const Ref<LocEntity> built = seq_ == nullptr
        ? type->getStaticEntity(rotation_, site.fineX, site.heights, shape_, site.height, heightsAbove, false, reusable, shadowChanges, site.fineY)
        : type->getAnimatedEntity(site.fineY, site.fineX, reusable, site.height, seq_, rotation_, site.heights, shadowChanges, frame_, heightsAbove, nextFrame_, shape_, frameTime_);
    if (built == nullptr) return nullptr;

    if (GlRenderer::enabled && shadowChanges) {
        const Ref<SoftwareIndexedSprite> shadow = built->sprite;
        if (isFirstShadow) s_spareShadow = shadow;
        // Its first shadow only comes when it can't be seen appearing.
        if (waitsForShadow_ && ShadowManager::isObjectInShadow(shadow, site.fineX, site.aboveGround, site.fineY)) waitsForShadow_ = false;
        if (!waitsForShadow_) {
            ShadowManager::addObjectShadow(shadow, site.fineX, site.aboveGround, site.fineY);
            shadow_ = shadow;
            shadowX_ = site.fineX;
            shadowY_ = site.fineY;
            shadowHeight_ = site.aboveGround;
            if (isFirstShadow) s_spareShadow = nullptr;
        }
        shadowTypeId_ = type->id;
        shadowFrame_ = frame_;
    }
    return built->model;
}

} // namespace rt4
