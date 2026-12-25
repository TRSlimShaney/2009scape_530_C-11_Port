#ifndef RT4_WATERMATERIALRENDERER_H
#define RT4_WATERMATERIALRENDERER_H

#include "jvm/jvm.h"
#include "rt4/MaterialRenderer.h"

namespace rt4 {

class WaterMaterialRenderer : public MaterialRenderer {
public:
    static JArray<float> waterColor;
    static JArray<float> waterSpecularColor;
    int displayListId = -1;
    JArray<float> texGenParams;
    int alphaTextureId = -1;
    int lastAnimationClock = -1;

    WaterMaterialRenderer();
    virtual ~WaterMaterialRenderer();

    static JArray<float> getWaterFogColor();
    static void setUnderwaterColor(int color);
    void createAlphaTexture();
    void initDisplayLists();
    virtual void unbind() override;
    virtual void setArgument(int flags) override;
    virtual void bind() override;
    virtual int getFlags() override;

    static void clinit();
};

} // namespace rt4

#endif
