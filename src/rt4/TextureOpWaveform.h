#ifndef RT4_TEXTUREOPWAVEFORM_H
#define RT4_TEXTUREOPWAVEFORM_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpWaveform : public TextureOp {
public:
    int waveform = 0;
    int shape = 0;
    int frequency = 1;

    TextureOpWaveform();
    virtual ~TextureOpWaveform();

    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual void postDecode() override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buffer) override;
};

} // namespace rt4

#endif
