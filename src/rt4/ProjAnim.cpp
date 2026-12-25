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

ProjAnim::ProjAnim(int spotanimId, int plane, int sourceX, int sourceY, int sourceZ, int firstCycle, int lastCycle, int elevationPitch, int arcScale, int targetIndex, int baseZ) {
    this->lastCycle = lastCycle;
    this->sourceX = sourceX;
    this->targetIndex = targetIndex;
    this->spotanimId = spotanimId;
    currentPlane = plane;
    this->elevationPitch = elevationPitch;
    this->sourceY = sourceY;
    isMobile = false;
    this->baseZ = baseZ;
    this->arcScale = arcScale;
    this->firstCycle = firstCycle;
    this->sourceZ = sourceZ;
    int seqId = SpotAnimTypeList::get(this->spotanimId)->seqId;
    if (seqId == -1) {
        seq = nullptr;
    } else {
        seq = SeqTypeList::get(seqId);
    }
}

ProjAnim::~ProjAnim() {
}

void ProjAnim::updateModel(int x, int z, int y, int yaw, int pitch) {
}

jvm::Ref<Model> ProjAnim::getModel() {
    jvm::Ref<SpotAnimType> seq = SpotAnimTypeList::get(spotanimId);
    jvm::Ref<Model> model = seq->constructModel(seqNextFrame, seqFrame, frameCycle);
    if (model == nullptr) {
        return nullptr;
    } else {
        model->rotateX(pitch);
        return model;
    }
}

void ProjAnim::update(int delta) {
    x += velocityX * (double)delta;
    y += velocityY * (double)delta;
    isMobile = true;
    if (elevationPitch == -1) {
        z += velocityZ * (double)delta;
    } else {
        z += (double)delta * accelerationZ * 0.5 * (double)delta + (double)delta * velocityZ;
        velocityZ += accelerationZ * (double)delta;
    }
    yaw = (jvm::d2i((std::atan2(velocityX, velocityY) * 325.949)) + 1024) & 0x7FF;
    pitch = jvm::d2i((std::atan2(velocityZ, velocity) * 325.949)) & 0x7FF;
    if (seq == nullptr) {
        return;
    }
    frameCycle += delta;
    while (true) {
        do {
            do {
                if (frameCycle <= seq->frameDelay[seqFrame]) {
                    return;
                }
                frameCycle -= seq->frameDelay[seqFrame];
                seqFrame++;
                if (seqFrame >= seq->frames.length()) {
                    seqFrame -= seq->replayoff;
                    if ((seqFrame < 0) || (seq->frames.length() <= seqFrame)) {
                        seqFrame = 0;
                    }
                }
                seqNextFrame = seqFrame + 1;
            } while (seq->frames.length() > seqNextFrame);
            seqNextFrame -= seq->replayoff;
        } while (seqNextFrame >= 0 && seqNextFrame < seq->frames.length());
        seqNextFrame = -1;
    }
}

void ProjAnim::setTarget(int targetY, int cycle, int targetZ, int targetX) {
    double remaining = 0;
    if (!isMobile) {
        double dy = (double)(targetY - sourceY);
        remaining = (double)(targetX - sourceX);
        double dist = std::sqrt(remaining * remaining + dy * dy);
        z = (double)sourceZ;
        y = dy * (double)arcScale / dist + (double)sourceY;
        x = (double)arcScale * remaining / dist + (double)sourceX;
    }
    remaining = (double)(lastCycle + 1 - cycle);
    velocityY = ((double)targetY - y) / remaining;
    velocityX = ((double)targetX - x) / remaining;
    velocity = std::sqrt(velocityY * velocityY + velocityX * velocityX);
    if (elevationPitch == -1) {
        velocityZ = ((double)targetZ - z) / remaining;
    } else {
        if (!isMobile) {
            velocityZ = -velocity * std::tan((double)elevationPitch * 0.02454369);
        }
        accelerationZ = ((double)targetZ - z - velocityZ * remaining) * 2.0 / (remaining * remaining);
    }
}

void ProjAnim::render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, jvm::Ref<ParticleSystem> particles) {
    jvm::Ref<Model> model = getModel();
    if (model != nullptr) {
        model->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, particleSystem);
        minY = model->getMinY();
    }
}

int ProjAnim::getMinY() {
    return minY;
}

} // namespace rt4
