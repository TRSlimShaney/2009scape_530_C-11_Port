// rt4/World.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/World.h"

#include "rt4/AbstractWorld.h"
#include "rt4/JagString.h"
#include "rt4/WorldInfo.h"
#include "rt4/WorldList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- World -----------------------------------------------------------------

World::World() {
}

World::~World() {
}

// client!ba.g (I)Lclient!ee;
jvm::Ref<WorldInfo> World::getWorldInfo() {
    return WorldList::countries[this->country];
}


} // namespace rt4
