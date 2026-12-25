#include "graphics/ops/TextureOp.h"

#include <cmath>

#include "core/Buffer.h"
#include "core/Node.h"
#include "graphics/ColorImageCache.h"
#include "graphics/MonochromeImageCache.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int> TextureOp::COSINE;
JArray<int> TextureOp::SINE;

TextureOp::TextureOp(int inputCount, bool monochrome) {
    inputs = JArray<Ref<TextureOp>>(inputCount);
    this->monochrome = monochrome;
}

TextureOp::~TextureOp() {
}

void TextureOp::createTrigonometryTables() {
    if (SINE != nullptr && TextureOp::COSINE != nullptr) {
        return;
    }
    SINE = JArray<int>(256);
    COSINE = JArray<int>(256);
    for (int i = 0; i < 256; i++) {
        double radians = (double)i / 255.0 * 6.283185307179586;
        SINE[i] = jvm::d2i((std::sin(radians) * 4096.0));
        COSINE[i] = jvm::d2i((std::cos(radians) * 4096.0));
    }
}

JArray<int> TextureOp::getChildMonochromeOutput(int inputIndex, int row) {
    return inputs[inputIndex]->monochrome ? inputs[inputIndex]->getMonochromeOutput(row) : inputs[inputIndex]->getColorOutput(row)[0];
}

JArray<int> TextureOp::getMonochromeOutput(int row) {
    throw jvm::IllegalStateException(jvm::String("This operation does not have a monochrome output"));
}

int TextureOp::getRequiredTextureId() {
    return -1;
}

void TextureOp::decode(int opcode, Ref<Buffer> buf) {
}

void TextureOp::postDecode() {
}

int TextureOp::getRequiredSpriteId() {
    return -1;
}

void TextureOp::allocateImageCache(int width, int height) {
    int effectiveHeight = cacheHeight == 255 ? width : cacheHeight;
    if (monochrome) {
        monochromeImageCache = jnew<ColorImageCache>(effectiveHeight, width, height);
    } else {
        colorImageCache = jnew<MonochromeImageCache>(effectiveHeight, width, height);
    }
}

void TextureOp::clearImageCache() {
    if (monochrome) {
        monochromeImageCache->clear();
        monochromeImageCache = nullptr;
    } else {
        colorImageCache->clear();
        colorImageCache = nullptr;
    }
}

JArray<JArray<int>> TextureOp::getChildColorOutput(int row, int inputIndex) {
    if (inputs[inputIndex]->monochrome) {
        JArray<int> mono = inputs[inputIndex]->getMonochromeOutput(row);
        return JArray<JArray<int>>{mono, mono, mono};
    } else {
        return inputs[inputIndex]->getColorOutput(row);
    }
}

JArray<JArray<int>> TextureOp::getColorOutput(int row) {
    throw jvm::IllegalStateException(jvm::String("This operation does not have a colour output"));
}

} // namespace rt4
