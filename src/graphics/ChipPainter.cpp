#include "graphics/ChipPainter.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "core/Arithmetic.h"

namespace rt4 {

uint32_t PictureId::last_ = 0;

namespace {

enum { PRIM = 0x00, RGBAQ = 0x01, UV = 0x03, XYZ2 = 0x05, TEX0 = 0x06, CLAMP = 0x08, TEX1 = 0x14, XYOFFSET = 0x18, PRMODECONT = 0x1A, TEXA = 0x3B, TEXFLUSH = 0x3F, SCISSOR = 0x40, ALPHA = 0x42, DTHE = 0x45, COLCLAMP = 0x46, TEST = 0x47, PABE = 0x49, FBA = 0x4A, FRAME = 0x4C, ZBUF = 0x4E, BITBLTBUF = 0x50, TRXPOS = 0x51, TRXREG = 0x52, TRXDIR = 0x53 };
enum { LINE = 1, STRIP = 4, SPRITE = 6, TEXTURED = 1 << 4, BLENDED = 1 << 6, BY_PIXEL = 1 << 8 };
const int OFFSET = 1024;  // the picture's corner, where the chip's places begin
const int GAP = 1;        // pixels around each picture in the atlas, which repeat its edge

uint64_t make(uint64_t low, int shift, uint64_t high) { return low | high << shift; }

// std::floor is a function there, and slow.
int toFloor(float value) {
    const int whole = (int)value;
    return (float)whole > value ? whole - 1 : whole;
}
int toShown(float value) { return toFloor(value + 0.5f); }

// The color and the opacity, up to 128, of a source's pixel
inline uint32_t pixelOf(const ChipPainter::Source& source, int at, int& opacity) {
    typedef ChipPainter::Source Source;
    const auto byAlpha = [&opacity](int alpha) { opacity = (alpha + (alpha >> 7)) >> 1; };
    switch (source.kind) {
        case Source::COLORS: {
            const int color = static_cast<const int*>(source.pixels)[at];
            opacity = color != 0 || source.isWhole ? 128 : 0;
            return (uint32_t)color;
        }
        case Source::OPACITIES:
        case Source::GLOW: {
            const uint32_t color = (uint32_t)static_cast<const int*>(source.pixels)[at];
            byAlpha((int)(color >> 24));
            return color;
        }
        case Source::PLACES: {
            const int color = source.colors[static_cast<const uint8_t*>(source.pixels)[at]];
            opacity = color != 0 || source.isWhole ? 128 : 0;
            return (uint32_t)color;
        }
        case Source::PLACES_OPACITIES: {
            const uint16_t pixel = static_cast<const uint16_t*>(source.pixels)[at];
            byAlpha(pixel >> 8);
            return (uint32_t)source.colors[pixel & 0xFF];
        }
        case Source::INDEXED: {
            const uint8_t pixel = static_cast<const uint8_t*>(source.pixels)[at];
            opacity = pixel != 0 ? 128 : 0;
            return opacity != 0 ? (uint32_t)source.colors[pixel] : 0;
        }
        default:
            opacity = static_cast<const uint8_t*>(source.pixels)[at] != 0 ? 128 : 0;
            return 0x808080;  // the chip multiplies by the color / 128
    }
}

} // namespace

ChipPainter::ChipPainter(Chip& chip, int width, int height, const Places& places) : chip_(chip), shownWidth_(width), shownHeight_(height), places_(places), words_(WORDS * 2) {}

// ---- what the chip reads -------------------------------------------------------------------

void ChipPainter::closeTag() {
    if (tag_ < 0) return;
    words_[(size_t)tag_ * 2] = make((uint64_t)(used_ - tag_ - 1) | 1 << 15, 60, 1);  // pairs of a value and a register
    words_[(size_t)tag_ * 2 + 1] = 0xE;
    tag_ = -1;
}

void ChipPainter::flush() {
    closeTag();
    if (used_ > 0) chip_.send(words_.data(), used_);
    used_ = 0;
}

void ChipPainter::set(int address, uint64_t value) {
    if (used_ + 2 > WORDS) flush();
    if (tag_ < 0) tag_ = used_++;
    words_[(size_t)used_ * 2] = value;
    words_[(size_t)used_ * 2 + 1] = (uint64_t)address;
    used_++;
    counts.words++;
}

// With these the chip starts anew after every two corners, so it has to be told only once.
void ChipPainter::useSprites(int kind) {
    if (sprites_ == kind) return;
    set(PRIM, (uint64_t)kind);
    sprites_ = kind;
}

void ChipPainter::useOther(int kind) {
    set(PRIM, (uint64_t)kind);
    sprites_ = -1;
}

void ChipPainter::setColor(int rgb, int alpha) {
    const uint32_t color = (uint32_t)((rgb >> 16 & 0xFF) | (rgb & 0xFF00) | (rgb & 0xFF) << 16) | (uint32_t)std::min(alpha / 2, 255) << 24;
    if (hasColor_ && color == color_) return;
    hasColor_ = true;
    color_ = color;
    set(RGBAQ, make(color, 32, 0x3F800000));
}

void ChipPainter::setTexture(bool isMap) {
    usesMap_ = isMap;
    const uint64_t page = (uint64_t)(isMap ? places_.map : places_.atlas) * 32, width = (uint64_t)(isMap ? MAP_SIZE : ATLAS_WIDTH) / 64;
    // As large as it is wide, multiplied with the color and the opacity
    const uint64_t size = isMap ? 8 : 9, height = atlasHeight_ > ATLAS_WIDTH ? size + 1 : size;
    set(TEX0, page | width << 14 | (uint64_t)(isMap ? 2 : 0) << 20 | size << 26 | height << 30 | (uint64_t)1 << 34);
}

void ChipPainter::setScissor(const Clip& clip) {
    const auto inside = [](int value, int most) { return (uint64_t)std::max(0, std::min(value, most)); };
    const int left = toShown((float)clip.left * scaleX_), right = toShown((float)clip.right * scaleX_) - 1, top = toShown((float)clip.top * scaleY_), bottom = toShown((float)clip.bottom * scaleY_) - 1;
    set(SCISSOR, inside(left, shownWidth_ - 1) | inside(right, shownWidth_ - 1) << 16 | inside(top, shownHeight_ - 1) << 32 | inside(bottom, shownHeight_ - 1) << 48);
    isScissored_ = true;
}

void ChipPainter::noScissor() {
    if (!isScissored_) return;
    isScissored_ = false;
    set(SCISSOR, (uint64_t)(shownWidth_ - 1) << 16 | (uint64_t)(shownHeight_ - 1) << 48);
}

// In the shown picture, where a pixel's middle is half a pixel from its edge; XYOFFSET has that half.
void ChipPainter::corner(float x, float y) {
    const auto at = [](float value) { return (uint64_t)(toFloor(value * 16 + 0.5f) + OFFSET * 16) & 0xFFFF; };
    set(XYZ2, at(x) | at(y) << 16);
}

void ChipPainter::corner(float x, float y, float u, float v) {
    const auto at = [](float value) { return (uint64_t)std::max(0, (int)(value * 16 + 0.5f)) & 0x3FFF; };
    set(UV, at(u) | at(v) << 16);
    corner(x, y);
}

void ChipPainter::begin(int width, int height, bool isLarge) {
    width_ = width;
    height_ = height;
    const float scaleX = (float)shownWidth_ / (float)width, scaleY = (float)shownHeight_ / (float)height;
    const int atlasHeight = isLarge ? LARGE_HEIGHT : ATLAS_HEIGHT;
    if (scaleX != scaleX_ || scaleY != scaleY_ || atlasHeight != atlasHeight_) {
        clearAtlas();
        map_ = Map();
        atlasHeight_ = atlasHeight;
    }
    scaleX_ = scaleX;
    scaleY_ = scaleY;
    isOwnSize_ = scaleX == 1 && scaleY == 1;
    counts = Counts();
    if (narrows_.size() > 32) narrows_.clear();
    setUp();
}

// What the chip has to know before all else, as the scene uses it in its own way
void ChipPainter::setUp() {
    hasColor_ = false;
    isScissored_ = true;
    sprites_ = -1;
    set(PRMODECONT, 1);
    set(FRAME, (uint64_t)chip_.picturePage() | (uint64_t)(shownWidth_ / 64) << 16);
    set(ZBUF, (uint64_t)1 << 32);  // no depths
    set(XYOFFSET, (uint64_t)(OFFSET * 16 + 8) | (uint64_t)(OFFSET * 16 + 8) << 32);
    noScissor();
    set(TEST, 0x30000);
    set(ALPHA, 0x44);  // (source - target) * the source's opacity + target
    set(COLCLAMP, 1);
    set(DTHE, 0);
    set(PABE, 0);
    set(FBA, 0);
    set(CLAMP, 5);
    set(TEXA, (uint64_t)0x80 << 32);  // the map's pixels can't be seen through
    set(TEX1, 1 << 5 | 1 << 6);  // smooth
    setTexture(false);
}

void ChipPainter::end() {
    flush();
    chip_.finish();
}

// ---- shapes --------------------------------------------------------------------------------

void ChipPainter::fill(const Clip& clip, int x, int y, int width, int height, int rgb, int alpha) {
    const int left = std::max(x, clip.left), top = std::max(y, clip.top), right = std::min(x + width, clip.right), bottom = std::min(y + height, clip.bottom);
    if (left >= right || top >= bottom || alpha <= 0) return;
    counts.fills++;
    const int fromX = toShown((float)left * scaleX_), fromY = toShown((float)top * scaleY_);
    noScissor();
    setColor(rgb, alpha);
    useSprites(SPRITE | BLENDED);
    corner((float)fromX, (float)fromY);
    corner((float)std::max(fromX + 1, toShown((float)right * scaleX_)), (float)std::max(fromY + 1, toShown((float)bottom * scaleY_)));  // a thin line stays
}

void ChipPainter::drawLine(const Clip& clip, int x1, int y1, int x2, int y2, int rgb) {
    counts.fills++;
    setScissor(clip);
    setColor(rgb, 256);
    useOther(LINE);
    corner(((float)x1 + 0.5f) * scaleX_, ((float)y1 + 0.5f) * scaleY_);
    corner(((float)x2 + 0.5f) * scaleX_, ((float)y2 + 0.5f) * scaleY_);
}

void ChipPainter::fillShape(const Clip& clip, const int (&x)[4], const int (&y)[4], int rgb) {
    counts.fills++;
    setScissor(clip);
    setColor(rgb, 256);
    useOther(STRIP);
    for (const int i : {0, 1, 3, 2}) corner((float)x[i] * scaleX_, (float)y[i] * scaleY_);
}

void ChipPainter::drawScene(int x, int y, int width, int height) {
    const int left = std::max(x, 0), top = std::max(y, 0), right = std::min(x + width, width_), bottom = std::min(y + height, height_);
    if (left >= right || top >= bottom) return;
    flush();
    chip_.drawScene(left, top, right - left, bottom - top);
    setUp();
}

// ---- the atlas -----------------------------------------------------------------------------

// As high up as it goes, on what is there already
bool ChipPainter::takeRoom(int width, int height, Spot& spot) {
    const int columns = (width + STEP - 1) / STEP;
    int best = atlasHeight_, at = -1;
    for (int from = 0; from + columns <= COLUMNS; from++) {
        int top = 0;
        for (int i = from; i < from + columns && top < best; i++) top = std::max<int>(top, filledTo_[i]);
        if (top >= best || top + height > atlasHeight_) continue;
        best = top;
        at = from;
    }
    if (at == -1) return false;
    std::fill_n(filledTo_ + at, columns, (uint16_t)(best + height));
    spot = {(uint16_t)(at * STEP), (uint16_t)best, (uint16_t)width, (uint16_t)height};
    return true;
}

void ChipPainter::clearAtlas() {
    spots_.clear();
    briefOnes_.clear();
    std::fill_n(known_, +KNOWN, Known());
    std::fill_n(filledTo_, +COLUMNS, (uint16_t)0);
}

// In its own size. "made_" has GAP more on each side.
void ChipPainter::copy(const Source& source, int left, int top, int width, int height) {
    const int stride = width + 2 * GAP;
    made_.assign((size_t)stride * (size_t)(height + 2 * GAP), 0);
    bool hasEmpty = false;
    for (int y = 0; y < height; y++) {
        uint32_t* const to = made_.data() + (y + GAP) * stride + GAP;
        const int from = (top + y) * source.width + left;
        for (int x = 0; x < width; x++) {
            int opacity;
            const uint32_t color = pixelOf(source, from + x, opacity);
            if (opacity == 0 && source.kind != Source::GLOW) hasEmpty = true;
            else to[x] = (color >> 16 & 0xFF) | (color & 0xFF00) | (color & 0xFF) << 16 | (uint32_t)opacity << 24;
        }
    }
    if (hasEmpty) fillEmpty(source, width, height);
}

// Each pixel is the average of what it covers.
void ChipPainter::shrink(const Source& source, int left, int top, int width, int height, int toWidth, int toHeight) {
    const int stride = toWidth + 2 * GAP;
    made_.assign((size_t)stride * (size_t)(toHeight + 2 * GAP), 0);
    bool hasEmpty = false;
    // How much of each row and column, in 256ths of a pixel: at most PART * PART * 256
    const auto begins = [](int at, int size, int toSize) { return at * size * 256 / toSize; };
    for (int y = 0; y < toHeight; y++) {
        const int fromY = begins(y, height, toHeight), untilY = begins(y + 1, height, toHeight);
        for (int x = 0; x < toWidth; x++) {
            const int fromX = begins(x, width, toWidth), untilX = begins(x + 1, width, toWidth);
            uint32_t red = 0, green = 0, blue = 0, opacities = 0, all = 0;
            for (int row = fromY >> 8; row << 8 < untilY; row++) {
                const int down = std::min(untilY, (row + 1) << 8) - std::max(fromY, row << 8);
                for (int column = fromX >> 8; column << 8 < untilX; column++) {
                    const uint32_t part = (uint32_t)((std::min(untilX, (column + 1) << 8) - std::max(fromX, column << 8)) * down) >> 8;
                    int opacity;
                    const uint32_t color = pixelOf(source, (top + row) * source.width + left + column, opacity);
                    const uint32_t weight = part * (uint32_t)opacity >> 4;
                    all += part;
                    opacities += part * (uint32_t)opacity;
                    red += (color >> 16 & 0xFF) * weight;
                    green += (color >> 8 & 0xFF) * weight;
                    blue += (color & 0xFF) * weight;
                }
            }
            const uint32_t weights = opacities >> 4, half = weights / 2;
            uint32_t& to = made_[(size_t)((y + GAP) * stride + x + GAP)];
            if (weights == 0) hasEmpty = true;
            else to = std::min<uint32_t>((red + half) / weights, 255u) | std::min<uint32_t>((green + half) / weights, 255u) << 8 | std::min<uint32_t>((blue + half) / weights, 255u) << 16 | std::min<uint32_t>((opacities + all / 2) / std::max<uint32_t>(all, 1), 128u) << 24;
        }
    }
    if (hasEmpty) fillEmpty(source, toWidth, toHeight);
}

void ChipPainter::fillEmpty(const Source& source, int toWidth, int toHeight) {
    const int stride = toWidth + 2 * GAP;
    if (source.kind == Source::MASK) {
        for (uint32_t& pixel : made_) if (pixel == 0) pixel = 0x808080;
    } else {  // takes a neighbor's color, which the chip mixes in at the edge
        filled_ = made_;
        for (int y = GAP; y < toHeight + GAP; y++) {
            for (int x = GAP; x < toWidth + GAP; x++) {
                const size_t at = (size_t)(y * stride + x);
                if (made_[at] >> 24 != 0) continue;
                for (const int beside : {-1, 1, -stride, stride, -stride - 1, -stride + 1, stride - 1, stride + 1}) {
                    const uint32_t other = made_[(size_t)((int)at + beside)];
                    if (other >> 24 == 0) continue;
                    filled_[at] = other & 0xFFFFFF;
                    break;
                }
            }
        }
        made_.swap(filled_);
    }
}

// What the chip mixes in at the picture's edge is what is there.
void ChipPainter::repeatEdges(int toWidth, int toHeight) {
    const int stride = toWidth + 2 * GAP;
    for (int y = GAP; y < toHeight + GAP; y++) {
        made_[(size_t)(y * stride)] = made_[(size_t)(y * stride + 1)];
        made_[(size_t)(y * stride + stride - 1)] = made_[(size_t)(y * stride + stride - 2)];
    }
    std::copy_n(made_.begin() + stride, stride, made_.begin());
    std::copy_n(made_.end() - 2 * stride, stride, made_.end() - stride);
}

void ChipPainter::upload(int page, int bufferWidth, bool isHalf, int x, int y, int width, int height, const void* pixels) {
    counts.uploads++;
    set(BITBLTBUF, (uint64_t)(page * 32) << 32 | (uint64_t)(bufferWidth / 64) << 48 | (uint64_t)(isHalf ? 2 : 0) << 56);
    set(TRXPOS, (uint64_t)x << 32 | (uint64_t)y << 48);
    set(TRXREG, (uint64_t)width | (uint64_t)height << 32);
    set(TRXDIR, 0);
    counts.words -= 4;
    closeTag();
    const uint8_t* from = static_cast<const uint8_t*>(pixels);
    int left = width * height * (isHalf ? 2 : 4);
    counts.uploaded += left;
    while (left > 0) {
        if (used_ + 2 > WORDS) flush();
        const int words = std::min((left + 15) / 16, WORDS - used_ - 1), bytes = std::min(words * 16, left);
        words_[(size_t)used_ * 2] = make((uint64_t)words | 1 << 15, 58, 2);  // pixels
        words_[(size_t)used_ * 2 + 1] = 0;
        std::memcpy(&words_[(size_t)(used_ + 1) * 2], from, (size_t)bytes);
        used_ += words + 1;
        from += bytes;
        left -= bytes;
    }
    set(TEXFLUSH, 0);
}

ChipPainter::Spot ChipPainter::place(const Source& source, int column, int row, bool isSmaller) {
    const uint64_t key = (uint64_t)source.id << 24 | (uint64_t)(row * 64 + column) << 1 | (isSmaller ? 1 : 0);
    const auto found = spots_.find(key);
    if (found != spots_.end()) return found->second;
    const int left = column * PART, top = row * PART, width = std::min<int>(source.width - left, PART), height = std::min<int>(source.height - top, PART);
    const auto smaller = [](int size, float scale) { return std::max(1, (int)std::ceil((float)size * scale - 0.01f)); };
    const int toWidth = isSmaller ? smaller(width, std::min(scaleX_, 1.0f)) : width, toHeight = isSmaller ? smaller(height, std::min(scaleY_, 1.0f)) : height;
    // The chip does everything in order, so a place can be used again as soon as the last one in it was drawn.
    const auto rounded = [&source](int size) { return source.isBrief ? (size + 31) / 32 * 32 : size; };
    const uint64_t placeKey = source.isBrief ? ~0ull - (uint64_t)(rounded(toWidth) * 1024 + rounded(toHeight)) : key;
    const auto shared = source.isBrief ? spots_.find(placeKey) : spots_.end();
    if (shared != spots_.end() && briefOnes_[placeKey] == key) return shared->second;
    if (toWidth == width && toHeight == height) copy(source, left, top, width, height);
    else shrink(source, left, top, width, height, toWidth, toHeight);
    repeatEdges(toWidth, toHeight);
    Spot spot;
    if (shared != spots_.end()) {
        spot = {(uint16_t)(shared->second.x - GAP), (uint16_t)(shared->second.y - GAP), (uint16_t)(toWidth + 2 * GAP), (uint16_t)(toHeight + 2 * GAP)};
    } else if (!takeRoom(rounded(toWidth) + 2 * GAP, rounded(toHeight) + 2 * GAP, spot)) {  // what was drawn with the others comes before this
        counts.cleared++;
        clearAtlas();
        takeRoom(rounded(toWidth) + 2 * GAP, rounded(toHeight) + 2 * GAP, spot);
    }
    spot.width = (uint16_t)(toWidth + 2 * GAP);
    spot.height = (uint16_t)(toHeight + 2 * GAP);
    upload(places_.atlas, ATLAS_WIDTH, false, spot.x, spot.y, spot.width, spot.height, made_.data());
    spot = {(uint16_t)(spot.x + GAP), (uint16_t)(spot.y + GAP), (uint16_t)toWidth, (uint16_t)toHeight};
    spots_[placeKey] = spot;
    if (source.isBrief) briefOnes_[placeKey] = key;
    return spot;
}

// ---- pictures ------------------------------------------------------------------------------

// Nearly all there is when the picture is as large as the television shows it: nothing is made larger or smaller, and the source
// is in one piece. The same as below comes out.
void ChipPainter::drawOwnSize(const Source& source, float left, float top, float right, float bottom, float toU, float toV) {
    Known& known = known_[source.id * 2654435761u >> 24];
    if (known.id != source.id) {
        const Spot spot = place(source, 0, 0, true);  // which may clear them
        known = {source.id, spot};
    }
    noScissor();
    useSprites(SPRITE | TEXTURED | BLENDED | BY_PIXEL);
    if (used_ + 5 > WORDS) flush();
    if (tag_ < 0) tag_ = used_++;
    const auto inTexture = [](float value) { return (uint64_t)((int)(value * 16 + 0.5f) & 0x3FFF); };
    const auto inPicture = [](float value) { return (uint64_t)(((int)(value * 16 + 0.5f) + OFFSET * 16) & 0xFFFF); };  // never below 0
    toU += (float)known.spot.x;
    toV += (float)known.spot.y;
    uint64_t* const to = &words_[(size_t)used_ * 2];
    to[0] = inTexture(left + toU) | inTexture(top + toV) << 16;
    to[1] = UV;
    to[2] = inPicture(left) | inPicture(top) << 16;
    to[3] = XYZ2;
    to[4] = inTexture(right + toU) | inTexture(bottom + toV) << 16;
    to[5] = UV;
    to[6] = inPicture(right) | inPicture(bottom) << 16;
    to[7] = XYZ2;
    used_ += 4;
    counts.words += 4;
    counts.pictures++;
}

// Where a wide picture has the longest run of equal columns, if that is most of it. Three of them stay, so that the one between
// has its like on both sides, where the chip mixes in some of it.
const ChipPainter::Narrow& ChipPainter::narrowOf(const Source& source) {
    Narrow& narrow = narrows_[source.id];
    if (narrow.isKnown) return narrow;
    narrow.isKnown = true;
    const int size = source.kind <= Source::GLOW ? 4 : source.kind == Source::PLACES_OPACITIES ? 2 : 1, stride = source.width * size;
    const uint8_t* const pixels = static_cast<const uint8_t*>(source.pixels);
    int from = 0, best = 0, length = 0;
    for (int x = 1; x <= source.width; x++) {
        bool isEqual = x < source.width;
        for (int y = 0; isEqual && y < source.height; y++) isEqual = std::memcmp(pixels + y * stride + x * size, pixels + y * stride + (x - 1) * size, (size_t)size) == 0;
        if (isEqual) continue;
        if (x - from > length) {
            best = from;
            length = x - from;
        }
        from = x;
    }
    if (length < source.width / 2) return narrow;
    narrow.left = best + 1;
    narrow.middle = length - 2;
    narrow.width = source.width - length + 3;
    narrow.pixels.resize((size_t)(narrow.width * source.height * size));
    uint8_t* to = narrow.pixels.data();
    for (int y = 0; y < source.height; y++) {
        const uint8_t* const row = pixels + y * stride;
        const int before = (narrow.left + 1) * size, after = narrow.width * size - before;
        std::memcpy(to, row, (size_t)before);
        std::memcpy(to + before, row + stride - after, (size_t)after);
        to += before + after;
    }
    return narrow;
}

// "x" is where the source's own left edge would be.
void ChipPainter::drawNarrow(const Clip& clip, const Source& source, const Narrow& narrow, float x, float y, float height, float u, float u2, float v, float v2, int alpha, int tint) {
    Source part = source;
    part.id = narrow.id.get();
    part.width = narrow.width;
    part.pixels = narrow.pixels.data();
    const float left = (float)narrow.left, middle = (float)narrow.middle, right = left + middle;
    const float until = std::min(u2, left), from = std::max(u, right);
    draw(clip, part, x + u, y, until - u, height, u, v, until, v2, alpha, tint);
    const float first = std::max(u, left), last = std::min(u2, right);
    draw(clip, part, x + first, y, last - first, height, left, v, left + 1, v2, alpha, tint);
    draw(clip, part, x + from, y, u2 - from, height, from - middle + 1, v, u2 - middle + 1, v2, alpha, tint);
}

void ChipPainter::draw(const Clip& clip, const Source& source, float x, float y, float width, float height, float u, float v, float u2, float v2, int alpha, int tint) {
    if (width <= 0 || height <= 0 || alpha <= 0) return;
    const float left = std::max(x, (float)clip.left), top = std::max(y, (float)clip.top), right = std::min(x + width, (float)clip.right), bottom = std::min(y + height, (float)clip.bottom);
    if (left >= right || top >= bottom) return;
    setColor(source.kind == Source::MASK ? tint : (tint >> 1 & 0x7F7F7F) + (tint >> 7 & 0x010101), alpha);
    if (isOwnSize_ && u2 - u == width && v2 - v == height && source.width <= PART && source.height <= PART && !source.isBrief && u >= 0 && v >= 0 && u2 <= (float)source.width && v2 <= (float)source.height && clip.left >= 0 && clip.top >= 0) {
        return drawOwnSize(source, left, top, right, bottom, u - x, v - y);
    }
    if (isOwnSize_ && source.width > PART && u2 - u == width && v2 - v == height && !source.isBrief) {
        const Narrow& narrow = narrowOf(source);
        if (narrow.left > 0) return drawNarrow(clip, source, narrow, x - u, y, height, u, u2, v, v2, alpha, tint);
    }
    if (source.kind == Source::MASK && !isOwnSize_ && left == x && top == y && right == x + width && bottom == y + height && width == (float)source.width && height == (float)source.height && source.width <= PART && source.height <= PART) {
        // A whole letter, made smaller: on whole pixels, or its thin lines would be lost between them
        const Spot spot = place(source, 0, 0, true);
        const float shownX = (float)toShown(x * scaleX_), shownY = (float)toShown(y * scaleY_);
        counts.pictures++;
        noScissor();
        useSprites(SPRITE | TEXTURED | BLENDED | BY_PIXEL);
        corner(shownX, shownY, spot.x, spot.y);
        corner(shownX + (float)spot.width, shownY + (float)spot.height, (float)(spot.x + spot.width), (float)(spot.y + spot.height));
        return;
    }
    const float stepU = (u2 - u) / width, stepV = (v2 - v) / height;
    const auto columnOf = [](float at) { return (int)at / PART; };
    const float fromU = u + (left - x) * stepU, toU = u + (right - x) * stepU, fromV = v + (top - y) * stepV, toV = v + (bottom - y) * stepV;
    const int firstColumn = columnOf(std::min(fromU, toU)), lastColumn = columnOf(std::max(fromU, toU) - 0.001f), firstRow = columnOf(fromV), lastRow = columnOf(toV - 0.001f);
    noScissor();
    for (int row = firstRow; row <= lastRow; row++) {
        for (int column = firstColumn; column <= lastColumn; column++) {
            const Spot spot = place(source, column, row, source.kind != Source::GLOW);
            const int partWidth = std::min<int>(source.width - column * PART, PART), partHeight = std::min<int>(source.height - row * PART, PART);
            // The part of the area that this has
            float fromX = left, untilX = right, fromY = top, untilY = bottom;
            const float edge = x + ((float)(column * PART) - u) / stepU, other = x + ((float)(column * PART + partWidth) - u) / stepU;
            fromX = std::max(fromX, std::min(edge, other));
            untilX = std::min(untilX, std::max(edge, other));
            fromY = std::max(fromY, y + ((float)(row * PART) - v) / stepV);
            untilY = std::min(untilY, y + ((float)(row * PART + partHeight) - v) / stepV);
            if (fromX >= untilX || fromY >= untilY) continue;
            const float scaleU = (float)spot.width / (float)partWidth, scaleV = (float)spot.height / (float)partHeight;
            const auto placeU = [&](float at) { return (float)spot.x + (u + (at - x) * stepU - (float)(column * PART)) * scaleU; };
            const auto placeV = [&](float at) { return (float)spot.y + (v + (at - y) * stepV - (float)(row * PART)) * scaleV; };
            counts.pictures++;
            useSprites(SPRITE | TEXTURED | BLENDED | BY_PIXEL);
            corner(fromX * scaleX_, fromY * scaleY_, placeU(fromX), placeV(fromY));
            corner(untilX * scaleX_, untilY * scaleY_, placeU(untilX), placeV(untilY));
        }
    }
}

void ChipPainter::drawMasked(const Clip& clip, const Source& source, int x, int y, ArrayView<const int> starts, ArrayView<const int> widths, int tint) {
    const int top = std::max(y, clip.top), bottom = std::min(std::min(y + source.height, clip.bottom), clip.top + starts.length());
    const int left = std::max(x, clip.left), right = std::min(x + source.width, clip.right);
    // Rows with the same part of the source inside the mask go together: mostly all of them.
    int first = top, from = 0, until = -1;
    const auto drawRows = [&](int end) {
        if (until > from && end > first) draw(clip, source, (float)from, (float)first, (float)(until - from), (float)(end - first), (float)(from - x), (float)(first - y), (float)(until - x), (float)(end - y), 256, tint);
        first = end;
    };
    for (int row = top; row < bottom; row++) {
        const int line = row - clip.top, rowFrom = std::max(left, clip.left + starts[line]), rowUntil = std::min(right, clip.left + starts[line] + widths[line]);
        if (rowFrom != from || rowUntil != until) {
            drawRows(row);
            from = rowFrom;
            until = rowUntil;
        }
    }
    drawRows(bottom);
}

void ChipPainter::drawTurned(const Clip& clip, const Source& source, const Turn& turn) {
    const float size = turn.sine * turn.sine + turn.cosine * turn.cosine;
    if (size <= 0 || source.width > PART || source.height > PART) return;
    const Spot spot = place(source, 0, 0, false);
    counts.turned++;
    setScissor(clip);
    setColor(0x808080, 256);
    useOther(STRIP | TEXTURED | BLENDED | BY_PIXEL);
    for (int i = 0; i < 4; i++) {
        const float u = i & 1 ? (float)source.width : 0, v = i & 2 ? (float)source.height : 0, du = u - turn.middleU, dv = v - turn.middleV;
        corner((turn.x + (du * turn.cosine + dv * turn.sine) / size) * scaleX_, (turn.y + (dv * turn.cosine - du * turn.sine) / size) * scaleY_, (float)spot.x + u, (float)spot.y + v);
    }
}

void ChipPainter::drawTurnedMasked(const Source* source, const Turn& turn, int x, int y, ArrayView<const int> starts, ArrayView<const int> widths, int rows) {
    float left = 0, top = 0, width, height;
    if (source != nullptr) {
        if (source->width > PART || source->height > PART) return;
        const Spot spot = place(*source, 0, 0, false);
        left = spot.x;
        top = spot.y;
        width = spot.width;
        height = spot.height;
    } else {
        left = -(float)map_.left;
        top = -(float)map_.top;
        width = map_.width;
        height = map_.height;
        setTexture(true);
    }
    counts.turned++;
    noScissor();
    setColor(0x808080, 256);
    rows = std::min(rows, starts.length());
    const float mostU = source != nullptr ? left + width : (float)MAP_SIZE, mostV = source != nullptr ? top + height : (float)MAP_SIZE;
    const auto put = [&](int at, int row) {
        const float dx = (float)at - turn.x, dy = (float)row - turn.y;
        const float u = left + turn.middleU + dx * turn.cosine + dy * turn.sine, v = top + turn.middleV + dy * turn.cosine - dx * turn.sine;
        corner((float)at * scaleX_, (float)row * scaleY_, std::min(u, mostU), std::min(v, mostV));
    };
    // The mask's edges are straight for a while: a strip between both, with corners only where one of them turns
    for (int row = 0; row < rows;) {
        if (widths[row] <= 0) {
            row++;
            continue;
        }
        useOther(STRIP | TEXTURED | BLENDED | BY_PIXEL);
        while (row < rows && widths[row] > 0) {
            int next = row + 1;
            while (next < rows && starts[next] == starts[row] && widths[next] == widths[row]) next++;
            for (const int at : {row, next}) {
                put(x + starts[row], y + at);
                put(x + starts[row] + widths[row], y + at);
            }
            row = next;
        }
    }
    if (source == nullptr) setTexture(false);
}

void ChipPainter::useMap(uint32_t id, const uint16_t* pixels, int width, int height, int border, float middleU, float middleV) {
    // What is seen is at most this far away.
    const int REACH = 100;
    const int u = (int)middleU, v = (int)middleV;
    if (map_.id == id && u - REACH >= map_.left && v - REACH >= map_.top && u + REACH <= map_.left + MAP_SIZE && v + REACH <= map_.top + MAP_SIZE) return;
    map_.id = id;
    map_.left = u - MAP_SIZE / 2;
    map_.top = v - MAP_SIZE / 2;
    map_.width = map_.height = MAP_SIZE;
    std::vector<uint16_t> part(MAP_SIZE * MAP_SIZE, 0x8000);
    const int across = width - 2 * border, down = height - 2 * border;
    for (int y = 0; y < MAP_SIZE; y++) {
        const int from = map_.top + y - border;
        if (from < 0 || from >= down) continue;
        for (int x = std::max(0, border - map_.left); x < std::min<int>(MAP_SIZE, border + across - map_.left); x++) {
            const int pixel = pixels[from * across + map_.left + x - border];
            part[(size_t)(y * MAP_SIZE + x)] = (uint16_t)(pixel >> 11 | (pixel >> 6 & 31) << 5 | (pixel & 31) << 10 | 0x8000);
        }
    }
    upload(places_.map, MAP_SIZE, true, 0, 0, MAP_SIZE, MAP_SIZE, part.data());
}

} // namespace rt4
