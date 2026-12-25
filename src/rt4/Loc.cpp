#include "rt4/Loc.h"

#include "rt4/Entity.h"
#include "rt4/GlRenderer.h"
#include "rt4/LocEntity.h"
#include "rt4/LocType.h"
#include "rt4/LocTypeList.h"
#include "rt4/ParticleSystem.h"
#include "rt4/Preferences.h"
#include "rt4/SceneGraph.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/ShadowManager.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/SoundPlayer.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> Loc::LAYERS;
jvm::Ref<SoftwareIndexedSprite> Loc::sprite1;

Loc::Loc(int locId, int shape, int orientation, int level, int tileX, int tileY, int seqId, bool randomizeAnim, jvm::Ref<Entity> previous) {
    this->level = level;
    this->orientation = orientation;
    this->tileX = tileX;
    this->shape = shape;
    this->locId = locId;
    this->tileY = tileY;
    jvm::Ref<LocType> locType;
    if (GlRenderer::enabled && previous != nullptr) {
        if (jvm::instanceOf<Loc>(previous)) {
            (jvm::jcast<Loc>(previous))->resetShadow();
        } else {
            locType = LocTypeList::get(this->locId);
            if (locType->multiLocs != nullptr) {
                locType = locType->getMultiLoc();
            }
            if (locType != nullptr) {
                buildStaticShadow(locType, 0, this->orientation, 0, this->shape, this->tileX, this->tileY, this->level);
            }
        }
    }
    if (seqId != -1) {
        seq = SeqTypeList::get(seqId);
        seqFrame = 0;
        if (seq->frames.length() <= 1) {
            seqNextFrame = 0;
        } else {
            seqNextFrame = 1;
        }
        seqFrameProgress = 1;
        seqStartLoop = client::loop - 1;
        if (seq->exactmove == 0 && previous != nullptr && jvm::instanceOf<Loc>(previous)) {
            jvm::Ref<Loc> prevLoc = jvm::jcast<Loc>(previous);
            if (seq == prevLoc->seq) {
                seqFrame = prevLoc->seqFrame;
                seqStartLoop = prevLoc->seqStartLoop;
                seqFrameProgress = prevLoc->seqFrameProgress;
                seqNextFrame = prevLoc->seqNextFrame;
                return;
            }
        }
        if (randomizeAnim && seq->replayoff != -1) {
            seqFrame = jvm::d2i((jvm::mathRandom() * (double)seq->frames.length()));
            seqNextFrame = seqFrame + 1;
            if (seqNextFrame >= seq->frames.length()) {
                seqNextFrame -= seq->replayoff;
                if ((seqNextFrame < 0) || (seqNextFrame >= seq->frames.length())) {
                    seqNextFrame = -1;
                }
            }
            seqFrameProgress = jvm::d2i((jvm::mathRandom() * (double)seq->frameDelay[seqFrame])) + 1;
            seqStartLoop = client::loop - seqFrameProgress;
        }
    }
    if (GlRenderer::enabled && previous != nullptr) {
        getOrBuildEntity(true);
    }
    if (previous == nullptr) {
        locType = LocTypeList::get(this->locId);
        if (locType->multiLocs != nullptr) {
            hasMultiLoc = true;
        }
    }
}

Loc::~Loc() {
    Loc::finalize();   // Java ran finalize() when the object became unreachable
}

void Loc::buildStaticShadow(jvm::Ref<LocType> locType, int offsetY, int orientation, int offsetX, int shape, int tileX, int tileY, int level) {
    int effectiveOrientation = orientation & 0x3;
    int effectiveWidth = 0;
    int effectiveLength = 0;
    if ((effectiveOrientation == 1) || (effectiveOrientation == 3)) {
        effectiveWidth = locType->length;
        effectiveLength = locType->width;
    } else {
        effectiveLength = locType->length;
        effectiveWidth = locType->width;
    }
    int sampleY2 = 0;
    int sampleY1 = 0;
    if (tileY + effectiveLength > 104) {
        sampleY1 = tileY + 1;
        sampleY2 = tileY;
    } else {
        sampleY2 = tileY + (effectiveLength >> 1);
        sampleY1 = tileY + ((effectiveLength + 1) >> 1);
    }
    int centerFineX = (tileX << 7) + (effectiveWidth << 6);
    int centerFineY = (tileY << 7) + (effectiveLength << 6);
    int sampleX1 = 0;
    int sampleX2 = 0;
    if (tileX + effectiveWidth > 104) {
        sampleX1 = tileX;
        sampleX2 = tileX + 1;
    } else {
        sampleX1 = tileX + (effectiveWidth >> 1);
        sampleX2 = ((effectiveWidth + 1) >> 1) + tileX;
    }
    jvm::JArray<jvm::JArray<int> > heightmap = SceneGraph::tileHeights[level];
    int elevation = 0;
    int avgHeight = (heightmap[sampleX1][sampleY1] + heightmap[sampleX1][sampleY2] + heightmap[sampleX2][sampleY2] + heightmap[sampleX2][sampleY1]) >> 2;
    jvm::JArray<jvm::JArray<int> > groundHeightmap;
    if (level != 0) {
        groundHeightmap = SceneGraph::tileHeights[0];
        elevation = avgHeight - ((groundHeightmap[sampleX1][sampleY1] + groundHeightmap[sampleX2][sampleY2] + groundHeightmap[sampleX1][sampleY2] + groundHeightmap[sampleX2][sampleY1]) >> 2);
    }
    groundHeightmap = nullptr;
    if (level < 3) {
        groundHeightmap = SceneGraph::tileHeights[level + 1];
    }
    jvm::Ref<LocEntity> locEntity = locType->getStaticEntity(orientation, centerFineX, heightmap, shape, avgHeight, groundHeightmap, false, nullptr, true, centerFineY);
    ShadowManager::removeObjectShadow(locEntity->sprite, centerFineX - offsetX, elevation, centerFineY - offsetY);
}

