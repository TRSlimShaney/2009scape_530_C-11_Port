#include "rt4/ObjStack.h"

#include "rt4/Entity.h"
#include "rt4/Model.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/ParticleSystem.h"
#include "rt4/SeqType.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

ObjStack::ObjStack() {
}

ObjStack::~ObjStack() {
}

void ObjStack::updateModel(int x, int z, int y, int yaw, int pitch) {
}

void ObjStack::render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, jvm::Ref<ParticleSystem> particles) {
    jvm::Ref<Model> model = ObjTypeList::get(type)->getModel(-1, 0, nullptr, amount, 0);
    if (model != nullptr) {
        model->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, particles);
        minY = model->getMinY();
    }
}

int ObjStack::getMinY() {
    return minY;
}

} // namespace rt4
