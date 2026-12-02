// rt4/AbstractWorld.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/AbstractWorld.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- AbstractWorld ---------------------------------------------------------

AbstractWorld::AbstractWorld() {
}

AbstractWorld::~AbstractWorld() {
}

// client!gj.a (I)Z
jboolean AbstractWorld::isMembers() {
    return (this->flags & 0x1) != 0;
}

// client!gj.a (Z)Z
jboolean AbstractWorld::isPvp() {
    return (this->flags & 0x4) != 0;
}

// client!gj.c (I)Z
jboolean AbstractWorld::isLootShare() {
    return (this->flags & 0x8) != 0;
}

// client!gj.d (I)Z
jboolean AbstractWorld::isQuickChat() {
    return (this->flags & 0x2) != 0;
}


} // namespace rt4
