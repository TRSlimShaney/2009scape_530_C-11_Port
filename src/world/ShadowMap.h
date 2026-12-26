#ifndef RT4_SHADOWMAP_H
#define RT4_SHADOWMAP_H

#include "core/Array.h"
#include "core/Grid.h"

namespace rt4 {

class SoftwareIndexedSprite;

// The shadows that objects and upper floors throw on the ground of level 0, in HD: a picture of the
// whole map, 16 pixels to a tile, that counts how many fall on each. Places are in 128ths of a tile
// and heights are from the ground, going down.
class ShadowMap {
public:
    static void setup();    // in a new OpenGL context
    static void destroy();
    static void clear();
    static void setGround(const Grid<int>& heights);  // of the tiles' corners

    // The shape is one of GroundTile. If the underlay or the overlay throws none, only the other part counts.
    static void addFloor(int x, int y, int height, int shape, int rotation, bool isUnderlaySolid, bool isOverlaySolid);
    static void addObject(const Ref<SoftwareIndexedSprite>& shadow, int fineX, int height, int fineY);
    static void removeObject(const Ref<SoftwareIndexedSprite>& shadow, int fineX, int height, int fineY);
    // Whether a new shadow there would show; it only looks at some pixels.
    static bool wouldShow(const Ref<SoftwareIndexedSprite>& shadow, int fineX, int height, int fineY);

    static void draw();
};

} // namespace rt4

#endif