void Loc::updateModel(int pitch, int yaw, int roll, int centerFineX, int centerFineY) {
    if (GlRenderer::enabled) {
        getOrBuildEntity(true);
    } else {
        advanceAnimation(centerFineY, centerFineX);
    }
}

void Loc::render(int pitch, int yaw, int roll, int cameraX, int cameraY, int cameraZ, int sinPitch, int cosPitch, int64_t uid, int key, jvm::Ref<ParticleSystem> particleSystem) {
    jvm::Ref<Entity> entity = getEntity();
    if (entity != nullptr) {
        entity->render(pitch, yaw, roll, cameraX, cameraY, cameraZ, sinPitch, cosPitch, uid, key, particles);
    }
}

void Loc::resetShadow() {
    if (sprite2 != nullptr) {
        ShadowManager::removeObjectShadow(sprite2, shadowX, shadowElevation, shadowY);
    }
    lastLocTypeId = -1;
    lastSeqFrame = -1;
    sprite2 = nullptr;
}

void Loc::finalize() {
}

void Loc::advanceAnimation(int soundFineY, int soundFineX) {
    if (seq == nullptr) {
        return;
    }
    int elapsed = client::loop - seqStartLoop;
    if (elapsed > 100 && seq->replayoff > 0) {
        int replayStart = seq->frames.length() - seq->replayoff;
        while (seqFrame < replayStart && seq->frameDelay[seqFrame] < elapsed) {
            elapsed -= seq->frameDelay[seqFrame];
            seqFrame++;
        }
        if (seqFrame >= replayStart) {
            int replayDuration = 0;
            for (int i = replayStart; i < seq->frames.length(); i++) {
                replayDuration += seq->frameDelay[i];
            }
            elapsed = jvm::irem(elapsed, replayDuration);
        }
        seqNextFrame = seqFrame + 1;
        if (seqNextFrame >= seq->frames.length()) {
            seqNextFrame -= seq->replayoff;
            if ((seqNextFrame < 0) || (seq->frames.length() <= seqNextFrame)) {
                seqNextFrame = -1;
            }
        }
    }
    while (elapsed > seq->frameDelay[seqFrame]) {
        SoundPlayer::playSeqSound(soundFineY, seq, soundFineX, false, seqFrame);
        elapsed -= seq->frameDelay[seqFrame];
        seqFrame++;
        if (seq->frames.length() <= seqFrame) {
            seqFrame -= seq->replayoff;
            if ((seqFrame < 0) || (seq->frames.length() <= seqFrame)) {
                seq = nullptr;
                break;
            }
        }
        seqNextFrame = seqFrame + 1;
        if (seq->frames.length() <= seqNextFrame) {
            seqNextFrame -= seq->replayoff;
            if ((seqNextFrame < 0) || (seqNextFrame >= seq->frames.length())) {
                seqNextFrame = -1;
            }
        }
    }
    seqFrameProgress = elapsed;
    seqStartLoop = client::loop - elapsed;
}

