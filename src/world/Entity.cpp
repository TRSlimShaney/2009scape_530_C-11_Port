#include "world/Entity.h"

#include "world/ParticleSystem.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Entity::Entity() {
}

Entity::~Entity() {
}

Ref<Entity> Entity::createModel() {
    return Ref<Entity>(this);
}

bool Entity::canMerge() {
    return false;
}

void Entity::mergeNormals(Ref<Entity> other, int dx, int dy, int dz, bool hideShared) {
}

} // namespace rt4
