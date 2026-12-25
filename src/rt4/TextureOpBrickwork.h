#ifndef RT4_TEXTUREOPBRICKWORK_H
#define RT4_TEXTUREOPBRICKWORK_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpBrickwork : public TextureOp {
public:
    int rowHeight{};
    int halfMortarSize{};
    JArray<JArray<int>> columnPositions;
    JArray<int> rowPositions;
    int columnWidth{};
    JArray<JArray<int>> cellBrightness;
    int rowJitter = 204;
    int colorVariation = 1024;
    int scrollOffsetY = 0;
    int columnJitter = 409;
    int rows = 8;
    int mortarSize = 81;
    int columns = 4;
    int columnOffset = 1024;

    TextureOpBrickwork();
    virtual ~TextureOpBrickwork();

    virtual void postDecode() override;
    virtual void decode(int opcode, Ref<Buffer> buf) override;
    void buildLookupTable();
    virtual JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
