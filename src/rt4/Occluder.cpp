// rt4/Occluder.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Occluder.h"

#include "rt4/SceneGraph.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Occluder --------------------------------------------------------------

Occluder::Occluder() {
}

Occluder::~Occluder() {
}

// client!wj.a (IIIIIII)V
void Occluder::add(jint type, jint minX, jint maxX, jint minY, jint maxY, jint minZ, jint maxZ) {
    jvm::Ref<Occluder> occluder = jvm::jnew<Occluder>();
    occluder->minTileX = minX / 128;
    occluder->maxTileX = maxX / 128;
    occluder->minTileY = minY / 128;
    occluder->maxTileY = maxY / 128;
    occluder->type = type;
    occluder->minX = minX;
    occluder->maxX = maxX;
    occluder->minY = minY;
    occluder->maxY = maxY;
    occluder->minZ = minZ;
    occluder->maxZ = maxZ;
    SceneGraph::occluders[SceneGraph::occluderCount++] = occluder;
}


} // namespace rt4
