// rt4/ObjStack.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- ObjStack --------------------------------------------------------------

ObjStack::ObjStack() {
}

ObjStack::~ObjStack() {
}

// client!uj.a (IIIII)V
void ObjStack::updateModel(jint x, jint z, jint y, jint yaw, jint pitch) {
}

// client!uj.a (IIIIIIIIJILclient!ga;)V
void ObjStack::render(jint orientation, jint sinPitch, jint cosPitch, jint sinYaw, jint cosYaw, jint x, jint z, jint y, jlong key, jint bitset, jvm::Ref<ParticleSystem> particles) {
    jvm::Ref<Model> model = ObjTypeList::get(this->type)->getModel(-1, 0, nullptr, this->amount, 0);
    if (model != nullptr) {
        model->render(orientation, sinPitch, cosPitch, sinYaw, cosYaw, x, z, y, key, bitset, particles);
        this->minY = model->getMinY();
    }
}

// client!uj.b ()I
jint ObjStack::getMinY() {
    return this->minY;
}


} // namespace rt4
