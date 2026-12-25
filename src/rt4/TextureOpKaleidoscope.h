#ifndef RT4_TEXTUREOPKALEIDOSCOPE_H
#define RT4_TEXTUREOPKALEIDOSCOPE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpKaleidoscope : public TextureOp {
public:
    static int mappedY;
    static int mappedX;

    TextureOpKaleidoscope();
    virtual ~TextureOpKaleidoscope();

    void mapPolarSector(int row, int col);
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
};

} // namespace rt4

#endif
