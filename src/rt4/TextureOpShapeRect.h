#ifndef RT4_TEXTUREOPSHAPERECT_H
#define RT4_TEXTUREOPSHAPERECT_H

#include "jvm/jvm.h"
#include "rt4/TextureOpShape.h"

namespace rt4 {

class Buffer;

class TextureOpShapeRect : public TextureOpShape {
public:
    int endY{};
    int startY{};
    int startX{};
    int endX{};

    TextureOpShapeRect(int startX, int startY, int endX, int endY, int outlineColor, int lineWidth);
    virtual ~TextureOpShapeRect();

    static jvm::Ref<TextureOpShapeRect> create(jvm::Ref<Buffer> buf);
    virtual void renderBorderedShape(int h, int w) override;
    virtual void renderFilledShape(int w, int h) override;
    virtual void renderOutlinedShape(int h, int w) override;
};

} // namespace rt4

#endif
