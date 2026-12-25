#include "rt4/Occluder.h"

#include "rt4/SceneGraph.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Occluder::Occluder() {
}

Occluder::~Occluder() {
}

void Occluder::add(int type, int minX, int maxX, int minY, int maxY, int minZ, int maxZ) {
    Ref<Occluder> occluder = jnew<Occluder>();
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
