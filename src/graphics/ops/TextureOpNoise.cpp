#include "graphics/ops/TextureOpNoise.h"

#include "graphics/ColorImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpNoise::TextureOpNoise() : TextureOp(0, true) {
}

int TextureOpNoise::hashNoise(int x, int y) {
    int hash = y + x * 57;
    int shifted = hash ^ (hash << 1);
    return 4096 - ((shifted * (shifted * shifted * 15731 + 789221) + 1376312589) & 2147483647) / 262144;
}

JArray<int> TextureOpNoise::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int rowFraction = Texture::heightFractions[row];
        for (int i = 0; i < Texture::width; i++) {
            output[i] = hashNoise(rowFraction, Texture::widthFractions[i]) % 4096;
        }
    }
    return output;
}

} // namespace rt4
