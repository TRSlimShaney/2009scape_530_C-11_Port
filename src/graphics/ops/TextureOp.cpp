#include "graphics/ops/TextureOp.h"

#include <cmath>

#include "core/Buffer.h"
#include "core/Node.h"
#include "graphics/ColorImageCache.h"
#include "graphics/MonochromeImageCache.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Array<int> TextureOp::COSINE;
Array<int> TextureOp::SINE;

TextureOp::TextureOp(int inputCount, bool monochrome) {
    inputs = Array<Ref<TextureOp>>(inputCount);
    this->monochrome = monochrome;
}

TextureOp::~TextureOp() {
}

void TextureOp::createTrigonometryTables() {
    if (SINE != nullptr && TextureOp::COSINE != nullptr) {
        return;
    }
    SINE = Array<int>(256);
    COSINE = Array<int>(256);
    for (int i = 0; i < 256; i++) {
        double radians = (double)i / 255.0 * 6.283185307179586;
        SINE[i] = truncToInt(std::sin(radians) * 4096.0);
        COSINE[i] = truncToInt(std::cos(radians) * 4096.0);
    }
}

Array<int> TextureOp::getChildMonochromeOutput(int inputIndex, int row) {
    return inputs[inputIndex]->monochrome ? inputs[inputIndex]->getMonochromeOutput(row) : inputs[inputIndex]->getColorOutput(row)[0];
}

Array<int> TextureOp::getMonochromeOutput(int row) {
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
        monochromeImageCache = makeRef<ColorImageCache>(effectiveHeight, width, height);
    } else {
        colorImageCache = makeRef<MonochromeImageCache>(effectiveHeight, width, height);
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

Array<Array<int>> TextureOp::getChildColorOutput(int row, int inputIndex) {
    if (inputs[inputIndex]->monochrome) {
        Array<int> mono = inputs[inputIndex]->getMonochromeOutput(row);
        return Array<Array<int>>{mono, mono, mono};
    } else {
        return inputs[inputIndex]->getColorOutput(row);
    }
}

Array<Array<int>> TextureOp::getColorOutput(int row) {
    throw jvm::IllegalStateException(jvm::String("This operation does not have a colour output"));
}

} // namespace rt4
