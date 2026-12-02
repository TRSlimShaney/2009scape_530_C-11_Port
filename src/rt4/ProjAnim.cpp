// rt4/ProjAnim.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ProjAnim.h"

#include <cmath>

#include "rt4/Entity.h"
#include "rt4/Model.h"
#include "rt4/ParticleSystem.h"
#include "rt4/SeqType.h"
#include "rt4/SeqTypeList.h"
#include "rt4/SpotAnimType.h"
#include "rt4/SpotAnimTypeList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ProjAnim --------------------------------------------------------------

// client!ra.<init> (IIIIIIIIIII)V
ProjAnim::ProjAnim(jint spotanimId, jint plane, jint sourceX, jint sourceY, jint sourceZ, jint firstCycle, jint lastCycle, jint elevationPitch, jint arcScale, jint targetIndex, jint baseZ) {
    this->lastCycle = lastCycle;
    this->sourceX = sourceX;
    this->targetIndex = targetIndex;
    this->spotanimId = spotanimId;
    this->currentPlane = plane;
    this->elevationPitch = elevationPitch;
    this->sourceY = sourceY;
    this->isMobile = false;
    this->baseZ = baseZ;
    this->arcScale = arcScale;
    this->firstCycle = firstCycle;
    this->sourceZ = sourceZ;
    jint seqId = SpotAnimTypeList::get(this->spotanimId)->seqId;
    if (seqId == -1) {
        this->seq = nullptr;
    } else {
        this->seq = SeqTypeList::get(seqId);
    }
}

ProjAnim::~ProjAnim() {
}

// client!ra.a (IIIII)V
void ProjAnim::updateModel(jint x, jint z, jint y, jint yaw, jint pitch) {
}

// client!ra.b (I)Lclient!ak;
jvm::Ref<Model> ProjAnim::getModel() {
    jvm::Ref<SpotAnimType> seq = SpotAnimTypeList::get(this->spotanimId);
    jvm::Ref<Model> model = seq->constructModel(this->seqNextFrame, this->seqFrame, this->frameCycle);
    if (model == nullptr) {
        return nullptr;
    } else {
        model->rotateX(this->pitch);
        return model;
    }
}

// client!ra.b (BI)V
void ProjAnim::update(jint delta) {
    this->x += this->velocityX * (jdouble)delta;
    this->y += this->velocityY * (jdouble)delta;
    this->isMobile = true;
    if (this->elevationPitch == -1) {
        this->z += this->velocityZ * (jdouble)delta;
    } else {
        this->z += (jdouble)delta * this->accelerationZ * 0.5 * (jdouble)delta + (jdouble)delta * this->velocityZ;
        this->velocityZ += this->accelerationZ * (jdouble)delta;
    }
    this->yaw = (jvm::d2i((std::atan2(this->velocityX, this->velocityY) * 325.949)) + 1024) & 0x7FF;
    this->pitch = jvm::d2i((std::atan2(this->velocityZ, this->velocity) * 325.949)) & 0x7FF;
    if (this->seq == nullptr) {
        return;
    }
    this->frameCycle += delta;
    while (true) {
        do {
            do {
                if (this->frameCycle <= this->seq->frameDelay[this->seqFrame]) {
                    return;
                }
                this->frameCycle -= this->seq->frameDelay[this->seqFrame];
                this->seqFrame++;
                if (this->seqFrame >= this->seq->frames.length()) {
                    this->seqFrame -= this->seq->replayoff;
                    if ((this->seqFrame < 0) || (this->seq->frames.length() <= this->seqFrame)) {
                        this->seqFrame = 0;
                    }
                }
                this->seqNextFrame = this->seqFrame + 1;
            } while (this->seq->frames.length() > this->seqNextFrame);
            this->seqNextFrame -= this->seq->replayoff;
        } while (this->seqNextFrame >= 0 && this->seqNextFrame < this->seq->frames.length());
        this->seqNextFrame = -1;
    }
}

// client!ra.b (IIIII)V
void ProjAnim::setTarget(jint targetY, jint cycle, jint targetZ, jint targetX) {
    jdouble remaining = 0;
    if (!this->isMobile) {
        jdouble dy = (jdouble)(targetY - this->sourceY);
        remaining = (jdouble)(targetX - this->sourceX);
        jdouble dist = std::sqrt(remaining * remaining + dy * dy);
        this->z = (jdouble)this->sourceZ;
        this->y = dy * (jdouble)this->arcScale / dist + (jdouble)this->sourceY;
        this->x = (jdouble)this->arcScale * remaining / dist + (jdouble)this->sourceX;
    }
    remaining = (jdouble)(this->lastCycle + 1 - cycle);
    this->velocityY = ((jdouble)targetY - this->y) / remaining;
    this->velocityX = ((jdouble)targetX - this->x) / remaining;
    this->velocity = std::sqrt(this->velocityY * this->velocityY + this->velocityX * this->velocityX);
    if (this->elevationPitch == -1) {
        this->velocityZ = ((jdouble)targetZ - this->z) / remaining;
    } else {
        if (!this->isMobile) {
            this->velocityZ = -this->velocity * std::tan((jdouble)this->elevationPitch * 0.02454369);
        }
        this->accelerationZ = ((jdouble)targetZ - this->z - this->velocityZ * remaining) * 2.0 / (remaining * remaining);
    }
}

// client!ra.a (IIIIIIIIJILclient!ga;)V
void ProjAnim::render(jint orientation, jint sinPitch, jint cosPitch, jint sinYaw, jint cosYaw, jint x, jint z, jint y, jlong key, jint bitset, jvm::Ref<ParticleSystem> particles) {
    jvm::Ref<Model> model = this->getModel();
    if (model != nullptr) {
        model->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, this->particleSystem);
        this->minY = model->getMinY();
    }
}

// client!ra.b ()I
jint ProjAnim::getMinY() {
    return this->minY;
}


} // namespace rt4
