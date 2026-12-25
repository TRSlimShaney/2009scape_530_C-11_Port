#ifndef RT4_GLALPHASPRITE_H
#define RT4_GLALPHASPRITE_H

#include "jvm/jvm.h"
#include "rt4/GlSprite.h"

namespace rt4 {

class SoftwareSprite;

class GlAlphaSprite : public GlSprite {
public:
    GlAlphaSprite(int width, int height, int offsetX, int offsetY, int innerWidth, int innerHeight, JArray<int> pixels);
    explicit GlAlphaSprite(Ref<SoftwareSprite> sprite);
    virtual ~GlAlphaSprite();

    virtual void uploadPixels(JArray<int> pixels) override;
};

} // namespace rt4

#endif
