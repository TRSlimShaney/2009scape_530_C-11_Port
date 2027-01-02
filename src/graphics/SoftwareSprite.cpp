#include "graphics/SoftwareSprite.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>

#include "core/Errors.h"
#include "core/Arithmetic.h"
#include "graphics/SoftwareBlit.h"
#include "graphics/SpritePainting.h"

namespace rt4 {

namespace {

// What the sprites do with a pixel
struct Put {
    void operator()(int& target, int pixel) const {
        if (pixel != 0) target = pixel;
    }
};

struct PutBlended {
    int alpha;
    void operator()(int& target, int pixel) const {
        if (pixel != 0) target = blit::blend(pixel, target, alpha);
    }
};

int opacity(int pixel) { return (int)((uint32_t)pixel >> 24); }

struct PutOpacity {
    void operator()(int& target, int pixel) const {
        if (opacity(pixel) != 0) target = blit::blend(pixel, target, opacity(pixel)) & 0xFFFFFF;
    }
};

struct PutOpacityBlended {
    int alpha;
    void operator()(int& target, int pixel) const {
        target = blit::blend(pixel, target, (opacity(pixel) * alpha) >> 8) & 0xFFFFFF;
    }
};

int roundToInt(double value) { return truncToInt(std::floor(value + 0.5)); }

// Leaves of the count positions from first on those where start + step * position is from 0 to size - 1
void keepInside(int start, int step, int size, int& first, int& count) {
    int at = start + step * first;
    if (step == 0) {
        if (at < 0 || at >= size) count = 0;
        return;
    }
    int skipped = 0;
    if (step < 0 && at >= size) skipped = divide(step - (at - size), step);
    if (step > 0 && at < 0) skipped = divide(step - at - 1, step);
    first += skipped;
    count -= skipped;
    at += step * skipped;
    count = std::min(count, -(step < 0 ? divide(at - step, step) : divide(at + 1 - size - step, step)));
}

template <typename Pixel, typename PutPixel>
void drawAngled(Client& client, const SpriteSize& sprite, const Pixel* pixels, int x, int y, int angle, int zoom, const PutPixel& put) {
    if (zoom == 0) return;
    // In 16ths of a pixel: the middle of the box on the screen, and from the pixels' corner
    const int centerX = (x << 4) + ((sprite.innerWidth << 3) & 0xF);
    const int centerY = (y << 4) + ((sprite.innerHeight << 3) & 0xF);
    const int pivotX = (sprite.innerWidth << 3) - (sprite.xOffset << 4);
    const int pivotY = (sprite.innerHeight << 3) - (sprite.yOffset << 4);
    // The original takes one off pivotX twice on the way, which moves the picture by an eighth of a pixel
    const int pivotX1 = pivotX - 1, pivotX2 = pivotX - 2;

    const double radians = (double)(angle & 0xFFFF) * 9.587379924285257E-5;
    const int sine = roundToInt(std::sin(radians) * (double)zoom);
    const int cosine = roundToInt(std::cos(radians) * (double)zoom);
    const int right = sprite.width << 4, below = (sprite.height << 4) - pivotY;
    const int cornersX[] = {-pivotX * cosine - pivotY * sine, (right - pivotX1) * cosine - pivotY * sine,
                            -pivotX1 * cosine + below * sine, (right - pivotX2) * cosine + below * sine};
    const int cornersY[] = {pivotX1 * sine - pivotY * cosine, -(right - pivotX1) * sine - pivotY * cosine,
                            pivotX2 * sine + below * cosine, -(right - pivotX2) * sine + below * cosine};
    const auto low = [](const int* corners, int center) { return ((*std::min_element(corners, corners + 4) >> 12) + center) >> 4; };
    const auto high = [](const int* corners, int center) { return (((*std::max_element(corners, corners + 4) + 4095) >> 12) + center + 15) >> 4; };
    const int minX = std::max(low(cornersX, centerX), client.raster.clipLeft);
    const int maxX = std::min(high(cornersX, centerX), client.raster.clipRight);
    const int minY = std::max(low(cornersY, centerY), client.raster.clipTop);
    const int maxY = std::min(high(cornersY, centerY), client.raster.clipBottom);
    if (minX >= maxX || minY >= maxY) return;

    // From here on the place in the sprite, in 4096ths of a pixel
    const double perPixel = 1.6777216E7 / (double)zoom;
    const int sineStep = roundToInt(std::sin(radians) * perPixel);
    const int cosineStep = roundToInt(std::cos(radians) * perPixel);
    const Wrapping fromCenterX = (minX << 4) + 8 - centerX;
    const Wrapping fromCenterY = (minY << 4) + 8 - centerY;
    Wrapping startU = (pivotX2 << 8) - ((fromCenterY * sineStep) >> 4) + ((fromCenterX * cosineStep) >> 4);
    Wrapping startV = (pivotY << 8) + ((fromCenterY * cosineStep) >> 4) + ((fromCenterX * sineStep) >> 4);
    const int width = sprite.width;
    for (int row = minY; row < maxY; row++, startU -= sineStep, startV += cosineStep) {
        int first = 0, count = maxX - minX;
        keepInside(startU, cosineStep, sprite.width << 12, first, count);
        keepInside(startV, sineStep, sprite.height << 12, first, count);
        Wrapping u = startU + Wrapping(cosineStep) * first, v = startV + Wrapping(sineStep) * first;
        int* target = blit::targetRow(client, minX + first, row);
        for (; count > 0; count--, u += cosineStep, v += sineStep) put(*target++, pixels[(v >> 12) * width + (u >> 12)]);
    }
}

// Of a SmallPicture
struct SmallPixels {
    const uint16_t* pixels;
    int width, height, border;  // width and height with the border

