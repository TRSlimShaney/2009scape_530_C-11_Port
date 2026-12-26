#ifndef RT4_PERLINNOISEOP_H
#define RT4_PERLINNOISEOP_H

#include <cstdint>
#include <vector>

#include "graphics/ops/TextureOp.h"

namespace rt4 {

// Perlin noise of several octaves, which repeats after the texture's size. Also used by itself, for
// flickering lights and waves.
class PerlinNoiseOp : public TextureOp {
public:
    PerlinNoiseOp() : TextureOp(0, true) {}

    void decode(int parameter, Buffer& data) override;
    void prepare() override;
    void drawRow(const TextureSize& size, int y, int* out) const;  // out must be zeros

    int frequencyX = 4, frequencyY = 4;
    int octaveCount = 4;
    int persistence = 1638;    // of an octave from the one before; negative if each has its own amplitude
    bool aroundMiddle = true;  // from 0 to 4096, not from -4096
    int seed = 0;

protected:
    void draw(int y, int* out) override;

private:
    std::vector<int16_t> amplitudes_, frequencies_;
    const std::vector<int8_t>* permutation_ = nullptr;
};

} // namespace rt4

#endif
