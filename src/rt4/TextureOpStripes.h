#ifndef RT4_TEXTUREOPSTRIPES_H
#define RT4_TEXTUREOPSTRIPES_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpStripes : public TextureOp {
public:
    jvm::JArray<int> stripeStarts;
    jvm::JArray<int> stripeEnds;
    int direction = 0;
    int stripeCount = 10;
    int stripeWidth = 2048;

    TextureOpStripes();
    virtual ~TextureOpStripes();

    virtual void postDecode() override;
    void initStripes();
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
