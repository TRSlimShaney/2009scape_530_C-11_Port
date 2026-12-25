#ifndef RT4_TEXTUREOPTILEDSPRITE_H
#define RT4_TEXTUREOPTILEDSPRITE_H

#include "jvm/jvm.h"
#include "rt4/TextureOpSprite.h"

namespace rt4 {

class TextureOpTiledSprite : public TextureOpSprite {
public:
    TextureOpTiledSprite();
    virtual ~TextureOpTiledSprite();

    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
};

} // namespace rt4

#endif
