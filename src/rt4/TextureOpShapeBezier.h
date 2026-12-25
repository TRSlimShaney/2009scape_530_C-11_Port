#ifndef RT4_TEXTUREOPSHAPEBEZIER_H
#define RT4_TEXTUREOPSHAPEBEZIER_H

#include "jvm/jvm.h"
#include "rt4/TextureOpShape.h"

namespace rt4 {

class Buffer;

class TextureOpShapeBezier : public TextureOpShape {
public:
    int startY{};
    int endX{};
    int controlX2{};
    int startX{};
    int endY{};
    int controlY1{};
    int controlY2{};
    int controlX1{};

    TextureOpShapeBezier(int startX, int startY, int controlX1, int controlY2, int controlX2, int controlY1, int endX, int endY, int outlineColor, int lineWidth);
    virtual ~TextureOpShapeBezier();

    static jvm::Ref<TextureOpShapeBezier> create(jvm::Ref<Buffer> buf);
    static void drawCurve(int cx1, int ex, int cy1, int ey, int sy, int sx, int cx2, int cy2, int color);
    static void drawCurveFast(int cy1, int color, int cy2, int cx2, int ex, int ey, int sy, int cx1, int sx);
    static void drawCurveClipped(int sx, int cx1, int cy2, int color, int ey, int cy1, int ex, int cx2, int sy);
    virtual void renderOutlinedShape(int h, int w) override;
    virtual void renderFilledShape(int h, int w) override;
    virtual void renderBorderedShape(int h, int w) override;
};

} // namespace rt4

#endif
