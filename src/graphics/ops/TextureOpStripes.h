#ifndef RT4_TEXTUREOPSTRIPES_H
#define RT4_TEXTUREOPSTRIPES_H

#include "jvm/jvm.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpStripes : public TextureOp {
public:
    Array<int> stripeStarts;
    Array<int> stripeEnds;
    int direction = 0;
    int stripeCount = 10;
    int stripeWidth = 2048;

    TextureOpStripes();

    virtual void postDecode() override;
    void initStripes();
    virtual void decode(int opcode, Ref<Buffer> buf) override;
    virtual Array<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
