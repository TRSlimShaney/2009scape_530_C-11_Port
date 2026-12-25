#ifndef RT4_SPECULARMATERIALRENDERER_H
#define RT4_SPECULARMATERIALRENDERER_H

#include "jvm/jvm.h"
#include "rt4/MaterialRenderer.h"

namespace rt4 {

class SpecularMaterialRenderer : public MaterialRenderer {
public:
    int displayListBase = -1;
    jvm::JArray<int> cubeMapTextureIds;
    bool limitedTextureUnits = false;

    SpecularMaterialRenderer();
    virtual ~SpecularMaterialRenderer();

    void initDisplayLists();
    virtual void unbind() override;
    virtual int getFlags() override;
    virtual void bind() override;
    virtual void setArgument(int level) override;
    void createCubeMapTextures();
};

} // namespace rt4

#endif
