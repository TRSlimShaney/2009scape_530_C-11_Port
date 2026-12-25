#ifndef RT4_TEXTUREOPEMBOSS_H
#define RT4_TEXTUREOPEMBOSS_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpEmboss : public TextureOp {
public:
    int bumpStrength = 4096;

    TextureOpEmboss();
    virtual ~TextureOpEmboss();

    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buffer) override;
};

} // namespace rt4

#endif
