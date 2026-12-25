#ifndef RT4_MAPCHUNK_H
#define RT4_MAPCHUNK_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class MapChunk : public Node {
public:
    int displayMinZ{};
    int displayMaxX{};
    int displayMaxZ{};
    int displayMinX{};

    MapChunk(int minX, int maxX, int maxZ, int minZ);

    bool containsDisplay(int x, int z);
};

} // namespace rt4

#endif
