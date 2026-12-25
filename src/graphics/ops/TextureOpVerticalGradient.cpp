#include "graphics/ops/TextureOpVerticalGradient.h"

#include "core/ArrayUtils.h"
#include "graphics/ColorImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpVerticalGradient::TextureOpVerticalGradient() : TextureOp(0, true) {
}

JArray<int> TextureOpVerticalGradient::getMonochromeOutput(int y) {
    JArray<int> dest = monochromeImageCache->get(y);
    if (monochromeImageCache->invalid) {
        ArrayUtils::fill(dest, 0, Texture::width, Texture::heightFractions[y]);
    }
    return dest;
}

} // namespace rt4
