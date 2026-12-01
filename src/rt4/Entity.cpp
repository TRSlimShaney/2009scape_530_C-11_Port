// rt4/Entity.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Entity.h"

#include "rt4/ParticleSystem.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Entity ----------------------------------------------------------------

Entity::Entity() {
}

Entity::~Entity() {
}

// client!th.a (III)Lclient!th;
jvm::Ref<Entity> Entity::createModel() {
    return jvm::Ref<Entity>(this);
}

// client!th.a ()Z
jboolean Entity::canMerge() {
    return false;
}

// client!th.a (Lclient!th;IIIZ)V
void Entity::mergeNormals(jvm::Ref<Entity> other, jint dx, jint dy, jint dz, jboolean hideShared) {
}


} // namespace rt4
