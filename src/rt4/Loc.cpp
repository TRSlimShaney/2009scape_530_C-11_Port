// rt4/Loc.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Loc -------------------------------------------------------------------

jvm::JArray<jint> Loc::LAYERS;
jvm::Ref<SoftwareIndexedSprite> Loc::sprite1;

// client!dc.<init> (IIIIIIIZLclient!th;)V
Loc::Loc(jint locId, jint shape, jint orientation, jint level, jint tileX, jint tileY, jint seqId, jboolean randomizeAnim, jvm::Ref<Entity> previous) {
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
                Loc::buildStaticShadow(locType, 0, this->orientation, 0, this->shape, this->tileX, this->tileY, this->level);
            }
        }
    }
    if (seqId != -1) {
        this->seq = SeqTypeList::get(seqId);
        this->seqFrame = 0;
        if (this->seq->frames.length() <= 1) {
            this->seqNextFrame = 0;
        } else {
            this->seqNextFrame = 1;
        }
        this->seqFrameProgress = 1;
        this->seqStartLoop = client::loop - 1;
        if (this->seq->exactmove == 0 && previous != nullptr && jvm::instanceOf<Loc>(previous)) {
            jvm::Ref<Loc> prevLoc = jvm::jcast<Loc>(previous);
            if (this->seq == prevLoc->seq) {
                this->seqFrame = prevLoc->seqFrame;
                this->seqStartLoop = prevLoc->seqStartLoop;
                this->seqFrameProgress = prevLoc->seqFrameProgress;
                this->seqNextFrame = prevLoc->seqNextFrame;
                return;
            }
        }
        if (randomizeAnim && this->seq->replayoff != -1) {
            this->seqFrame = jvm::d2i((jvm::mathRandom() * (jdouble)this->seq->frames.length()));
            this->seqNextFrame = this->seqFrame + 1;
            if (this->seqNextFrame >= this->seq->frames.length()) {
                this->seqNextFrame -= this->seq->replayoff;
                if ((this->seqNextFrame < 0) || (this->seqNextFrame >= this->seq->frames.length())) {
                    this->seqNextFrame = -1;
                }
            }
            this->seqFrameProgress = jvm::d2i((jvm::mathRandom() * (jdouble)this->seq->frameDelay[this->seqFrame])) + 1;
            this->seqStartLoop = client::loop - this->seqFrameProgress;
        }
    }
    if (GlRenderer::enabled && previous != nullptr) {
        this->getOrBuildEntity(true);
    }
    if (previous == nullptr) {
        locType = LocTypeList::get(this->locId);
        if (locType->multiLocs != nullptr) {
            this->hasMultiLoc = true;
        }
    }
}

Loc::~Loc() {
    Loc::finalize();   // Java ran finalize() when the object became unreachable
}

