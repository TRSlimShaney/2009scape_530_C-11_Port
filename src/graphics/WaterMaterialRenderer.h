#ifndef RT4_WATERMATERIALRENDERER_H
#define RT4_WATERMATERIALRENDERER_H

#include "jvm/jvm.h"
#include "graphics/MaterialRenderer.h"

namespace rt4 {

class WaterMaterialRenderer : public MaterialRenderer {
public:
    static Array<float> waterColor;
    static Array<float> waterSpecularColor;
    int displayListId = -1;
    Array<float> texGenParams;
    int alphaTextureId = -1;
    int lastAnimationClock = -1;

    WaterMaterialRenderer();

    static Array<float> getWaterFogColor();
    static void setUnderwaterColor(int color);
    void createAlphaTexture();
    void initDisplayLists();
    virtual void unbind() override;
    virtual void setArgument(int flags) override;
    virtual void bind() override;
    virtual int getFlags() override;
};

} // namespace rt4

#endif