    int operator[](int index) const {
        const int x = index % width - border, y = index / width - border, across = width - 2 * border;
        if ((uint32_t)x >= (uint32_t)across || (uint32_t)y >= (uint32_t)(height - 2 * border)) return 0;
        return colorOf(pixels[y * across + x]);
    }

    static int colorOf(int pixel) {
        const int red = pixel >> 11, green = pixel >> 5 & 63, blue = pixel & 31;
        return (red << 3 | red >> 2) << 16 | (green << 2 | green >> 4) << 8 | (blue << 3 | blue >> 2);
    }
};

// The pixel at x, y, and those to the right, below, and both
void takeFour(const int* from, int x, int y, int width, int (&colors)[4]) {
    const int* const at = from + (x + y * width);
    colors[0] = at[0];
    colors[1] = at[1];
    colors[2] = at[width];
    colors[3] = at[width + 1];
}
void takeFour(const SmallPixels& from, int x, int y, int width, int (&colors)[4]) {
    const int across = width - 2 * from.border, down = from.height - 2 * from.border, left = x - from.border, top = y - from.border;
    if ((uint32_t)left < (uint32_t)(across - 1) && (uint32_t)top < (uint32_t)(down - 1)) {
        const uint16_t* const at = from.pixels + top * across + left;
        colors[0] = SmallPixels::colorOf(at[0]);
        colors[1] = SmallPixels::colorOf(at[1]);
        colors[2] = SmallPixels::colorOf(at[across]);
        colors[3] = SmallPixels::colorOf(at[across + 1]);
        return;
    }
    const int at = x + y * width;
    colors[0] = from[at];
    colors[1] = from[at + 1];
    colors[2] = from[at + width];
    colors[3] = from[at + width + 1];
}

// Walks through a sprite along the rows of a turned area. It stops for good at the first pixel outside
// the sprite or the screen.
template <typename Source>
class TurnedArea {
    Client& client_;

public:
    // around, middle: the point of the sprite that comes to that of the area
    TurnedArea(Client& client, const Source& source, int length, int width, int x, int y, Wrapping sine, Wrapping cosine, int aroundX, int aroundY, int middleX, int middleY)
        : client_(client), source_(source), sourceLength_(length), width_(width),
          targetLength_(client_.raster.pixels.length()), sine_(sine), cosine_(cosine),
          u_(aroundX - middleY * sine - middleX * cosine), v_(aroundY - (middleY * cosine - middleX * sine)),
          target_(x + y * client_.raster.width) {}

