#include "graphics/ops/TextureOp.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "cache/Js5.h"
#include "core/Arithmetic.h"
#include "core/RandomUtils.h"
#include "graphics/TextureProvider.h"
#include "graphics/ops/PerlinNoiseOp.h"

namespace rt4 {

TextureSize::TextureSize(int width, int height)
    : width(width), height(height), widthMask(width - 1), heightMask(height - 1), x(width), y(height) {
    for (int i = 0; i < width; i++) x[i] = (i << 12) / width;
    for (int i = 0; i < height; i++) y[i] = (i << 12) / height;
}

// ---- TextureOp -----------------------------------------------------------------------------

std::unique_ptr<TextureOp> TextureOp::create(int type) {
    TextureOp* op = type == 29 ? createShapesOp() : type == 34 ? new PerlinNoiseOp() : createPatternOp(type);
    if (op == nullptr) op = createFilterOp(type);
    if (op == nullptr) op = createPictureOp(type);
    if (op == nullptr) throw jvm::RuntimeException("unknown texture operation " + std::to_string(type));
    return std::unique_ptr<TextureOp>(op);
}

void TextureOp::begin(const TextureSize& size, const Ref<Js5>& sprites, const Ref<TextureProvider>& textures) {
    size_ = &size;
    this->sprites = &sprites;
    this->textures = &textures;
    capacity_ = rowsKept == 255 ? size.height : std::max(1, rowsKept);
    pixels_.assign((size_t)capacity_ * (monochrome ? 1 : 3) * size.width, 0);
    placeOf_.assign(size.height, -1);
    recent_.clear();
}

void TextureOp::end() {
    size_ = nullptr;
    sprites = nullptr;
    textures = nullptr;
    pixels_ = std::vector<int>();
}

int TextureOp::find(int y, bool& isNew) {
    isNew = placeOf_[y] < 0;
    if (capacity_ == size_->height) {
        placeOf_[y] = y;
        return y;
    }
    if (isNew) {
        if ((int)recent_.size() < capacity_) {
            placeOf_[y] = (int)recent_.size();
        } else {
            placeOf_[y] = placeOf_[recent_.back()];
            placeOf_[recent_.back()] = -1;
            recent_.pop_back();
        }
        recent_.insert(recent_.begin(), y);
    } else {
        const auto at = std::find(recent_.begin(), recent_.end(), y);
        std::rotate(recent_.begin(), at, at + 1);
    }
    return placeOf_[y];
}

const int* TextureOp::getRow(int y) {
    if (!monochrome) return getColors(y).channel[0];
    bool isNew;
    int* const row = &pixels_[(size_t)find(y, isNew) * size_->width];
    if (isNew) draw(y, row);
    return row;
}

TextureOp::Colors TextureOp::getColors(int y) {
    if (monochrome) {
        const int* const row = getRow(y);
        return Colors{{row, row, row}};
    }
    bool isNew;
    int* const row = &pixels_[(size_t)find(y, isNew) * 3 * size_->width];
    int* const channels[3] = {row, row + size_->width, row + 2 * size_->width};
    if (isNew) draw(y, channels);
    return Colors{{channels[0], channels[1], channels[2]}};
}

void TextureOp::draw(int y, int* out) { throw jvm::IllegalStateException("This operation does not have a monochrome output"); }
void TextureOp::draw(int y, int* const out[3]) { throw jvm::IllegalStateException("This operation does not have a colour output"); }

void TextureOp::takeAllRows() {
    if (capacity_ != size_->height) throw jvm::RuntimeException("Can only retrieve a full image cache");
    for (int y = 0; y < size_->height; y++) placeOf_[y] = y;
}

int* TextureOp::rowOf(int y, int channel) { return &pixels_[(size_t)(y * (monochrome ? 1 : 3) + channel) * size_->width]; }

// ---- ChannelOp -----------------------------------------------------------------------------

void ChannelOp::draw(int y, int* out) {
    const int* in[3];
    for (size_t i = 0; i < inputs.size(); i++) in[i] = inputs[i]->getRow(sourceRow(y));
    drawChannel(in, out);
}

void ChannelOp::draw(int y, int* const out[3]) {
    Colors colors[3];
    for (size_t i = 0; i < inputs.size(); i++) colors[i] = inputs[i]->getColors(sourceRow(y));
    for (int c = 0; c < 3; c++) {
        const int* in[3];
        for (size_t i = 0; i < inputs.size(); i++) in[i] = colors[i].channel[c];
        drawChannel(in, out[c]);
    }
}

// ---- tables --------------------------------------------------------------------------------

namespace {

struct Tables {
    Tables() {
        for (int i = 0; i < 256; i++) {
            const double radians = (double)i / 255.0 * 6.283185307179586;
            sine[i] = truncToInt(std::sin(radians) * 4096.0);
            cosine[i] = truncToInt(std::cos(radians) * 4096.0);
        }
        for (int x = 0; x < 4096; x++) {
            const int cubed = (x * ((x * x) >> 12)) >> 12;
            const int factor = ((x * (x * 6 - 61440)) >> 12) + 40960;
            smoothstep[x] = (cubed * factor) >> 12;
        }
    }
    int sine[256], cosine[256], smoothstep[4096];
};

const Tables& tables() {
    static const Tables made;
    return made;
}

} // namespace

int sine4096(int angle) { return tables().sine[angle & 0xFF]; }
int cosine4096(int angle) { return tables().cosine[angle & 0xFF]; }
int smoothstep4096(int x) { return tables().smoothstep[x]; }

const std::vector<int8_t>& noisePermutation(int seed) {
    static std::map<int, std::vector<int8_t>> made;
    std::vector<int8_t>& table = made[seed];
    if (table.empty()) {
        Random random(seed);
        table.resize(512);
        for (int i = 0; i < 255; i++) table[i] = (int8_t)i;
        for (int i = 0; i < 255; i++) {
            const int last = 255 - i;
            const int other = nextTextureInt(random, last);
            const int8_t value = table[other];
            table[other] = table[last];
            table[last] = table[511 - i] = value;
        }
    }
    return table;
}

} // namespace rt4
