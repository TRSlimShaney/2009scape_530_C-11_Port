#ifndef RT4_TEXTUREOPBRICKWORK_H
#define RT4_TEXTUREOPBRICKWORK_H

#include "jvm/jvm.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpBrickwork : public TextureOp {
public:
    int rowHeight{};
    int halfMortarSize{};
    Array<Array<int>> columnPositions;
    Array<int> rowPositions;
    int columnWidth{};
    Array<Array<int>> cellBrightness;
    int rowJitter = 204;
    int colorVariation = 1024;
    int scrollOffsetY = 0;
    int columnJitter = 409;
    int rows = 8;
    int mortarSize = 81;
    int columns = 4;
    int columnOffset = 1024;

    TextureOpBrickwork();

    virtual void postDecode() override;
    virtual void decode(int opcode, Ref<Buffer> buf) override;
    void buildLookupTable();
    virtual Array<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
