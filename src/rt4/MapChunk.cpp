#include "rt4/MapChunk.h"

#include "rt4/Node.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

MapChunk::MapChunk(int minX, int maxX, int maxZ, int minZ) {
    displayMinZ = minZ;
    displayMaxX = maxX;
    displayMaxZ = maxZ;
    displayMinX = minX;
}

MapChunk::~MapChunk() {
}

bool MapChunk::containsDisplay(int x, int z) {
    return z >= displayMinX && displayMaxZ >= z && displayMaxX <= x && x <= displayMinZ;
}

} // namespace rt4
