#ifndef RT4_TEXTUREOPSQUAREGRID_H
#define RT4_TEXTUREOPSQUAREGRID_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpSquareGrid : public TextureOp {
public:
    int borderSize = 204;
    int repeatY = 1;
    int repeatX = 1;

    TextureOpSquareGrid();
    virtual ~TextureOpSquareGrid();

    virtual void decode(int opcode, jvm::Ref<Buffer> buffer) override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
