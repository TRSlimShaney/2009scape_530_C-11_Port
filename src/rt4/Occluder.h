#ifndef RT4_OCCLUDER_H
#define RT4_OCCLUDER_H

#include "jvm/jvm.h"

namespace rt4 {

class Occluder : public jvm::JObject {
public:
    int minZ{};
    int maxX{};
    int maxTileX{};
    int maxZ{};
    int farXSlope{};
    int maxY{};
    int farYSlope{};
    int minTileX{};
    int type{};
    int nearYSlope{};
    int nearXSlope{};
    int minY{};
    int nearZSlope{};
    int minX{};
    int minTileY{};
    int direction{};
    int farZSlope{};
    int maxTileY{};

    Occluder();
    virtual ~Occluder();

    static void add(int type, int minX, int maxX, int minY, int maxY, int minZ, int maxZ);
};

} // namespace rt4

#endif
