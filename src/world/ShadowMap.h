#ifndef RT4_SHADOWMAP_H
#define RT4_SHADOWMAP_H

#include <memory>

#include "core/Array.h"
#include "core/Grid.h"

namespace rt4 {

class Client;
class SoftwareIndexedSprite;

// The shadows that objects and upper floors throw on the ground of level 0, in HD: a picture of the
// whole map, 16 pixels to a tile, that counts how many fall on each. Places are in 128ths of a tile
// and heights are from the ground, going down.
class ShadowMap {
    Client& client_;

public:
    explicit ShadowMap(Client& client);
    ~ShadowMap();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only ShadowMap.cpp knows

    void setup();    // in a new OpenGL context. Without it there are no shadows.
    void destroy();
    void clear();
    void setGround(const Grid<int>& heights);  // of the tiles' corners

    // The shape is one of GroundTile. If the underlay or the overlay throws none, only the other part counts.
    void addFloor(int x, int y, int height, int shape, int rotation, bool isUnderlaySolid, bool isOverlaySolid);
    void addObject(const Ref<SoftwareIndexedSprite>& shadow, int fineX, int height, int fineY);
    void removeObject(const Ref<SoftwareIndexedSprite>& shadow, int fineX, int height, int fineY);
    // Whether a new shadow there would show; it only looks at some pixels.
    bool wouldShow(const Ref<SoftwareIndexedSprite>& shadow, int fineX, int height, int fineY);

    void draw();
};

} // namespace rt4

#endif
