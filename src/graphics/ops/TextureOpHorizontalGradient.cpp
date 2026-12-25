#include "graphics/ops/TextureOpHorizontalGradient.h"

#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpHorizontalGradient::TextureOpHorizontalGradient() : TextureOp(0, true) {
}

JArray<int> TextureOpHorizontalGradient::getMonochromeOutput(int y) {
    return Texture::widthFractions;
}

} // namespace rt4
