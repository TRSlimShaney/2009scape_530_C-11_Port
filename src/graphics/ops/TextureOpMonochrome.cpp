#include "graphics/ops/TextureOpMonochrome.h"

#include "graphics/ColorImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpMonochrome::TextureOpMonochrome() : TextureOp(1, true) {
}

Array<int> TextureOpMonochrome::getMonochromeOutput(int row) {
    Array<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        Array<Array<int>> childOutput = getChildColorOutput(row, 0);
        Array<int> redChannel = childOutput[0];
        Array<int> blueChannel = childOutput[2];
        Array<int> greenChannel = childOutput[1];
        for (int i = 0; i < Texture::width; i++) {
            output[i] = (blueChannel[i] + redChannel[i] + greenChannel[i]) / 3;
        }
    }
    return output;
}

} // namespace rt4
