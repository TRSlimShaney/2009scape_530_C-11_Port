#include "rt4/TextureOpNoise.h"

#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpNoise::TextureOpNoise() : TextureOp(0, true) {
}

TextureOpNoise::~TextureOpNoise() {
}

int TextureOpNoise::hashNoise(int x, int y) {
    int hash = y + x * 57;
    int shifted = hash ^ (hash << 1);
    return 4096 - ((shifted * (shifted * shifted * 15731 + 789221) + 1376312589) & 2147483647) / 262144;
}

jvm::JArray<int> TextureOpNoise::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int rowFraction = Texture::heightFractions[row];
        for (int i = 0; i < Texture::width; i++) {
            output[i] = hashNoise(rowFraction, Texture::widthFractions[i]) % 4096;
        }
    }
    return output;
}

} // namespace rt4
