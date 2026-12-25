#include "rt4/Entity.h"

#include "rt4/ParticleSystem.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Entity::Entity() {
}

Entity::~Entity() {
}

jvm::Ref<Entity> Entity::createModel() {
    return jvm::Ref<Entity>(this);
}

bool Entity::canMerge() {
    return false;
}

void Entity::mergeNormals(jvm::Ref<Entity> other, int dx, int dy, int dz, bool hideShared) {
}

} // namespace rt4
