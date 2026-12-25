#include "rt4/TextureOpVerticalGradient.h"

#include "rt4/ArrayUtils.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpVerticalGradient::TextureOpVerticalGradient() : TextureOp(0, true) {
}

TextureOpVerticalGradient::~TextureOpVerticalGradient() {
}

JArray<int> TextureOpVerticalGradient::getMonochromeOutput(int y) {
    JArray<int> dest = monochromeImageCache->get(y);
    if (monochromeImageCache->invalid) {
        ArrayUtils::fill(dest, 0, Texture::width, Texture::heightFractions[y]);
    }
    return dest;
}

} // namespace rt4
