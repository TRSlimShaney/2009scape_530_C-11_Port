#ifndef RT4_TEXTUREOPPERLINNOISE_H
#define RT4_TEXTUREOPPERLINNOISE_H

#include "jvm/jvm.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpPerlinNoise : public TextureOp {
public:
    Array<int16_t> octaveFrequencies;
    Array<int16_t> octaveAmplitudes;
    int frequencyY = 4;
    int frequencyX = 4;
    bool normalizeOutput = true;
    int persistence = 1638;
    Array<int8_t> permutationTable;
    int octaveCount = 4;
    int seed = 0;

    TextureOpPerlinNoise();

    void getNoiseRow(int row, Array<int> output);
    virtual void postDecode() override;
    virtual void decode(int opcode, Ref<Buffer> buf) override;
    void initOctaves();
    int sampleNoise(int xPos, int permYNext, int permY, int scaledFreqX, int yFrac, int smoothY);
    virtual Array<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
