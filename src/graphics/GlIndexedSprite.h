#ifndef RT4_GLINDEXEDSPRITE_H
#define RT4_GLINDEXEDSPRITE_H

#include "jvm/jvm.h"
#include "graphics/IndexedSprite.h"

namespace rt4 {

class GlIndexedSprite : public IndexedSprite {
public:
    int contextId{};
    int powerOfTwoHeight{};
    int powerOfTwoWidth{};
    int textureId = -1;
    int filterMode = 0;
    int displayListId = -1;
    int textureDataSize = 0;
    Array<int8_t> pixels;
    Array<int> pallet;

    GlIndexedSprite(int innerWidth, int innerHeight, int offsetX, int offsetY, int width, int height, Array<int8_t> pixels, Array<int> palette);
    virtual ~GlIndexedSprite();

    void uploadPixels(Array<int8_t> pixels, Array<int> palette);
    virtual void renderAlpha(int x, int y, int alpha) override;
    void setNearestFilter();
    virtual void renderTransparent(int x, int y) override;
    void finalize();
    void compileDisplayList();
};

} // namespace rt4

#endif