jvm::Ref<Entity> Loc::getOrBuildEntity(bool updateShadow) {
    bool isUnderwater = SceneGraph::surfaceTileHeights != SceneGraph::tileHeights;
    jvm::Ref<LocType> locType = LocTypeList::get(locId);
    int originalAnim = locType->anim;
    if (locType->multiLocs != nullptr) {
        locType = locType->getMultiLoc();
    }
    if (locType == nullptr) {
        if (GlRenderer::enabled && !isUnderwater) {
            resetShadow();
        }
        return nullptr;
    }
    int animId = 0;
    if (client::game != 0 && hasMultiLoc && ((seq == nullptr) || (seq != nullptr && seq->id != locType->anim))) {
        animId = locType->anim;
        if (locType->anim == -1) {
            animId = originalAnim;
        }
        if (animId == -1) {
            seq = nullptr;
        } else {
            seq = SeqTypeList::get(animId);
        }
        if (seq != nullptr) {
            if (locType->allowrandomizedanimation && seq->replayoff != -1) {
                seqFrame = jvm::d2i((jvm::mathRandom() * (double)seq->frames.length()));
                seqStartLoop -= jvm::d2i((jvm::mathRandom() * (double)seq->frameDelay[seqFrame]));
            } else {
                seqFrame = 0;
                seqStartLoop = client::loop - 1;
            }
        }
    }
    animId = orientation & 0x3;
    int effectiveWidth = 0;
    int effectiveLength = 0;
    if ((animId == 1) || (animId == 3)) {
        effectiveLength = locType->width;
        effectiveWidth = locType->length;
    } else {
        effectiveWidth = locType->width;
        effectiveLength = locType->length;
    }
    int sampleX2 = tileX + ((effectiveWidth + 1) >> 1);
    int sampleX1 = (effectiveWidth >> 1) + tileX;
    int sampleY1 = (effectiveLength >> 1) + tileY;
    int sampleY2 = ((effectiveLength + 1) >> 1) + tileY;
    advanceAnimation(sampleY1 * 128, sampleX1 * 128);
    bool needsShadowUpdate = !isUnderwater && locType->castshadow && ((locType->id != lastLocTypeId) || (((seqFrame != lastSeqFrame) || (seq != nullptr && (seq->updateShadows || SeqType::applyTweening) && seqFrame != seqNextFrame)) && Preferences::sceneryShadowsType >= 2));
    if (updateShadow && !needsShadowUpdate) {
        return nullptr;
    }
    jvm::JArray<jvm::JArray<int> > heightmap = SceneGraph::tileHeights[level];
    int avgHeight = (heightmap[sampleX2][sampleY2] + heightmap[sampleX1][sampleY2] + heightmap[sampleX1][sampleY1] + heightmap[sampleX2][sampleY1]) >> 2;
    int centerFineX = (effectiveWidth << 6) + (tileX << 7);
    int centerFineY = (effectiveLength << 6) + (tileY << 7);
    jvm::JArray<jvm::JArray<int> > aboveHeightmap = nullptr;
    if (isUnderwater) {
        aboveHeightmap = SceneGraph::surfaceTileHeights[0];
    } else if (level < 3) {
        aboveHeightmap = SceneGraph::tileHeights[level + 1];
    }
    if (GlRenderer::enabled && needsShadowUpdate) {
        ShadowManager::removeObjectShadow(sprite2, shadowX, shadowElevation, shadowY);
    }
    bool isNewShadow = sprite2 == nullptr;
    jvm::Ref<LocEntity> locEntity;
    if (seq == nullptr) {
        locEntity = locType->getStaticEntity(orientation, centerFineX, heightmap, shape, avgHeight, aboveHeightmap, false, isNewShadow ? sprite1 : sprite2, needsShadowUpdate, centerFineY);
    } else {
        locEntity = locType->getAnimatedEntity(centerFineY, centerFineX, isNewShadow ? sprite1 : sprite2, avgHeight, seq, orientation, heightmap, needsShadowUpdate, seqFrame, aboveHeightmap, seqNextFrame, shape, seqFrameProgress);
    }
    if (locEntity == nullptr) {
        return nullptr;
    }
    if (GlRenderer::enabled && needsShadowUpdate) {
        if (isNewShadow) {
            sprite1 = locEntity->sprite;
        }
        int elevation = 0;
        if (level != 0) {
            jvm::JArray<jvm::JArray<int> > groundHeightmap = SceneGraph::tileHeights[0];
            elevation = avgHeight - ((groundHeightmap[sampleX2][sampleY1] + groundHeightmap[sampleX1][sampleY1] + groundHeightmap[sampleX1][sampleY2] + groundHeightmap[sampleX2][sampleY2]) >> 2);
        }
        jvm::Ref<SoftwareIndexedSprite> shadowSprite = locEntity->sprite;
        if (shadowDirty && ShadowManager::isObjectInShadow(shadowSprite, centerFineX, elevation, centerFineY)) {
            shadowDirty = false;
        }
        if (!shadowDirty) {
            ShadowManager::addObjectShadow(shadowSprite, centerFineX, elevation, centerFineY);
            sprite2 = shadowSprite;
            shadowY = centerFineY;
            if (isNewShadow) {
                sprite1 = nullptr;
            }
            shadowElevation = elevation;
            shadowX = centerFineX;
        }
        lastLocTypeId = locType->id;
        lastSeqFrame = seqFrame;
    }
    return locEntity->model;
}

jvm::Ref<Entity> Loc::getEntity() {
    return getOrBuildEntity(false);
}

int Loc::getMinY() {
    return MIN_Y;
}

// static initializers, in Java's textual order
void Loc::clinit() {
    LAYERS = jvm::JArray<int>{0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3};
}

} // namespace rt4
