#include "rt4/AbstractWorld.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

AbstractWorld::AbstractWorld() {
}

AbstractWorld::~AbstractWorld() {
}

bool AbstractWorld::isMembers() {
    return (flags & 0x1) != 0;
}

bool AbstractWorld::isPvp() {
    return (flags & 0x4) != 0;
}

bool AbstractWorld::isLootShare() {
    return (flags & 0x8) != 0;
}

bool AbstractWorld::isQuickChat() {
    return (flags & 0x2) != 0;
}

} // namespace rt4
