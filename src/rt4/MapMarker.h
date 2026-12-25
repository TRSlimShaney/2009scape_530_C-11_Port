#ifndef RT4_MAPMARKER_H
#define RT4_MAPMARKER_H

#include "jvm/jvm.h"

namespace rt4 {

class MapMarker : public jvm::JObject {
public:
    int targetXFine{};
    int targetY{};
    int targetYFine{};
    int arrowSpriteId{};
    int targetHeight{};
    int targetX{};
    int actorTargetId{};
    int type{};
    int playerModelId = -1;

    MapMarker();
    virtual ~MapMarker();

};

} // namespace rt4

#endif
