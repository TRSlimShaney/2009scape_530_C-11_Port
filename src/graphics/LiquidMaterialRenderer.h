#ifndef RT4_LIQUIDMATERIALRENDERER_H
#define RT4_LIQUIDMATERIALRENDERER_H

#include <vector>

#include "graphics/MaterialRenderer.h"

namespace rt4 {

class LiquidMaterialRenderer : public MaterialRenderer {
public:
    int lastNoiseUpdateClock = -1;
    int displayListId = -1;
    int vertexProgramId{};
    std::vector<float> noise;  // for each of 256 moments, 64 vectors

    LiquidMaterialRenderer();

    virtual void unbind() override;
    virtual int getFlags() override;
    virtual void bind() override;
    void initDisplayLists();
    virtual void setArgument(int flags) override;
};

} // namespace rt4

#endif
