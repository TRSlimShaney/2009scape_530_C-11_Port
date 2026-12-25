#ifndef RT4_TEXTUREOPTILEDSPRITE_H
#define RT4_TEXTUREOPTILEDSPRITE_H

#include "jvm/jvm.h"
#include "graphics/ops/TextureOpSprite.h"

namespace rt4 {

class TextureOpTiledSprite : public TextureOpSprite {
public:
    virtual JArray<JArray<int>> getColorOutput(int row) override;
};

} // namespace rt4

#endif