    void nextRow() {
        u_ += sine_;
        v_ += cosine_;
        target_ += client_.raster.width;
    }

    // Both return false when they stopped.
    bool nearest(int start, int count) {
        return walk(start, count, [this](int u, int v, int& target) {
            const int at = (u >> 16) + (v >> 16) * width_;
            if (!inside(at)) return false;
            Put()(target, source_[at]);
            return true;
        });
    }
    bool smooth(int start, int count, bool emptyToo) {
        return walk(start, count, [this, emptyToo](int u, int v, int& target) {
            const int at = (u >> 16) + (v >> 16) * width_;
            if (!inside(at)) return false;
            if (!emptyToo && source_[at] == 0) return true;
            if (!inside(at + 1) || !inside(at + width_) || !inside(at + width_ + 1)) return false;
            const int right = (u >> 8) & 0xFF, below = (v >> 8) & 0xFF;
            const int weights[] = {(256 - right) * (256 - below), right * (256 - below), (256 - right) * below, right * below};
            int colors[4];
            takeFour(source_, u >> 16, v >> 16, width_, colors);
            int red = 0, green = 0, blue = 0;
            for (int i = 0; i < 4; i++) {
                red += ((colors[i] >> 16) & 0xFF) * weights[i];
                green += ((colors[i] >> 8) & 0xFF) * weights[i];
                blue += (colors[i] & 0xFF) * weights[i];
            }
            target = (red & 0xFF0000) | ((green >> 8) & 0xFF00) | (blue >> 16);
            return true;
        });
    }

private:
    bool inside(int index) const { return (uint32_t)index < (uint32_t)sourceLength_; }

    template <typename Pixel>
    bool walk(int start, int count, const Pixel& pixel) {
        Wrapping u = u_ + cosine_ * start, v = v_ - sine_ * start;
        for (int at = target_ + start; count > 0; count--, at++, u += cosine_, v -= sine_)
            if ((uint32_t)at >= (uint32_t)targetLength_ || !pixel(u, v, client_.raster.pixels.data()[at])) return false;
        return true;
    }

    const Source source_;  // gives the colour at an index
    const int sourceLength_, width_, targetLength_;
    const Wrapping sine_, cosine_;
    Wrapping u_, v_;
    int target_;
};

TurnedArea<const int*> turnedArea(Client& client, const SoftwareSprite& sprite, int x, int y, Wrapping sine, Wrapping cosine, int aroundX, int aroundY, int middleX, int middleY) {
    return TurnedArea<const int*>(client, sprite.pixels.data(), sprite.pixels.length(), sprite.width, x, y, sine, cosine, aroundX, aroundY, middleX, middleY);
}

// Finds the colour of a pixel first. One of two bytes has its opacity in the upper one.
template <typename PutColor>
struct FromPalette {
    const int* colors;
    PutColor put;
    void operator()(int& target, uint8_t pixel) const { put(target, colors[pixel]); }
    void operator()(int& target, uint16_t pixel) const { put(target, colors[pixel & 0xFF] | (int)((uint32_t)(pixel >> 8) << 24)); }
};

struct PutAlways {
    void operator()(int& target, int pixel) const { target = pixel; }
};

// PutPixel and so on: what a SoftwareSprite or a SoftwareAlphaSprite does
template <typename Pixel, typename PutPixel, typename PutPixelBlended, typename PutAngled, typename PutAll>
class PaletteSprite : public Sprite {
public:
    PaletteSprite(const SpriteSize& size, const Array<Pixel>& pixels, const Array<int>& colors) : Sprite(size), pixels_(pixels), colors_(colors) {}

