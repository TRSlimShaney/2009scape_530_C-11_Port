#ifndef RT4_TEXTUREOPCOMBINE_H
#define RT4_TEXTUREOPCOMBINE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpCombine : public TextureOp {
public:
    int function = 6;

    TextureOpCombine();
    virtual ~TextureOpCombine();

    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
};

} // namespace rt4

#endif
