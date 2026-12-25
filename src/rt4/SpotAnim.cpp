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

SpotAnim::SpotAnim(int spotAnimTypeId, int plane, int posX, int posY, int z, int startLoop, int duration) {
    this->posY = posY;
    this->posX = posX;
    this->plane = plane;
    endLoop = duration + startLoop;
    this->spotAnimTypeId = spotAnimTypeId;
    this->z = z;
    int seqId = SpotAnimTypeList::get(this->spotAnimTypeId)->seqId;
    if (seqId == -1) {
        finished = true;
    } else {
        finished = false;
        seq = SeqTypeList::get(seqId);
    }
}

SpotAnim::~SpotAnim() {
}

jvm::Ref<Model> SpotAnim::getModel() {
    jvm::Ref<SpotAnimType> type = SpotAnimTypeList::get(spotAnimTypeId);
    jvm::Ref<Model> model;
    if (finished) {
        model = type->constructModel(-1, -1, 0);
    } else {
        model = type->constructModel(seqNextFrame, seqFrame, frameClock);
    }
    return model;
}

int SpotAnim::getMinY() {
    return minY;
}

void SpotAnim::render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, jvm::Ref<ParticleSystem> particles) {
    jvm::Ref<Model> model = getModel();
    if (model != nullptr) {
        model->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, particleSystem);
        minY = model->getMinY();
    }
}

void SpotAnim::advanceAnimation(int delta) {
    if (finished) {
        return;
    }
    frameClock += delta;
    while (frameClock > seq->frameDelay[seqFrame]) {
        frameClock -= seq->frameDelay[seqFrame];
        seqFrame++;
        if (seq->frames.length() <= seqFrame) {
            finished = true;
            break;
        }
    }
}

void SpotAnim::updateModel(int x, int z, int y, int yaw, int pitch) {
}

} // namespace rt4
