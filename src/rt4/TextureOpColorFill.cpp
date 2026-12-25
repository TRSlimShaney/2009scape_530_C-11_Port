#include "rt4/TextureOpColorFill.h"

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpColorFill::TextureOpColorFill(int color) : TextureOp(0, false) {
    setColor(color);
}

TextureOpColorFill::TextureOpColorFill() : TextureOpColorFill(0) {
}

TextureOpColorFill::~TextureOpColorFill() {
}

void TextureOpColorFill::setColor(int color) {
    green = (color >> 4) & 0xFF0;
    blue = (color & 0xFF) << 4;
    red = (color >> 12) & 0xFF0;
}

jvm::JArray<jvm::JArray<int> > TextureOpColorFill::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        jvm::JArray<int> redChannel = output[0];
        jvm::JArray<int> greenChannel = output[1];
        jvm::JArray<int> blueChannel = output[2];
        for (int i = 0; i < Texture::width; i++) {
            redChannel[i] = red;
            greenChannel[i] = green;
            blueChannel[i] = blue;
        }
    }
    return output;
}

void TextureOpColorFill::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        setColor(buffer->g3());
    }
}

} // namespace rt4
