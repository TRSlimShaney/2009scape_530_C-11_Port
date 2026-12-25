#ifndef RT4_TEXTUREOPWAVEINTERFERENCE_H
#define RT4_TEXTUREOPWAVEINTERFERENCE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpWaveInterference : public TextureOp {
public:
    int offsetY1 = 0;
    int waveFrequency = 12288;
    int offsetY2 = 2048;
    int offsetX2 = 0;
    int offsetX1 = 2048;
    int waveAmplitude = 4096;
    int waveDivisor = 8192;

    TextureOpWaveInterference();
    virtual ~TextureOpWaveInterference();

    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    bool isInsideSecondaryWave(int x, int y);
    virtual void postDecode() override;
    bool isInsidePrimaryWave(int x, int y);
};

} // namespace rt4

#endif
