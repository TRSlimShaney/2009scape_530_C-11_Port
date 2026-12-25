#ifndef RT4_TEXTUREOPPERLINNOISE_H
#define RT4_TEXTUREOPPERLINNOISE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpPerlinNoise : public TextureOp {
public:
    jvm::JArray<int16_t> octaveFrequencies;
    jvm::JArray<int16_t> octaveAmplitudes;
    int frequencyY = 4;
    int frequencyX = 4;
    bool normalizeOutput = true;
    int persistence = 1638;
    jvm::JArray<int8_t> permutationTable;
    int octaveCount = 4;
    int seed = 0;

    TextureOpPerlinNoise();
    virtual ~TextureOpPerlinNoise();

    void getNoiseRow(int row, jvm::JArray<int> output);
    virtual void postDecode() override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    void initOctaves();
    int sampleNoise(int xPos, int permYNext, int permY, int scaledFreqX, int yFrac, int smoothY);
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