    virtual void render(Client& client, int x, int y) override {
        if (!painting::draw(client, source(), x + xOffset, y + yOffset)) copy(client, x, y, PutPixel());
    }
    virtual void renderAlpha(Client& client, int x, int y, int alpha) override {
        if (!painting::draw(client, source(), x + xOffset, y + yOffset, alpha)) copy(client, x, y, PutPixelBlended{alpha});
    }
    virtual void renderHorizontalFlip(Client& client, int x, int y) override {
        if (painting::drawMirrored(client, source(), x + innerWidth - width - xOffset, y + yOffset)) return;
        blit::copyMirrored(client, pixels_.data(), width, height, x + innerWidth - width - xOffset, y + yOffset, from(PutPixel()));
    }
    virtual void renderResized(Client& client, int x, int y, int boxWidth, int boxHeight) override {
        if (painting::drawStretched(client, source(), *this, x, y, boxWidth, boxHeight)) return;
        if (boxWidth > 0 && boxHeight > 0) blit::copyStretched(client, pixels_.data(), width, stretch(x, y, boxWidth, boxHeight), from(PutPixel()));
    }
    virtual void renderAlpha(Client& client, int x, int y, int boxWidth, int boxHeight, int alpha) override {
        if (painting::drawStretched(client, source(), *this, x, y, boxWidth, boxHeight, alpha)) return;
        if (boxWidth > 0 && boxHeight > 0) blit::copyStretched(client, pixels_.data(), width, stretch(x, y, boxWidth, boxHeight), from(PutPixelBlended{alpha}));
    }
    virtual void renderAngled(Client& client, int x, int y, int angle, int zoom) override {
        if (!painting::drawAngled(client, source(), *this, x, y, angle, zoom)) drawAngled(client, *this, pixels_.data(), x, y, angle, zoom, from(PutAngled()));
    }
    virtual void drawPixels(Client& client, int x, int y) override {
        if (!painting::draw(client, source(sizeof(Pixel) == 1), x + xOffset, y + yOffset)) copy(client, x, y, PutAll());
    }

private:
    const Array<Pixel> pixels_;
    const Array<int> colors_;
    const PictureId id_, wholeId_;

    painting::Source source(bool isWhole = false) const {
        return {(isWhole ? wholeId_ : id_).get(), sizeof(Pixel) == 1 ? painting::Source::PLACES : painting::Source::PLACES_OPACITIES, width, height, pixels_.data(), colors_.data(), isWhole};
    }