// client!al.a (Lclient!pb;BIIIIIII)V
void Loc::buildStaticShadow(jvm::Ref<LocType> locType, jint offsetY, jint orientation, jint offsetX, jint shape, jint tileX, jint tileY, jint level) {
    jint effectiveOrientation = orientation & 0x3;
    jint effectiveWidth = 0;
    jint effectiveLength = 0;
    if ((effectiveOrientation == 1) || (effectiveOrientation == 3)) {
        effectiveWidth = locType->length;
        effectiveLength = locType->width;
    } else {
        effectiveLength = locType->length;
        effectiveWidth = locType->width;
    }
    jint sampleY2 = 0;
    jint sampleY1 = 0;
    if (tileY + effectiveLength > 104) {
        sampleY1 = tileY + 1;
        sampleY2 = tileY;
    } else {
        sampleY2 = tileY + (effectiveLength >> 1);
        sampleY1 = tileY + ((effectiveLength + 1) >> 1);
    }
    jint centerFineX = (tileX << 7) + (effectiveWidth << 6);
    jint centerFineY = (tileY << 7) + (effectiveLength << 6);
    jint sampleX1 = 0;
    jint sampleX2 = 0;
    if (tileX + effectiveWidth > 104) {
        sampleX1 = tileX;
        sampleX2 = tileX + 1;
    } else {
        sampleX1 = tileX + (effectiveWidth >> 1);
        sampleX2 = ((effectiveWidth + 1) >> 1) + tileX;
    }
    jvm::JArray<jvm::JArray<jint> > heightmap = SceneGraph::tileHeights[level];
    jint elevation = 0;
    jint avgHeight = (heightmap[sampleX1][sampleY1] + heightmap[sampleX1][sampleY2] + heightmap[sampleX2][sampleY2] + heightmap[sampleX2][sampleY1]) >> 2;
    jvm::JArray<jvm::JArray<jint> > groundHeightmap;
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

// client!dc.a (IIIII)V
void Loc::updateModel(jint pitch, jint yaw, jint roll, jint centerFineX, jint centerFineY) {
    if (GlRenderer::enabled) {
        this->getOrBuildEntity(true);
    } else {
        this->advanceAnimation(centerFineY, centerFineX);
    }
}

// client!dc.a (IIIIIIIIJILclient!ga;)V
void Loc::render(jint pitch, jint yaw, jint roll, jint cameraX, jint cameraY, jint cameraZ, jint sinPitch, jint cosPitch, jlong uid, jint key, jvm::Ref<ParticleSystem> particleSystem) {
    jvm::Ref<Entity> entity = this->getEntity();
    if (entity != nullptr) {
        entity->render(pitch, yaw, roll, cameraX, cameraY, cameraZ, sinPitch, cosPitch, uid, key, this->particles);
    }
}

// client!dc.c (I)V
void Loc::resetShadow() {
    if (this->sprite2 != nullptr) {
        ShadowManager::removeObjectShadow(this->sprite2, this->shadowX, this->shadowElevation, this->shadowY);
    }
    this->lastLocTypeId = -1;
    this->lastSeqFrame = -1;
    this->sprite2 = nullptr;
}

// client!dc.finalize ()V
void Loc::finalize() {
}

// client!dc.b (III)V
void Loc::advanceAnimation(jint soundFineY, jint soundFineX) {
    if (this->seq == nullptr) {
        return;
    }
    jint elapsed = client::loop - this->seqStartLoop;
    if (elapsed > 100 && this->seq->replayoff > 0) {
        jint replayStart = this->seq->frames.length() - this->seq->replayoff;
        while (this->seqFrame < replayStart && this->seq->frameDelay[this->seqFrame] < elapsed) {
            elapsed -= this->seq->frameDelay[this->seqFrame];
            this->seqFrame++;
        }
        if (this->seqFrame >= replayStart) {
            jint replayDuration = 0;
            for (jint i = replayStart; i < this->seq->frames.length(); i++) {
                replayDuration += this->seq->frameDelay[i];
            }
            elapsed = jvm::irem(elapsed, replayDuration);
        }
        this->seqNextFrame = this->seqFrame + 1;
        if (this->seqNextFrame >= this->seq->frames.length()) {
            this->seqNextFrame -= this->seq->replayoff;
            if ((this->seqNextFrame < 0) || (this->seq->frames.length() <= this->seqNextFrame)) {
                this->seqNextFrame = -1;
            }
        }
    }
    while (elapsed > this->seq->frameDelay[this->seqFrame]) {
        SoundPlayer::playSeqSound(soundFineY, this->seq, soundFineX, false, this->seqFrame);
        elapsed -= this->seq->frameDelay[this->seqFrame];
        this->seqFrame++;
        if (this->seq->frames.length() <= this->seqFrame) {
            this->seqFrame -= this->seq->replayoff;
            if ((this->seqFrame < 0) || (this->seq->frames.length() <= this->seqFrame)) {
                this->seq = nullptr;
                break;
            }
        }
        this->seqNextFrame = this->seqFrame + 1;
        if (this->seq->frames.length() <= this->seqNextFrame) {
            this->seqNextFrame -= this->seq->replayoff;
            if ((this->seqNextFrame < 0) || (this->seqNextFrame >= this->seq->frames.length())) {
                this->seqNextFrame = -1;
            }
        }
    }
    this->seqFrameProgress = elapsed;
    this->seqStartLoop = client::loop - elapsed;
}

// client!dc.a (ZI)Lclient!th;
jvm::Ref<Entity> Loc::getOrBuildEntity(jboolean updateShadow) {
    jboolean isUnderwater = SceneGraph::surfaceTileHeights != SceneGraph::tileHeights;
    jvm::Ref<LocType> locType = LocTypeList::get(this->locId);
    jint originalAnim = locType->anim;
    if (locType->multiLocs != nullptr) {
        locType = locType->getMultiLoc();
    }
    if (locType == nullptr) {
        if (GlRenderer::enabled && !isUnderwater) {
            this->resetShadow();
        }
        return nullptr;
    }
    jint animId = 0;
    if (client::game != 0 && this->hasMultiLoc && ((this->seq == nullptr) || (this->seq != nullptr && this->seq->id != locType->anim))) {
        animId = locType->anim;
        if (locType->anim == -1) {
            animId = originalAnim;
        }
        if (animId == -1) {
            this->seq = nullptr;
        } else {
            this->seq = SeqTypeList::get(animId);
        }
        if (this->seq != nullptr) {
            if (locType->allowrandomizedanimation && this->seq->replayoff != -1) {
                this->seqFrame = jvm::d2i((jvm::mathRandom() * (jdouble)this->seq->frames.length()));
                this->seqStartLoop -= jvm::d2i((jvm::mathRandom() * (jdouble)this->seq->frameDelay[this->seqFrame]));
            } else {
                this->seqFrame = 0;
                this->seqStartLoop = client::loop - 1;
            }
        }
    }
    animId = this->orientation & 0x3;
    jint effectiveWidth = 0;
    jint effectiveLength = 0;
    if ((animId == 1) || (animId == 3)) {
        effectiveLength = locType->width;
        effectiveWidth = locType->length;
    } else {
        effectiveWidth = locType->width;
        effectiveLength = locType->length;
    }
    jint sampleX2 = this->tileX + ((effectiveWidth + 1) >> 1);
    jint sampleX1 = (effectiveWidth >> 1) + this->tileX;
    jint sampleY1 = (effectiveLength >> 1) + this->tileY;
    jint sampleY2 = ((effectiveLength + 1) >> 1) + this->tileY;
    this->advanceAnimation(sampleY1 * 128, sampleX1 * 128);
    jboolean needsShadowUpdate = !isUnderwater && locType->castshadow && ((locType->id != this->lastLocTypeId) || (((this->seqFrame != this->lastSeqFrame) || (this->seq != nullptr && (this->seq->updateShadows || SeqType::applyTweening) && this->seqFrame != this->seqNextFrame)) && Preferences::sceneryShadowsType >= 2));
    if (updateShadow && !needsShadowUpdate) {
        return nullptr;
    }
    jvm::JArray<jvm::JArray<jint> > heightmap = SceneGraph::tileHeights[this->level];
    jint avgHeight = (heightmap[sampleX2][sampleY2] + heightmap[sampleX1][sampleY2] + heightmap[sampleX1][sampleY1] + heightmap[sampleX2][sampleY1]) >> 2;
    jint centerFineX = (effectiveWidth << 6) + (this->tileX << 7);
    jint centerFineY = (effectiveLength << 6) + (this->tileY << 7);
    jvm::JArray<jvm::JArray<jint> > aboveHeightmap = nullptr;
    if (isUnderwater) {
        aboveHeightmap = SceneGraph::surfaceTileHeights[0];
    } else if (this->level < 3) {
        aboveHeightmap = SceneGraph::tileHeights[this->level + 1];
    }
    if (GlRenderer::enabled && needsShadowUpdate) {
        ShadowManager::removeObjectShadow(this->sprite2, this->shadowX, this->shadowElevation, this->shadowY);
    }
    jboolean isNewShadow = this->sprite2 == nullptr;
    jvm::Ref<LocEntity> locEntity;
    if (this->seq == nullptr) {
        locEntity = locType->getStaticEntity(this->orientation, centerFineX, heightmap, this->shape, avgHeight, aboveHeightmap, false, isNewShadow ? Loc::sprite1 : this->sprite2, needsShadowUpdate, centerFineY);
    } else {
        locEntity = locType->getAnimatedEntity(centerFineY, centerFineX, isNewShadow ? Loc::sprite1 : this->sprite2, avgHeight, this->seq, this->orientation, heightmap, needsShadowUpdate, this->seqFrame, aboveHeightmap, this->seqNextFrame, this->shape, this->seqFrameProgress);
    }
    if (locEntity == nullptr) {
        return nullptr;
    }
    if (GlRenderer::enabled && needsShadowUpdate) {
        if (isNewShadow) {
            Loc::sprite1 = locEntity->sprite;
        }
        jint elevation = 0;
        if (this->level != 0) {
            jvm::JArray<jvm::JArray<jint> > groundHeightmap = SceneGraph::tileHeights[0];
            elevation = avgHeight - ((groundHeightmap[sampleX2][sampleY1] + groundHeightmap[sampleX1][sampleY1] + groundHeightmap[sampleX1][sampleY2] + groundHeightmap[sampleX2][sampleY2]) >> 2);
        }
        jvm::Ref<SoftwareIndexedSprite> shadowSprite = locEntity->sprite;
        if (this->shadowDirty && ShadowManager::isObjectInShadow(shadowSprite, centerFineX, elevation, centerFineY)) {
            this->shadowDirty = false;
        }
        if (!this->shadowDirty) {
            ShadowManager::addObjectShadow(shadowSprite, centerFineX, elevation, centerFineY);
            this->sprite2 = shadowSprite;
            this->shadowY = centerFineY;
            if (isNewShadow) {
                Loc::sprite1 = nullptr;
            }
            this->shadowElevation = elevation;
            this->shadowX = centerFineX;
        }
        this->lastLocTypeId = locType->id;
        this->lastSeqFrame = this->seqFrame;
    }
    return locEntity->model;
}

// client!dc.d (I)Lclient!th;
jvm::Ref<Entity> Loc::getEntity() {
    return this->getOrBuildEntity(false);
}

// client!dc.b ()I
jint Loc::getMinY() {
    return this->MIN_Y;
}

// static initializers, in Java's textual order
void Loc::clinit() {
    LAYERS = jvm::JArray<jint>{0, 0, 0, 0, 1, 1, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 3};
}


} // namespace rt4
