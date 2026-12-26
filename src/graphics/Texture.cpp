#include "graphics/Texture.h"

#include <cmath>

#include "cache/Js5.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "core/IntUtils.h"
#include "graphics/TextureProvider.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

Texture::Texture(Buffer& data) {
    operations_.resize(data.g1());
    std::vector<std::vector<int>> inputs;
    for (std::unique_ptr<TextureOp>& operation : operations_) {
        data.g1();
        operation = TextureOp::create(data.g1());
        operation->rowsKept = data.g1();
        for (int parameters = data.g1(); parameters > 0; parameters--) {
            const int parameter = data.g1();
            operation->decode(parameter, data);
        }
        operation->prepare();
        inputs.emplace_back(operation->inputs.size());
        for (int& input : inputs.back()) input = data.g1();
    }
    for (size_t i = 0; i < operations_.size(); i++) {
        for (size_t j = 0; j < inputs[i].size(); j++) operations_[i]->inputs[j] = operations_.at(inputs[i][j]).get();
    }
    color_ = operations_.at(data.g1()).get();
    alpha_ = operations_.at(data.g1()).get();
}

Texture::~Texture() = default;

bool Texture::isReady(const Ref<TextureProvider>& textures, const Ref<Js5>& sprites) const {
    for (const std::unique_ptr<TextureOp>& operation : operations_) {
        if (operation->getSpriteId() >= 0 && !sprites->isFileReady(operation->getSpriteId())) return false;
        if (operation->getTextureId() >= 0 && !textures->isTextureLoaded(operation->getTextureId())) return false;
    }
    return true;
}

namespace {

double brightnessInUse = -1.0;
int brightnessMap[256];

void setBrightness(double brightness) {
    if (brightnessInUse == brightness) return;
    for (int i = 0; i < 256; i++) brightnessMap[i] = std::min(255, truncToInt(std::pow((double)i / 255.0, brightness) * 255.0));
    brightnessInUse = brightness;
}

int toByte(int value) { return ints::clamp(value >> 4, 0, 255); }

} // namespace

template <typename SetPixel>
void Texture::draw(int size, bool transposed, bool mirrored, double brightness, const Ref<TextureProvider>& textures, const Ref<Js5>& sprites, SetPixel setPixel) const {
    // A texture made from another one comes out as bright as that one, because it sets this again
    // while the first row is drawn: as in the original.
    setBrightness(brightness);
    const TextureSize textureSize(size, size);
    for (const std::unique_ptr<TextureOp>& operation : operations_) operation->begin(textureSize, sprites, textures);
    for (int y = 0; y < size; y++) {
        const TextureOp::Colors colors = color_->getColors(y);
        const int* const alphas = alpha_->getRow(y);
        for (int i = 0; i < size; i++) {
            const int x = mirrored ? size - 1 - i : i;
            setPixel(transposed ? i * size + y : y * size + i, brightnessMap[toByte(colors.channel[0][x])],
                     brightnessMap[toByte(colors.channel[1][x])], brightnessMap[toByte(colors.channel[2][x])], toByte(alphas[x]));
        }
    }
    for (const std::unique_ptr<TextureOp>& operation : operations_) operation->end();
}

Array<int> Texture::drawArgb(int size, bool transposed, bool mirrored, double brightness, const Ref<TextureProvider>& textures, const Ref<Js5>& sprites) const {
    Array<int> pixels(size * size);
    int* const out = pixels.data();
    draw(size, transposed, mirrored, brightness, textures, sprites, [out](int at, int r, int g, int b, int) { out[at] = r << 16 | g << 8 | b; });
    return pixels;
}

Array<int8_t> Texture::drawRgba(int size, bool transposed, double brightness, const Ref<TextureProvider>& textures, const Ref<Js5>& sprites) const {
    Array<int8_t> pixels(size * size * 4);
    int8_t* const out = pixels.data();
    draw(size, transposed, true, brightness, textures, sprites, [out](int at, int r, int g, int b, int alpha) {
        out[at * 4] = (int8_t)r;
        out[at * 4 + 1] = (int8_t)g;
        out[at * 4 + 2] = (int8_t)b;
        out[at * 4 + 3] = (int8_t)(r == 0 && g == 0 && b == 0 ? 0 : alpha);  // black is see-through
    });
    return pixels;
}

} // namespace rt4
