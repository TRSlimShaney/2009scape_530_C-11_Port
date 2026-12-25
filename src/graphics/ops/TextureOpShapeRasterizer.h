#ifndef RT4_TEXTUREOPSHAPERASTERIZER_H
#define RT4_TEXTUREOPSHAPERASTERIZER_H

#include "jvm/jvm.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

class Buffer;
class TextureOpShape;

class TextureOpShapeRasterizer : public TextureOp {
public:
    static int clipRight;
    static int clipBottom;
    static int clipLeft;
    static int clipTop;
    JArray<Ref<TextureOpShape>> shapes;

    TextureOpShapeRasterizer();
    virtual ~TextureOpShapeRasterizer();

    static void setClipBounds(int bottom, int right);
    static void drawVerticalLineClamped(int y1, int y2, int color, int x);
    static void drawHorizontalLineClamped(int x1, int color, int x2, int y);
    static void drawLine(int color, int y2, int x1, int y1, int x2);
    static void drawEllipseBorderedClipped(int outerRadiusX, int fillColor, int borderColor, int borderWidth, int cy, int cx, int radiusY);
    virtual JArray<int> getMonochromeOutput(int row) override;
    void rasterizeShapes(JArray<JArray<int>> canvas);
    virtual void decode(int opcode, Ref<Buffer> buf) override;
    virtual JArray<JArray<int>> getColorOutput(int row) override;
};

} // namespace rt4

#endif
