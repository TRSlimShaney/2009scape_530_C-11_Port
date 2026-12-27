#include "world/Entity.h"

#include "core/Object.h"


namespace rt4 {

Entity::Entity() {
}

Entity::~Entity() {
}

Ref<Entity> Entity::createModel(Client& client) {
    return Ref<Entity>(this);
}

bool Entity::canMerge() {
    return false;
}

void Entity::mergeNormals(Client& client, Ref<Entity> other, int dx, int dy, int dz, bool hideShared) {
}

} // namespace rt4
