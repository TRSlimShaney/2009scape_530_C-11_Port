#include "rt4/TextureOpVerticalGradient.h"

#include "rt4/ArrayUtils.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpVerticalGradient::TextureOpVerticalGradient() : TextureOp(0, true) {
}

TextureOpVerticalGradient::~TextureOpVerticalGradient() {
}

jvm::JArray<int> TextureOpVerticalGradient::getMonochromeOutput(int y) {
    jvm::JArray<int> dest = monochromeImageCache->get(y);
    if (monochromeImageCache->invalid) {
        ArrayUtils::fill(dest, 0, Texture::width, Texture::heightFractions[y]);
    }
    return dest;
}

} // namespace rt4
