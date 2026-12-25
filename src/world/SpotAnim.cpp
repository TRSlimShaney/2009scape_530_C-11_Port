#include "world/SpotAnim.h"

#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "config/SpotAnimType.h"
#include "config/SpotAnimTypeList.h"
#include "graphics/Model.h"
#include "world/Entity.h"
#include "world/ParticleSystem.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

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

SpotAnim::~SpotAnim() = default;

Ref<Model> SpotAnim::getModel() {
    Ref<SpotAnimType> type = SpotAnimTypeList::get(spotAnimTypeId);
    Ref<Model> model;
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

void SpotAnim::render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, Ref<ParticleSystem> particles) {
    Ref<Model> model = getModel();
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
