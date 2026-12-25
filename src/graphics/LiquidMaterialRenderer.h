#ifndef RT4_LIQUIDMATERIALRENDERER_H
#define RT4_LIQUIDMATERIALRENDERER_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"
#include "graphics/MaterialRenderer.h"

namespace rt4 {

class LiquidMaterialRenderer : public MaterialRenderer {
public:
    static JArray<float> ambientLightTemp;
    int lastNoiseUpdateClock = -1;
    int displayListId = -1;
    int vertexProgramId{};
    Ref<jext::java_nio_FloatBuffer> noiseBuffer;

    LiquidMaterialRenderer();
    virtual ~LiquidMaterialRenderer();

    static JArray<JArray<int>> generateNoiseTable(float persistence);
    virtual void unbind() override;
    virtual int getFlags() override;
    virtual void bind() override;
    void initDisplayLists();
    void uploadVertexProgram();
    virtual void setArgument(int flags) override;

    static void clinit();
};

} // namespace rt4

#endif
