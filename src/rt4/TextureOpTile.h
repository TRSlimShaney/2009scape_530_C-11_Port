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

    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
};

} // namespace rt4

#endif
