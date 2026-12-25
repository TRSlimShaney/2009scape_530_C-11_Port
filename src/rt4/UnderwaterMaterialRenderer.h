#ifndef RT4_UNDERWATERMATERIALRENDERER_H
#define RT4_UNDERWATERMATERIALRENDERER_H

#include "jvm/jvm.h"
#include "rt4/MaterialRenderer.h"

namespace rt4 {

class UnderwaterMaterialRenderer : public MaterialRenderer {
public:
    static bool use3DTexture;
    static int underwaterDepthRange;
    int alphaGradientTextureId = -1;
    jvm::JArray<float> texGenParams;
    int displayListId = -1;

    UnderwaterMaterialRenderer();
    virtual ~UnderwaterMaterialRenderer();

    static int getSecondaryTextureUnit();
    static void disableSecondaryTexCoordArray();
    static void enableSecondaryTexCoordArray();
    static void applyFogFade();
    void initDisplayLists();
    virtual void bind() override;
    virtual int getFlags() override;
    virtual void unbind() override;
    virtual void setArgument(int waterHeight) override;
};

} // namespace rt4

#endif
