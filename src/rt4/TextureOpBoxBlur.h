#ifndef RT4_TEXTUREOPBOXBLUR_H
#define RT4_TEXTUREOPBOXBLUR_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpBoxBlur : public TextureOp {
public:
    int radiusX = 1;
    int radiusY = 1;

    TextureOpBoxBlur();
    virtual ~TextureOpBoxBlur();

    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
};

} // namespace rt4

#endif
