#include "net/World.h"

#include "config/AbstractWorld.h"
#include "core/JagString.h"
#include "net/WorldInfo.h"
#include "net/WorldList.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

World::World() = default;
World::~World() = default;

Ref<WorldInfo> World::getWorldInfo() {
    return WorldList::countries[country];
}

} // namespace rt4
