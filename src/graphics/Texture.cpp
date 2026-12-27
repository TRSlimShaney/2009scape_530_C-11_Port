#include "graphics/Texture.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <map>
#include <string>

#include "cache/Js5.h"
#include "client/Client.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "core/Errors.h"
#include "core/IntUtils.h"
#include "graphics/Textures.h"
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
        for (size_t j = 0; j < inputs[i].size(); j++) operations_[i]->inputs[j] = operationAt(inputs[i][j]);
    }
    color_ = operationAt(data.g1());
    alpha_ = operationAt(data.g1());
    checkInputs();
}

Texture::~Texture() = default;

TextureOp* Texture::operationAt(int index) const {
    if (index < 0 || index >= (int)operations_.size()) throw BoundsError("no operation " + std::to_string(index));
    return operations_[(size_t)index].get();
}

// One that needs itself, by way of others too, would never be done.
void Texture::checkInputs() const {
    enum State { NEW, OPEN, DONE };
    std::map<const TextureOp*, State> states;
    const std::function<void(const TextureOp*)> visit = [&](const TextureOp* operation) {
        State& state = states[operation];
        if (state == OPEN) throw Error("A texture made of itself");
        if (state == DONE) return;
        state = OPEN;
        for (const TextureOp* const input : operation->inputs) visit(input);
        state = DONE;
    };
    for (const std::unique_ptr<TextureOp>& operation : operations_) visit(operation.get());
}

bool Texture::isReady(Textures& textures) const {
    for (const std::unique_ptr<TextureOp>& operation : operations_) {
        if (operation->getSpriteId() >= 0 && !textures.sprites().isFileReady(operation->getSpriteId())) return false;
        if (operation->getTextureId() >= 0 && !textures.isReady(operation->getTextureId())) return false;
    }
    return true;
}

struct TextureBrightness::Hidden {
    double inUse = -1.0;
    int map[256];
};

namespace {

typedef TextureBrightness::Hidden Hidden;

void setBrightness(Hidden& my, double brightness) {
    if (my.inUse == brightness) return;
    for (int i = 0; i < 256; i++) my.map[i] = std::min(255, truncToInt(std::pow((double)i / 255.0, brightness) * 255.0));
    my.inUse = brightness;
}

int toByte(int value) { return ints::clamp(value >> 4, 0, 255); }

} // namespace

TextureBrightness::TextureBrightness() : hidden(new Hidden()) {}
TextureBrightness::~TextureBrightness() = default;

template <typename SetPixel>
void Texture::draw(int size, bool transposed, bool mirrored, double brightness, Textures* textures, SetPixel setPixel) const {
    // A texture made from another one comes out as bright as that one, because it sets this again
    // while the first row is drawn: as in the original.
    TextureBrightness::Hidden& my = *theClient().textureBrightness.hidden;
    setBrightness(my, brightness);
    const TextureSize textureSize(size, size);
    for (const std::unique_ptr<TextureOp>& operation : operations_) operation->begin(textureSize, textures);
    for (int y = 0; y < size; y++) {
        const TextureOp::Colors colors = color_->getColors(y);
        const int* const alphas = alpha_->getRow(y);
        for (int i = 0; i < size; i++) {
            const int x = mirrored ? size - 1 - i : i;
            setPixel(transposed ? i * size + y : y * size + i, my.map[toByte(colors.channel[0][x])],
                     my.map[toByte(colors.channel[1][x])], my.map[toByte(colors.channel[2][x])], toByte(alphas[x]));
        }
    }
    for (const std::unique_ptr<TextureOp>& operation : operations_) operation->end();
}

Array<int> Texture::drawArgb(int size, bool transposed, bool mirrored, double brightness, Textures* textures) const {
    Array<int> pixels(size * size);
    int* const out = pixels.data();
    draw(size, transposed, mirrored, brightness, textures, [out](int at, int r, int g, int b, int) { out[at] = r << 16 | g << 8 | b; });
    return pixels;
}

Array<int8_t> Texture::drawRgba(int size, bool transposed, double brightness, Textures* textures) const {
    Array<int8_t> pixels(size * size * 4);
    int8_t* const out = pixels.data();
    draw(size, transposed, true, brightness, textures, [out](int at, int r, int g, int b, int alpha) {
        out[at * 4] = (int8_t)r;
        out[at * 4 + 1] = (int8_t)g;
        out[at * 4 + 2] = (int8_t)b;
        out[at * 4 + 3] = (int8_t)(r == 0 && g == 0 && b == 0 ? 0 : alpha);  // black is see-through
    });
    return pixels;
}

} // namespace rt4
