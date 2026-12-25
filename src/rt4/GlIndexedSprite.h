#ifndef RT4_GLINDEXEDSPRITE_H
#define RT4_GLINDEXEDSPRITE_H

#include "jvm/jvm.h"
#include "rt4/IndexedSprite.h"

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
    jvm::JArray<int8_t> pixels;
    jvm::JArray<int> pallet;

    GlIndexedSprite(int innerWidth, int innerHeight, int offsetX, int offsetY, int width, int height, jvm::JArray<int8_t> pixels, jvm::JArray<int> palette);
    virtual ~GlIndexedSprite();

    void uploadPixels(jvm::JArray<int8_t> pixels, jvm::JArray<int> palette);
    virtual void renderAlpha(int x, int y, int alpha) override;
    void setNearestFilter();
    virtual void renderTransparent(int x, int y) override;
    void finalize();
    void compileDisplayList();
};

} // namespace rt4

#endif
