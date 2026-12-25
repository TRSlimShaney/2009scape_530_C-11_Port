#include "rt4/TextureOpHorizontalGradient.h"

#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpHorizontalGradient::TextureOpHorizontalGradient() : TextureOp(0, true) {
}

TextureOpHorizontalGradient::~TextureOpHorizontalGradient() {
}

JArray<int> TextureOpHorizontalGradient::getMonochromeOutput(int y) {
    return Texture::widthFractions;
}

} // namespace rt4
