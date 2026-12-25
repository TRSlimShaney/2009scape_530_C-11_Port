#ifndef RT4_WATERFALLMATERIALRENDERER_H
#define RT4_WATERFALLMATERIALRENDERER_H

#include "jvm/jvm.h"
#include "rt4/MaterialRenderer.h"

namespace rt4 {

class WaterfallMaterialRenderer : public MaterialRenderer {
public:
    int displayListId{};
    jvm::JArray<float> texGenParams;

    WaterfallMaterialRenderer();
    virtual ~WaterfallMaterialRenderer();

    virtual int getFlags() override;
    virtual void setArgument(int flags) override;
    virtual void unbind() override;
    virtual void bind() override;
    void initDisplayLists();
};

} // namespace rt4

#endif
