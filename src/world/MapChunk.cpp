#include "world/MapChunk.h"

#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

MapChunk::MapChunk(int minX, int maxX, int maxZ, int minZ) {
    displayMinZ = minZ;
    displayMaxX = maxX;
    displayMaxZ = maxZ;
    displayMinX = minX;
}

bool MapChunk::containsDisplay(int x, int z) {
    return z >= displayMinX && displayMaxZ >= z && displayMaxX <= x && x <= displayMinZ;
}

} // namespace rt4
