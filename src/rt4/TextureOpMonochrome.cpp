#include "rt4/TextureOpMonochrome.h"

#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpMonochrome::TextureOpMonochrome() : TextureOp(1, true) {
}

TextureOpMonochrome::~TextureOpMonochrome() {
}

JArray<int> TextureOpMonochrome::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        JArray<JArray<int>> childOutput = getChildColorOutput(row, 0);
        JArray<int> redChannel = childOutput[0];
        JArray<int> blueChannel = childOutput[2];
        JArray<int> greenChannel = childOutput[1];
        for (int i = 0; i < Texture::width; i++) {
            output[i] = (blueChannel[i] + redChannel[i] + greenChannel[i]) / 3;
        }
    }
    return output;
}

} // namespace rt4
