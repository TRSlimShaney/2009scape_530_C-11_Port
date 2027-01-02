#include "Smooth.h"

#include <algorithm>

#include "Chain.h"

namespace {

enum { PRIM = 0x00, RGBAQ = 0x01, UV = 0x03, XYZ2 = 0x05, TEX0 = 0x06, CLAMP = 0x08, TEX1 = 0x14, XYOFFSET = 0x18, PRMODECONT = 0x1A, TEXA = 0x3B, TEXFLUSH = 0x3F, SCISSOR = 0x40, ALPHA = 0x42, TEST = 0x47, FRAME = 0x4C, ZBUF = 0x4E };
enum { SPRITE = 6, WITH_TEXTURE = 1 << 4, BLENDED = 1 << 6, BY_PIXELS = 1 << 8 };
enum { COLORS = 0, NO_ALPHA = 1 };  // how a picture is read: NO_ALPHA takes it from TEXA, and 0 where the pixel is black
enum { MODULATE = 0, DECAL = 1, HIGHLIGHT = 2 };

const int ROWS = chain::HEIGHT / 2;                  // at a time: two pictures of these have as much room as all depths
const int AROUND = chain::DEPTHS, OFF = chain::DEPTHS + chain::PICTURE / 2;
const int STRIP = 64;                                // pixels: the chip reads the picture in parts of this width
const int ENOUGH = 5;                                // of 255: how much a pixel has to differ from the mean of it and those around
const uint32_t ONLY_ALPHA = 0x00FFFFFF, ONLY_COLORS = 0xFF000000;  // what stays

} // namespace

void Smooth::send(int page, int left, int top, int right, int bottom) {
    Packet& packet = packets_[page == 0 ? 0 : 1];
    if (packet.page != page || packet.left != left || packet.top != top || packet.right != right || packet.bottom != bottom) {
        page_ = packet.page = page;
        left_ = packet.left = left;
        top_ = packet.top = top;
        right_ = packet.right = right;
        bottom_ = packet.bottom = bottom;
        words_.clear();
        make();
        words_[0] = (uint64_t)1 << 60 | 1 << 15 | (uint64_t)(words_.size() / 2 - 1);
        packet.words = words_;
    }
    chain::direct(packet.words.data(), (int)packet.words.size() / 2);
}

void Smooth::make() {
    words_ = {0, 0xE};
    const auto set = [this](int address, uint64_t value) {
        words_.push_back(value);
        words_.push_back((uint64_t)address);
    };
    set(PRMODECONT, 1);
    set(ZBUF, (uint64_t)1 << 32);  // no depths
    set(XYOFFSET, 0);
    set(TEXA, (uint64_t)0x80 << 32 | 1 << 15 | 0x80);
    for (int from = top_; from < bottom_; from += ROWS) band(from, std::min(from + ROWS, bottom_));
}

