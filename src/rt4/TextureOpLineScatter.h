#ifndef RT4_TEXTUREOPLINESCATTER_H
#define RT4_TEXTUREOPLINESCATTER_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpLineScatter : public TextureOp {
public:
    int baseAngle = 0;
    int lineCount = 2000;
    int lineLength = 16;
    int angleSpread = 4096;
    int seed = 0;

    TextureOpLineScatter();
    virtual ~TextureOpLineScatter();

    virtual void postDecode() override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
