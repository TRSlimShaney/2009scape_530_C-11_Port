#ifndef RT4_GLALPHASPRITE_H
#define RT4_GLALPHASPRITE_H

#include "jvm/jvm.h"
#include "graphics/GlSprite.h"

namespace rt4 {

class SoftwareSprite;

class GlAlphaSprite : public GlSprite {
public:
    GlAlphaSprite(int width, int height, int offsetX, int offsetY, int innerWidth, int innerHeight, Array<int> pixels);
    explicit GlAlphaSprite(Ref<SoftwareSprite> sprite);

    virtual void uploadPixels(Array<int> pixels) override;
};

} // namespace rt4

#endif