void Smooth::band(int from, int until) {
    const auto set = [this](int address, uint64_t value) {
        words_.push_back(value);
        words_.push_back((uint64_t)address);
    };
    // Where the pictures have the band's first row. What is drawn comes from "texture", moved by 16ths of a pixel.
    const auto target = [&](int page, uint32_t stays) {
        const int down = page == page_ ? 0 : from;
        set(FRAME, (uint64_t)page | (uint64_t)(chain::WIDTH / 64) << 16 | (uint64_t)stays << 32);
        set(SCISSOR, (uint64_t)left_ | (uint64_t)(right_ - 1) << 16 | (uint64_t)(from - down) << 32 | (uint64_t)(until - down - 1) << 48);
        return down;
    };
    const auto texture = [&](int page, int format, int function) {
        set(TEXFLUSH, 0);
        set(TEX0, (uint64_t)page * 32 | (uint64_t)(chain::WIDTH / 64) << 14 | (uint64_t)format << 20 | (uint64_t)9 << 26 | (uint64_t)9 << 30 | (uint64_t)(format == NO_ALPHA) << 34 | (uint64_t)function << 35);
        const int down = page == page_ ? 0 : from;
        set(CLAMP, 2 | 2 << 2 | (uint64_t)left_ << 4 | (uint64_t)(right_ - 1) << 14 | (uint64_t)((page == page_ ? top_ : from) - down) << 24 | (uint64_t)((page == page_ ? bottom_ : until) - down - 1) << 34);
        return down;
    };
    const auto draw = [&](int kind, int down, int downInTexture, int moved) {
        set(PRIM, (uint64_t)(SPRITE | kind));
        for (int x = left_ / STRIP * STRIP; x < right_; x += STRIP) {
            const int start = std::max(x, left_), end = std::min(x + STRIP, right_);
            set(UV, (uint64_t)(start * 16 + moved) | (uint64_t)((from - downInTexture) * 16 + moved) << 16);
            set(XYZ2, (uint64_t)(start * 16) | (uint64_t)((from - down) * 16) << 16);
            set(UV, (uint64_t)(end * 16 + moved) | (uint64_t)((until - downInTexture) * 16 + moved) << 16);
            set(XYZ2, (uint64_t)(end * 16) | (uint64_t)((until - down) * 16) << 16);
        }
    };
    const auto color = [&](int all, int alpha) { set(RGBAQ, (uint64_t)0x3F800000 << 32 | (uint64_t)alpha << 24 | (uint64_t)(all * 0x010101)); };
    const auto mix = [&](int a, int b, int c, int d, int fixed) { set(ALPHA, (uint64_t)a | (uint64_t)b << 2 | (uint64_t)c << 4 | (uint64_t)d << 6 | (uint64_t)fixed << 32); };  // ((a - b) * c >> 7) + d
    enum { NEW = 0, OLD = 1, NOTHING = 2, FIXED = 2 };
    enum { MIDDLE = 8, NEAREST = 0, MEAN_OF_FOUR = 1 << 5 | 1 << 6 };

    // The mean of each pixel and those around it: of the four before and the four behind
    set(TEST, 0x30000);
    set(TEX1, MEAN_OF_FOUR);
    color(0x80, 0);
    int from1 = texture(page_, COLORS, DECAL), to = target(AROUND, 0);
    draw(WITH_TEXTURE | BY_PIXELS, to, from1, MIDDLE + 8);
    mix(NEW, OLD, FIXED, OLD, 0x40);
    draw(WITH_TEXTURE | BY_PIXELS | BLENDED, to, from1, MIDDLE - 8);

    // How much more the pixel is than that, and how much less, where it is enough. That gives the picture its opacity.
    set(TEX1, NEAREST);
    for (const bool isMore : {true, false}) {
        color(0x80, ENOUGH);
        from1 = texture(isMore ? AROUND : page_, COLORS, HIGHLIGHT);
        to = target(OFF, 0);
        draw(WITH_TEXTURE | BY_PIXELS, to, from1, MIDDLE);
        from1 = texture(isMore ? page_ : AROUND, COLORS, DECAL);
        mix(NEW, OLD, FIXED, NOTHING, 0x80);
        draw(WITH_TEXTURE | BY_PIXELS | BLENDED, to, from1, MIDDLE);
        from1 = texture(OFF, NO_ALPHA, DECAL);
        to = target(page_, ONLY_ALPHA);
        if (!isMore) set(TEST, 0x30000 | 1 | 6 << 1);  // adds to what is there
        draw(WITH_TEXTURE | BY_PIXELS, to, from1, MIDDLE);
        set(TEST, 0x30000);
    }

    // There it becomes the mean.
    from1 = texture(AROUND, COLORS, DECAL);
    to = target(page_, ONLY_COLORS);
    mix(NEW, OLD, OLD, OLD, 0);
    draw(WITH_TEXTURE | BY_PIXELS | BLENDED, to, from1, MIDDLE);
}
