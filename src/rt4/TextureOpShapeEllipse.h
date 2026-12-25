#ifndef RT4_TEXTUREOPSHAPEELLIPSE_H
#define RT4_TEXTUREOPSHAPEELLIPSE_H

#include "jvm/jvm.h"
#include "rt4/TextureOpShape.h"

namespace rt4 {

class Buffer;

class TextureOpShapeEllipse : public TextureOpShape {
public:
    static jvm::JArray<int> scratchBuffer;
    int radiusY{};
    int centerX{};
    int centerY{};
    int radiusX{};

    TextureOpShapeEllipse(int centerX, int centerY, int radiusX, int radiusY, int fillColor, int outlineColor, int lineWidth);
    virtual ~TextureOpShapeEllipse();

    static jvm::Ref<TextureOpShapeEllipse> create(jvm::Ref<Buffer> buf);
    static void drawEllipseBordered(int borderWidth, int cx, int cy, int ry, int borderColor, int fillColor, int rx);
    static void drawEllipseBorderedFast(int fillColor, int cx, int cy, int borderColor, int rx, int ry, int borderWidth);
    static void drawCircleBordered(int borderWidth, int cy, int fillColor, int radius, int cx, int borderColor);
    static void drawCircleBorderedFast(int borderColor, int borderWidth, int cy, int fillColor, int radius, int cx);
    static void drawCircleBorderedClipped(int fillColor, int cy, int radius, int borderColor, int borderWidth, int cx);
    static void ensureScratchBufferCapacity(int capacity);
    static void fillEllipseSingleColor(int color, int ry, int cx, int cy, int rx);
    static void fillCircleSingleColor(int radius, int cx, int color, int cy);
    static void fillCircleSingleColorClipped(int color, int cy, int radius, int cx);
    static void fillEllipseSingleColorFast(int cy, int cx, int rx, int ry, int color);
    static void fillEllipseSingleColorClipped(int color, int ry, int rx, int cx, int cy);
    virtual void renderFilledShape(int w, int h) override;
    virtual void renderOutlinedShape(int h, int w) override;
    virtual void renderBorderedShape(int h, int w) override;
};

} // namespace rt4

#endif
