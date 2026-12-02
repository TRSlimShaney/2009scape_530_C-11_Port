// rt4/SpotAnim.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SpotAnim.h"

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

// ---- SpotAnim --------------------------------------------------------------

// client!bh.<init> (IIIIIII)V
SpotAnim::SpotAnim(jint spotAnimTypeId, jint plane, jint posX, jint posY, jint z, jint startLoop, jint duration) {
    this->posY = posY;
    this->posX = posX;
    this->plane = plane;
    this->endLoop = duration + startLoop;
    this->spotAnimTypeId = spotAnimTypeId;
    this->z = z;
    jint seqId = SpotAnimTypeList::get(this->spotAnimTypeId)->seqId;
    if (seqId == -1) {
        this->finished = true;
    } else {
        this->finished = false;
        this->seq = SeqTypeList::get(seqId);
    }
}

SpotAnim::~SpotAnim() {
}

// client!bh.b (Z)Lclient!ak;
jvm::Ref<Model> SpotAnim::getModel() {
    jvm::Ref<SpotAnimType> type = SpotAnimTypeList::get(this->spotAnimTypeId);
    jvm::Ref<Model> model;
    if (this->finished) {
        model = type->constructModel(-1, -1, 0);
    } else {
        model = type->constructModel(this->seqNextFrame, this->seqFrame, this->frameClock);
    }
    return model;
}

// client!bh.b ()I
jint SpotAnim::getMinY() {
    return this->minY;
}

// client!bh.a (IIIIIIIIJILclient!ga;)V
void SpotAnim::render(jint orientation, jint sinPitch, jint cosPitch, jint sinYaw, jint cosYaw, jint x, jint z, jint y, jlong key, jint bitset, jvm::Ref<ParticleSystem> particles) {
    jvm::Ref<Model> model = this->getModel();
    if (model != nullptr) {
        model->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, this->particleSystem);
        this->minY = model->getMinY();
    }
}

// client!bh.a (ZI)V
void SpotAnim::advanceAnimation(jint delta) {
    if (this->finished) {
        return;
    }
    this->frameClock += delta;
    while (this->frameClock > this->seq->frameDelay[this->seqFrame]) {
        this->frameClock -= this->seq->frameDelay[this->seqFrame];
        this->seqFrame++;
        if (this->seq->frames.length() <= this->seqFrame) {
            this->finished = true;
            break;
        }
    }
}

// client!bh.a (IIIII)V
void SpotAnim::updateModel(jint x, jint z, jint y, jint yaw, jint pitch) {
}


} // namespace rt4
