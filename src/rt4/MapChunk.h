#ifndef RT4_MAPCHUNK_H
#define RT4_MAPCHUNK_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class MapChunk : public Node {
public:
    int displayMinZ{};
    int displayMaxX{};
    int displayMaxZ{};
    int displayMinX{};

    MapChunk(int minX, int maxX, int maxZ, int minZ);
    virtual ~MapChunk();

    bool containsDisplay(int x, int z);
};

} // namespace rt4

#endif
