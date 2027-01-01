#include "graphics/ChipScreen.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "client/Client.h"
#include "core/Errors.h"
#include "graphics/SoftwareRaster.h"

namespace rt4 {

namespace {

enum { PAGES = 512, ATLAS = 256, MAP = 480 };

} // namespace

ChipScreen::ChipScreen(Client& client, int width, int height) : painter(*this, width, height, ChipPainter::Places{ATLAS, MAP}), width(width), height(height), client_(client), memory_(PAGES * 2048) {}

void ChipScreen::send(const uint64_t* words, int count) {
    const uint64_t* const end = words + count * 2;
    while (words < end) {
        const int loops = (int)(words[0] & 0x7FFF), format = (int)(words[0] >> 58 & 3);
        if (format == 0) {
            if (words[0] >> 60 != 1 || words[1] != 0xE) throw StateError();
            words += 2;
            for (int i = 0; i < loops; i++, words += 2) set((int)words[1], words[0]);
        } else if (format == 2) {
            words += 2;
            transfer(words, loops);
            words += loops * 2;
        } else {
            throw StateError();
        }
    }
    if (words != end) throw StateError();
}

void ChipScreen::transfer(const uint64_t* words, int count) {
    const uint64_t to = registers_[0x50], size = registers_[0x52], from = registers_[0x51];
    const bool isHalf = (to >> 56 & 63) == 2;
    const int base = (int)(to >> 32 & 0x3FFF) * 64, stride = (int)(to >> 48 & 63) * 64, across = (int)(size & 0xFFF), left = (int)(from >> 32 & 0x7FF), top = (int)(from >> 48 & 0x7FF);
    for (int i = 0; i < count * (isHalf ? 8 : 4) && sent_ < toSend_; i++, sent_++) {
        const size_t at = (size_t)((top + sent_ / across) * stride + left + sent_ % across);
        if (isHalf) reinterpret_cast<uint16_t*>(&memory_.at((size_t)base))[at] = reinterpret_cast<const uint16_t*>(words)[i];
        else memory_.at((size_t)base + at) = reinterpret_cast<const uint32_t*>(words)[i];
    }
}

void ChipScreen::set(int address, uint64_t value) {
    registers_[address & 127] = value;
    if (address == 0) count_ = 0;
    if (address == 0x53) {
        if (sent_ < toSend_) throw StateError();  // the last one isn't complete
        sent_ = 0;
        toSend_ = (int)(registers_[0x52] & 0xFFF) * (int)(registers_[0x52] >> 32 & 0xFFF);
    }
    if (address != 5) return;
    const uint64_t offset = registers_[0x18], uv = registers_[3];
    const Corner corner = {(int)(value & 0xFFFF) - (int)(offset & 0xFFFF), (int)(value >> 16 & 0xFFFF) - (int)(offset >> 32 & 0xFFFF), (int)(uv & 0x3FFF), (int)(uv >> 16 & 0x3FFF)};
    const int kind = (int)registers_[0] & 7;
    if (kind == 6 || kind == 1) {
        corners_[count_++] = corner;
        if (count_ < 2) return;
        count_ = 0;
        kind == 6 ? sprite(corners_[0], corners_[1]) : line(corners_[0], corners_[1]);
        return;
    }
    if (kind != 4) throw StateError();
    if (count_ == 3) {
        corners_[0] = corners_[1];
        corners_[1] = corners_[2];
        count_ = 2;
    }
    corners_[count_++] = corner;
    if (count_ == 3) triangle(corners_[0], corners_[1], corners_[2]);
}

uint32_t ChipScreen::texel(int u, int v) const {
    const uint64_t texture = registers_[6];
    const int base = (int)(texture & 0x3FFF) * 64, stride = (int)(texture >> 14 & 63) * 64, across = 1 << (texture >> 26 & 15), down = 1 << (texture >> 30 & 15);
    u = std::max(0, std::min(u, across - 1));
    v = std::max(0, std::min(v, down - 1));
    if ((texture >> 20 & 63) == 0) return memory_[(size_t)(base + v * stride + u)];
    const uint32_t pixel = reinterpret_cast<const uint16_t*>(&memory_[(size_t)base])[v * stride + u];
    return (pixel & 31) << 3 | (pixel >> 5 & 31) << 11 | (pixel >> 10 & 31) << 19 | (pixel >> 15) << 31;
}

void ChipScreen::put(int x, int y, float u, float v) {
    const uint64_t scissor = registers_[0x40];
    if (x < (int)(scissor & 0x7FF) || x > (int)(scissor >> 16 & 0x7FF) || y < (int)(scissor >> 32 & 0x7FF) || y > (int)(scissor >> 48 & 0x7FF)) return;
    filled++;
    const uint32_t color = (uint32_t)registers_[1], mode = (uint32_t)registers_[0];
    int source[4];
    for (int i = 0; i < 4; i++) source[i] = (int)(color >> (i * 8) & 0xFF);
    if (mode & 16) {
        const int u16 = (int)std::floor(u) - 8, v16 = (int)std::floor(v) - 8, right = u16 & 15, below = v16 & 15;
        const uint32_t four[] = {texel(u16 >> 4, v16 >> 4), texel((u16 >> 4) + 1, v16 >> 4), texel(u16 >> 4, (v16 >> 4) + 1), texel((u16 >> 4) + 1, (v16 >> 4) + 1)};
        const int weights[] = {(16 - right) * (16 - below), right * (16 - below), (16 - right) * below, right * below};
        for (int i = 0; i < 4; i++) {
            int sum = 0;
            for (int j = 0; j < 4; j++) sum += (int)(four[j] >> (i * 8) & 0xFF) * weights[j];
            source[i] = std::min((sum >> 8) * source[i] >> 7, 255);
        }
    }
    const uint64_t frame = registers_[0x4C];
    uint32_t& target = memory_.at((size_t)((int)(frame & 0x1FF) * 2048 + y * (int)(frame >> 16 & 63) * 64 + x));
    uint32_t result = (uint32_t)source[3] << 24;
    for (int i = 0; i < 3; i++) {
        const int before = (int)(target >> (i * 8) & 0xFF);
        const int value = mode & 64 ? ((source[i] - before) * source[3] >> 7) + before : source[i];
        result |= (uint32_t)std::max(0, std::min(value, 255)) << (i * 8);
    }
    target = result;
}

void ChipScreen::sprite(const Corner& a, const Corner& b) {
    const float stepU = b.x == a.x ? 0 : (float)(b.u - a.u) / (float)(b.x - a.x), stepV = b.y == a.y ? 0 : (float)(b.v - a.v) / (float)(b.y - a.y);
    for (int y = (a.y + 15) >> 4; y << 4 < b.y; y++)
        for (int x = (a.x + 15) >> 4; x << 4 < b.x; x++) put(x, y, (float)a.u + (float)((x << 4) - a.x) * stepU, (float)a.v + (float)((y << 4) - a.y) * stepV);
}

void ChipScreen::triangle(const Corner& a, const Corner& b, const Corner& c) {
    const auto across = [](const Corner& from, const Corner& to, int x, int y) { return (int64_t)(to.x - from.x) * (y - from.y) - (int64_t)(to.y - from.y) * (x - from.x); };
    const int64_t size = across(a, b, c.x, c.y);
    if (size == 0) return;
    if (size < 0) return triangle(a, c, b);
    const auto isFirst = [](const Corner& from, const Corner& to) { return to.y < from.y || (to.y == from.y && to.x > from.x); };  // a left or an upper edge has its pixels
    const int64_t edgeA = isFirst(b, c) ? 0 : 1, edgeB = isFirst(c, a) ? 0 : 1, edgeC = isFirst(a, b) ? 0 : 1;
    const int left = std::max(0, std::min(std::min(a.x, b.x), c.x) >> 4), right = std::min(width, (std::max(std::max(a.x, b.x), c.x) >> 4) + 1);
    const int top = std::max(0, std::min(std::min(a.y, b.y), c.y) >> 4), bottom = std::min(height, (std::max(std::max(a.y, b.y), c.y) >> 4) + 1);
    for (int y = top; y < bottom; y++) {
        for (int x = left; x < right; x++) {
            const int64_t ofA = across(b, c, x << 4, y << 4), ofB = across(c, a, x << 4, y << 4), ofC = across(a, b, x << 4, y << 4);
            if (ofA < edgeA || ofB < edgeB || ofC < edgeC) continue;
            put(x, y, (float)((double)(ofA * a.u + ofB * b.u + ofC * c.u) / (double)size), (float)((double)(ofA * a.v + ofB * b.v + ofC * c.v) / (double)size));
        }
    }
}

void ChipScreen::line(const Corner& a, const Corner& b) {
    const int steps = std::max(std::abs(b.x - a.x), std::abs(b.y - a.y)) / 16;
    for (int i = 0; i <= steps; i++) put((a.x + (steps == 0 ? 0 : (b.x - a.x) * i / steps) + 8) >> 4, (a.y + (steps == 0 ? 0 : (b.y - a.y) * i / steps) + 8) >> 4, 0, 0);
}

void ChipScreen::drawScene(int x, int y, int partWidth, int partHeight) {
    const SoftwareRaster& from = client_.raster;
    const int left = x * width / from.width, right = (x + partWidth) * width / from.width, top = y * height / from.height, bottom = (y + partHeight) * height / from.height;
    for (int row = top; row < bottom; row++) for (int column = left; column < right; column++) memory_[(size_t)(row * width + column)] = toRgb((uint32_t)from.pixels[(row * from.height / height) * from.width + column * from.width / width]);
}

void ChipScreen::finish() {
    const SoftwareRaster& to = client_.raster;
    for (int y = 0; y < to.height; y++) for (int x = 0; x < to.width; x++) to.pixels[y * to.width + x] = pixel(x * width / to.width, y * height / to.height);
}

} // namespace rt4
