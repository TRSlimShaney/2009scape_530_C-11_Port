#ifndef RT4_TEXTUREOPSHAPELINE_H
#define RT4_TEXTUREOPSHAPELINE_H

#include "jvm/jvm.h"
#include "rt4/TextureOpShape.h"

namespace rt4 {

class Buffer;

class TextureOpShapeLine : public TextureOpShape {
public:
    static jvm::JArray<jvm::JArray<int> > canvas;
    int top{};
    int right{};
    int left{};
    int bottom{};

    TextureOpShapeLine(int left, int top, int right, int bottom, int fillColor, int outlineColor, int lineWidth);
    virtual ~TextureOpShapeLine();

    static void drawFramedRect(int lineWidth, int bottom, int fillColor, int outlineColor, int top, int right, int left);
    static void drawFramedRectUnclamped(int outlineColor, int top, int bottom, int fillColor, int lineWidth, int right, int left);
    static void drawFramedRectClipped(int right, int fillColor, int bottom, int lineWidth, int outlineColor, int top, int left);
    static void fillSolidRect(int left, int color, int bottom, int right, int top);
    static void fillSolidRectUnclamped(int bottom, int right, int top, int left, int color);
    static void fillSolidRectClipped(int color, int right, int top, int left, int bottom);
    static jvm::Ref<TextureOpShapeLine> create(jvm::Ref<Buffer> buf);
    static void fillCircle(int cx, int radius, int color, int cy);
    static void fillRange(int color, int row, int x2, int x1);
    static void fillVerticalLine(int y1, int x, int y2, int color);
    static void plotLine(int color, int y2, int y1, int x2, int x1);
    static void drawRectOutline(int color, int left, int top, int right, int bottom, int lineWidth);
    static void drawRectOutline1pxFast(int color, int right, int top, int bottom, int left);
    static void drawThickRectOutlineFast(int right, int top, int color, int bottom, int lineWidth, int left);
    static void drawRectOutline1pxClipped(int color, int left, int bottom, int right, int top);
    static void drawThickRectOutlineClipped(int bottom, int lineWidth, int right, int left, int color, int top);
    static void setCanvas(jvm::JArray<jvm::JArray<int> > data);
    virtual void renderOutlinedShape(int h, int w) override;
    virtual void renderFilledShape(int w, int h) override;
    virtual void renderBorderedShape(int h, int w) override;
};

} // namespace rt4

#endif
