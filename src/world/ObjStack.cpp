#include "world/ObjStack.h"

#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/SeqType.h"
#include "graphics/Model.h"
#include "world/Entity.h"
#include "world/ParticleSystem.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

void ObjStack::updateModel(int x, int z, int y, int yaw, int pitch) {
}

void ObjStack::render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, Ref<ParticleSystem> particles) {
    Ref<Model> model = ObjTypeList::get(type)->getModel(-1, 0, nullptr, amount, 0);
    if (model != nullptr) {
        model->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, particles);
        minY = model->getMinY();
    }
}

int ObjStack::getMinY() {
    return minY;
}

} // namespace rt4
