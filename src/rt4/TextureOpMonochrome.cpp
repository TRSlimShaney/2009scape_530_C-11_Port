#include "rt4/TextureOpMonochrome.h"

#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpMonochrome::TextureOpMonochrome() : TextureOp(1, true) {
}

TextureOpMonochrome::~TextureOpMonochrome() {
}

jvm::JArray<int> TextureOpMonochrome::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        jvm::JArray<jvm::JArray<int> > childOutput = getChildColorOutput(row, 0);
        jvm::JArray<int> redChannel = childOutput[0];
        jvm::JArray<int> blueChannel = childOutput[2];
        jvm::JArray<int> greenChannel = childOutput[1];
        for (int i = 0; i < Texture::width; i++) {
            output[i] = (blueChannel[i] + redChannel[i] + greenChannel[i]) / 3;
        }
    }
    return output;
}

} // namespace rt4
