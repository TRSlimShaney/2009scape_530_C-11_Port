#ifndef RT4_TEXTUREOPTILE_H
#define RT4_TEXTUREOPTILE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpTile : public TextureOp {
public:
    int horizontalTiles = 4;
    int verticalTiles = 4;

    TextureOpTile();
    virtual ~TextureOpTile();

    virtual void decode(int opcode, Ref<Buffer> buf) override;
    virtual JArray<int> getMonochromeOutput(int row) override;
    virtual JArray<JArray<int>> getColorOutput(int row) override;
};

} // namespace rt4

#endif
