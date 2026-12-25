#ifndef RT4_TEXTUREOPSHAPE_H
#define RT4_TEXTUREOPSHAPE_H

#include "jvm/jvm.h"

namespace rt4 {

class TextureOpShape : public jvm::JObject {  // Java abstract class
public:
    int outlineColor{};
    int lineWidth{};
    int fillColor{};

    TextureOpShape(int fillColor, int outlineColor, int lineWidth);
    virtual ~TextureOpShape();

    virtual void renderBorderedShape(int x, int y) = 0;
    virtual void renderOutlinedShape(int x, int y) = 0;
    virtual void renderFilledShape(int x, int y) = 0;
};

} // namespace rt4

#endif