    template <typename PutColor>
    FromPalette<PutColor> from(const PutColor& put) const { return {colors_.data(), put}; }
    template <typename PutColor>
    void copy(Client& client, int x, int y, const PutColor& put) const { blit::copy(client, pixels_.data(), width, height, x + xOffset, y + yOffset, from(put)); }
};

struct PutOpacityAngled : PutOpacityBlended {
    PutOpacityAngled() : PutOpacityBlended{256} {}
};

typedef PaletteSprite<uint8_t, Put, PutBlended, Put, PutAlways> OpaquePaletteSprite;
typedef PaletteSprite<uint16_t, PutOpacity, PutOpacityBlended, PutOpacityAngled, PutOpacity> AlphaPaletteSprite;

// The number of each pixel's colour. False if there are more than 256.
template <typename Pixel>
bool findColors(const Array<int>& from, const Array<Pixel>& to, std::vector<int>& colors) {
    std::unordered_map<int, int> numbers;
    for (int i = 0; i < from.length(); i++) {
        const int color = sizeof(Pixel) == 1 ? from[i] : from[i] & 0xFFFFFF;
        const auto found = numbers.insert({color, (int)colors.size()});
        if (found.second) colors.push_back(color);
        if (colors.size() > 256) return false;
        to[i] = (Pixel)(found.first->second | (sizeof(Pixel) == 1 ? 0 : opacity(from[i]) << 8));
    }
    return true;
}

template <typename Made, typename Pixel>
Ref<Sprite> makeWithPalette(SoftwareSprite& sprite) {
    const Array<Pixel> pixels(sprite.pixels.length());
    std::vector<int> found;
    if (!findColors(sprite.pixels, pixels, found)) return Ref<Sprite>(&sprite);
    const Array<int> colors((int)found.size());
    std::copy(found.begin(), found.end(), colors.data());
    return makeRef<Made>(sprite, pixels, colors);
}

painting::Source sourceOf(const SoftwareSprite& sprite, bool isWhole = false) {
    return {(isWhole ? sprite.wholeId : sprite.id).get(), sprite.hasOpacity() ? painting::Source::OPACITIES : painting::Source::COLORS, sprite.width, sprite.height, sprite.pixels.data(), nullptr, isWhole, sprite.isBrief};
}

int clampColor(int value) { return std::max(1, std::min(value, 255)); }

} // namespace

SoftwareSprite::SoftwareSprite(int width, int height) : pixels(width * height) {
    this->width = innerWidth = width;
    this->height = innerHeight = height;
}

Ref<SoftwareSprite> SoftwareSprite::withoutEdges() const {
    int top = height, bottom = 0, left = width, right = 0;
    for (int y = 0; y < height; y++) {
        const int* const row = pixels.data() + y * width;
        int first = 0, last = width;
        while (first < width && row[first] == 0) first++;
        if (first == width) continue;
        while (row[last - 1] == 0) last--;
        top = std::min(top, y);
        bottom = y + 1;
        left = std::min(left, first);
        right = std::max(right, last);
    }
    if (bottom == 0) return nullptr;
    const Ref<SoftwareSprite> part = makeRef<SoftwareSprite>(right - left, bottom - top);
    for (int y = top; y < bottom; y++) std::copy_n(pixels.data() + y * width + left, right - left, part->pixels.data() + (y - top) * part->width);
    part->xOffset = xOffset + left;
    part->yOffset = yOffset + top;
    part->innerWidth = innerWidth;
    part->innerHeight = innerHeight;
    return part;
}

void SoftwareSprite::render(Client& client, int x, int y) {
    if (painting::draw(client, sourceOf(*this), x + xOffset, y + yOffset)) return;
    blit::copy(client, pixels.data(), width, height, x + xOffset, y + yOffset, Put());
}

void SoftwareSprite::renderAlpha(Client& client, int x, int y, int alpha) {
    if (painting::draw(client, sourceOf(*this), x + xOffset, y + yOffset, alpha)) return;
    blit::copy(client, pixels.data(), width, height, x + xOffset, y + yOffset, PutBlended{alpha});
}

void SoftwareSprite::renderHorizontalFlip(Client& client, int x, int y) {
    if (painting::drawMirrored(client, sourceOf(*this), x + innerWidth - width - xOffset, y + yOffset)) return;
    blit::copyMirrored(client, pixels.data(), width, height, x + innerWidth - width - xOffset, y + yOffset, Put());
}

void SoftwareSprite::renderResized(Client& client, int x, int y, int boxWidth, int boxHeight) {
    if (painting::drawStretched(client, sourceOf(*this), *this, x, y, boxWidth, boxHeight)) return;
    if (boxWidth > 0 && boxHeight > 0) blit::copyStretched(client, pixels.data(), width, stretch(x, y, boxWidth, boxHeight), Put());
}

void SoftwareSprite::renderAlpha(Client& client, int x, int y, int boxWidth, int boxHeight, int alpha) {
    if (painting::drawStretched(client, sourceOf(*this), *this, x, y, boxWidth, boxHeight, alpha)) return;
    if (boxWidth > 0 && boxHeight > 0) blit::copyStretched(client, pixels.data(), width, stretch(x, y, boxWidth, boxHeight), PutBlended{alpha});
}

void SoftwareSprite::renderAngled(Client& client, int x, int y, int angle, int zoom) {
    if (!painting::drawAngled(client, sourceOf(*this), *this, x, y, angle, zoom)) drawAngled(client, *this, pixels.data(), x, y, angle, zoom, Put());
}

void SoftwareSprite::drawPixels(Client& client, int x, int y) {
    if (painting::draw(client, sourceOf(*this, true), x + xOffset, y + yOffset)) return;
    blit::copy(client, pixels.data(), width, height, x + xOffset, y + yOffset, [](int& target, int pixel) { target = pixel; });
}

void SoftwareAlphaSprite::render(Client& client, int x, int y) {
    if (painting::draw(client, sourceOf(*this), x + xOffset, y + yOffset)) return;
    blit::copy(client, pixels.data(), width, height, x + xOffset, y + yOffset, PutOpacity());
}

void SoftwareAlphaSprite::renderAlpha(Client& client, int x, int y, int alpha) {
    if (painting::draw(client, sourceOf(*this), x + xOffset, y + yOffset, alpha)) return;
    blit::copy(client, pixels.data(), width, height, x + xOffset, y + yOffset, PutOpacityBlended{alpha});
}

void SoftwareAlphaSprite::renderHorizontalFlip(Client& client, int x, int y) {
    if (painting::drawMirrored(client, sourceOf(*this), x + innerWidth - width - xOffset, y + yOffset)) return;
    blit::copyMirrored(client, pixels.data(), width, height, x + innerWidth - width - xOffset, y + yOffset, PutOpacity());
}

void SoftwareAlphaSprite::renderResized(Client& client, int x, int y, int boxWidth, int boxHeight) {
    if (painting::drawStretched(client, sourceOf(*this), *this, x, y, boxWidth, boxHeight)) return;
    if (boxWidth > 0 && boxHeight > 0) blit::copyStretched(client, pixels.data(), width, stretch(x, y, boxWidth, boxHeight), PutOpacity());
}

void SoftwareAlphaSprite::renderAlpha(Client& client, int x, int y, int boxWidth, int boxHeight, int alpha) {
    if (painting::drawStretched(client, sourceOf(*this), *this, x, y, boxWidth, boxHeight, alpha)) return;
    if (boxWidth > 0 && boxHeight > 0) blit::copyStretched(client, pixels.data(), width, stretch(x, y, boxWidth, boxHeight), PutOpacityBlended{alpha});
}

void SoftwareAlphaSprite::renderAngled(Client& client, int x, int y, int angle, int zoom) {
    if (!painting::drawAngled(client, sourceOf(*this), *this, x, y, angle, zoom)) drawAngled(client, *this, pixels.data(), x, y, angle, zoom, PutOpacityBlended{256});
}

void SoftwareSprite::drawClipped(Client& client, int x, int y, ArrayView<const int> maskStarts, ArrayView<const int> maskWidths) {
    if (client.raster.clipBottom - client.raster.clipTop != maskStarts.length()) throw StateError();
    if (ChipPainter* const chip = client.raster.chip()) return chip->drawMasked(painting::clipOf(client), sourceOf(*this), x + xOffset, y + yOffset, maskStarts, maskWidths);
    blit::copyMasked(client, pixels.data(), width, height, x + xOffset, y + yOffset, maskStarts, maskWidths, Put());
}

void SoftwareSprite::drawRotatedFixed(Client& client, int x, int y, double angle) {
    if (ChipPainter* const chip = client.raster.chip()) return chip->drawTurned({x, y, x + 20, y + 20}, sourceOf(*this), {(float)x + 10, (float)y + 10, 15, 15, (float)std::sin(angle), (float)std::cos(angle)});
    const int sine = truncToInt(std::sin(angle) * 65536.0);
    const int cosine = truncToInt(std::cos(angle) * 65536.0);
    TurnedArea<const int*> area = turnedArea(client, *this, x, y, sine, cosine, 15 << 16, 15 << 16, 10, 10);
    for (int row = 0; row < 20; row++, area.nextRow())
        if (!area.nearest(0, 20)) return;
}

bool SoftwareSprite::renderRotated(Client& client, int x, int y, int width, int height, int anchorX, int anchorY, int angle, int zoom, ArrayView<const int> maskStarts, ArrayView<const int> maskWidths) {
    if (ChipPainter* const chip = client.raster.chip()) {
        const painting::Source source = sourceOf(*this);
        chip->drawTurnedMasked(&source, {(float)(x + width / 2), (float)(y + height / 2), (float)anchorX, (float)anchorY, (float)std::sin((double)angle / 326.11) * (float)zoom / 256, (float)std::cos((double)angle / 326.11) * (float)zoom / 256}, x, y, maskStarts, maskWidths, height);
        return true;
    }
    const int sine = (truncToInt(std::sin((double)angle / 326.11) * 65536.0) * zoom) >> 8;
    const int cosine = (truncToInt(std::cos((double)angle / 326.11) * 65536.0) * zoom) >> 8;
    TurnedArea<const int*> area = turnedArea(client, *this, x, y, sine, cosine, anchorX << 16, anchorY << 16, width / 2, height / 2);
    for (int row = 0; row < std::min(height, maskStarts.length()); row++, area.nextRow())
        if (!area.smooth(maskStarts[row], maskWidths[row], true)) return false;
    return true;
}

void SoftwareSprite::renderRotated(Client& client, int x, int y, int width, int height, int anchorX, int anchorY, int angle, ArrayView<const int> maskStarts, ArrayView<const int> maskWidths) {
    if (ChipPainter* const chip = client.raster.chip()) {
        const painting::Source source = sourceOf(*this);
        return chip->drawTurnedMasked(&source, {(float)(x + width / 2), (float)(y + height / 2), (float)anchorX, (float)anchorY, (float)std::sin((double)angle / 326.11), (float)std::cos((double)angle / 326.11)}, x, y, maskStarts, maskWidths, height);
    }
    const int sine = truncToInt(std::sin((double)angle / 326.11) * 65536.0);
    const int cosine = truncToInt(std::cos((double)angle / 326.11) * 65536.0);
    TurnedArea<const int*> area = turnedArea(client, *this, x, y, sine, cosine, anchorX << 16, anchorY << 16, width / 2, height / 2);
    for (int row = 0; row < std::min(height, maskStarts.length()); row++, area.nextRow())
        if (!area.smooth(maskStarts[row], maskWidths[row], false)) return;
}

SmallPicture::SmallPicture(const SoftwareSprite& from, int border) : width_(from.width), height_(from.height), border_(border), pixels_((width_ - 2 * border) * (height_ - 2 * border)) { become(from); }

void SmallPicture::become(const SoftwareSprite& from) {
    if (from.width != width_ || from.height != height_) throw SizeError();
    id_.changed();
    const int border = border_;
    const auto nearest = [](int value, int most) { return (value * most + 127) / 255; };
    uint16_t* to = pixels_.data();
    for (int y = border; y < height_ - border; y++) {
        for (int x = border; x < width_ - border; x++) {
            const int color = from.pixels[y * width_ + x];
            *to++ = (uint16_t)(nearest(color >> 16 & 0xFF, 31) << 11 | nearest(color >> 8 & 0xFF, 63) << 5 | nearest(color & 0xFF, 31));
        }
    }
}

bool SmallPicture::renderRotated(Client& client, int x, int y, int width, int height, int anchorX, int anchorY, int angle, int zoom, ArrayView<const int> maskStarts, ArrayView<const int> maskWidths) const {
    if (ChipPainter* const chip = client.raster.chip()) {
        chip->useMap(id_.get(), pixels_.data(), width_, height_, border_, (float)anchorX, (float)anchorY);
        chip->drawTurnedMasked(nullptr, {(float)(x + width / 2), (float)(y + height / 2), (float)anchorX, (float)anchorY, (float)std::sin((double)angle / 326.11) * (float)zoom / 256, (float)std::cos((double)angle / 326.11) * (float)zoom / 256}, x, y, maskStarts, maskWidths, height);
        return true;
    }
    const int sine = (truncToInt(std::sin((double)angle / 326.11) * 65536.0) * zoom) >> 8;
    const int cosine = (truncToInt(std::cos((double)angle / 326.11) * 65536.0) * zoom) >> 8;
    TurnedArea<SmallPixels> area(client, SmallPixels{pixels_.data(), width_, height_, border_}, width_ * height_, width_, x, y, sine, cosine, anchorX << 16, anchorY << 16, width / 2, height / 2);
    for (int row = 0; row < std::min(height, maskStarts.length()); row++, area.nextRow())
        if (!area.smooth(maskStarts[row], maskWidths[row], true)) return false;
    return true;
}

void SoftwareSprite::makeTarget(Client& client) { client.raster.setSize(pixels, width, height); }

void SoftwareSprite::flipHorizontal() {
    const Array<int> flipped = pixels.clone();  // others may use the old ones
    for (int y = 0; y < height; y++) std::reverse(flipped.data() + y * width, flipped.data() + (y + 1) * width);
    changed();
    pixels = flipped;
    xOffset = innerWidth - width - xOffset;
}

void SoftwareSprite::flipVertical() {
    const Array<int> flipped(width * height);
    for (int y = 0; y < height; y++) std::copy_n(pixels.data() + (height - 1 - y) * width, width, flipped.data() + y * width);
    changed();
    pixels = flipped;
    yOffset = innerHeight - height - yOffset;
}

// The pixels so far go to left, top of the new ones.
void SoftwareSprite::resize(int left, int top, int newWidth, int newHeight) {
    const Array<int> resized(newWidth * newHeight);
    for (int y = 0; y < height; y++) std::copy_n(pixels.data() + y * width, width, resized.data() + (y + top) * newWidth + left);
    changed();
    pixels = resized;
    width = newWidth;
    height = newHeight;
    xOffset -= left;
    yOffset -= top;
}

void SoftwareSprite::fillBox() {
    if (width != innerWidth || height != innerHeight) resize(xOffset, yOffset, innerWidth, innerHeight);
}

void SoftwareSprite::pad(int padding) {
    if (width == innerWidth && height == innerHeight) return;
    const int left = std::min(padding, xOffset), right = std::min(padding, innerWidth - xOffset - width);
    const int top = std::min(padding, yOffset), bottom = std::min(padding, innerHeight - yOffset - height);
    resize(left, top, width + left + right, height + top + bottom);
}

void SoftwareSprite::drawOutline(int rgb) {
    const Array<int> outlined = pixels.clone();
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            const int at = x + y * width;
            if (pixels[at] == 0 && ((x > 0 && pixels[at - 1] != 0) || (y > 0 && pixels[at - width] != 0)
                                    || (x < width - 1 && pixels[at + 1] != 0) || (y < height - 1 && pixels[at + width] != 0)))
                outlined[at] = rgb;
        }
    }
    changed();
    pixels = outlined;
}

void SoftwareSprite::drawShadow(int rgb) {
    changed();
    for (int y = height - 1; y > 0; y--) {
        for (int x = width - 1; x > 0; x--) {
            const int at = x + y * width;
            if (pixels[at] == 0 && pixels[at - width - 1] != 0) pixels[at] = rgb;
        }
    }
}

void SoftwareSprite::adjustRgb(int red, int green, int blue) {
    changed();
    for (int& pixel : pixels)
        if (pixel != 0) pixel = (clampColor(((pixel >> 16) & 0xFF) + red) << 16) + (clampColor(((pixel >> 8) & 0xFF) + green) << 8) + clampColor((pixel & 0xFF) + blue);
}

Ref<Sprite> SoftwareSprite::withPalette() {
    return hasOpacity() ? makeWithPalette<AlphaPaletteSprite, uint16_t>(*this) : makeWithPalette<OpaquePaletteSprite, uint8_t>(*this);
}

Array<int> SoftwareSprite::toFullImage() const {
    const Array<int> image(innerWidth * innerHeight);
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++)
            if (const int pixel = pixels[x + y * width]) image[x + xOffset + (y + yOffset) * innerWidth] = pixel | (int)0xFF000000;
    return image;
}

} // namespace rt4
