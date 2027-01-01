#ifndef _EE
#include "SceneChip.h"

#include <cmath>

#include "Chain.h"

using namespace hardware;

void SceneChip::direct(const uint32_t* words, int quadwords) {
    taken += quadwords;
    send(reinterpret_cast<const uint64_t*>(words), quadwords);
}

void SceneChip::take(const Quad* memory, int at) {
    for (;;) {
        const Quad& tag = memory[at++ & 1023];
        taken++;
        const int loops = tag.u[0] & 0x7FFF, format = tag.u[1] >> 26 & 3, perLoop = (tag.u[1] >> 28) == 0 ? 16 : (int)(tag.u[1] >> 28);
        if (format != 0) fail("a format that isn't used here", format);
        if ((tag.u[1] >> 14 & 1) != 0 && loops != 0) set(0, tag.u[1] >> 15 & 0x7FF);
        for (int i = 0; i < loops * perLoop; i++) {
            const Quad& data = memory[at++ & 1023];
            taken++;
            switch (tag.u[2] >> i % perLoop * 4 & 0xF) {
                case 1: for (int k = 0; k < 4; k++) color_[k] = data.i[k] & 0xFF; break;
                case 2: s_ = data.f[0]; t_ = data.f[1]; q_ = data.f[2]; break;
                case 4: vertex(data.u[0] & 0xFFFF, data.u[1] & 0xFFFF, data.u[2] >> 4 & 0xFFFFFF, (data.u[3] >> 15 & 1) != 0); break;
                case 0xE: set((int)(data.u[2] & 0xFF), (uint64_t)data.u[1] << 32 | data.u[0]); break;
                default: fail("a register that isn't used here", tag.u[2]);
            }
        }
        if ((tag.u[0] & 0x8000) != 0) return;
    }
}

void SceneChip::set(int address, uint64_t value) {
    if (address == 0) waiting_.clear();
    if (address == 0x61) isFinished = true;
    if (address == 0x53) {
        const int from = (int)(registers_[0x50] >> 32 & 0x3FFF) / 32;
        if (isOfTexture() && (from < chain::TEXTURES || from >= chain::PAGES)) fail("a texture where there is something else", from);
        if (isOfTexture()) uploads_[(int)(registers_[0x50] >> 32 & 0x3FFF)].clear();
    }
    if (address == 5) {
        const bool leavesDepth = (registers_[0x4E] >> 32 & 1) == 0;
        if ((registers_[0x47] & 0x70000) != 0x30000) fail("the interface would be tested against the scene", (long long)registers_[0x47]);
        if (leavesDepth) {  // only for clearing all
            if ((registers_[0] & 7) != 6) fail("the interface leaves depths", 0);
            uint32_t* const depths = &memory_[(size_t)(registers_[0x4E] & 0x1FF) * 2048];
            std::fill(depths, depths + width * height, 0);
        }
    }
    ChipScreen::set(address, value);
}

void SceneChip::transfer(const uint64_t* words, int count) {
    if (!isOfTexture()) return ChipScreen::transfer(words, count);
    std::vector<uint8_t>& to = uploads_[(int)(registers_[0x50] >> 32 & 0x3FFF)];
    const uint8_t* const from = reinterpret_cast<const uint8_t*>(words);
    to.insert(to.end(), from, from + count * 16);
    sent_ += count * (psm() == 0x13 ? 16 : 4);
}

void SceneChip::vertex(uint32_t x, uint32_t y, uint32_t z, bool isSkipped) {
    const float left = (float)(registers_[0x18] & 0xFFFF) / 16, top = (float)(registers_[0x18] >> 32 & 0xFFFF) / 16;
    if (registers_[0x1A] != 1) fail("nobody said where the kind of triangles is set");
    if ((registers_[0] & 7) != 3) fail("the scene has only triangles", (long long)registers_[0]);
    waiting_.push_back({(float)x / 16 - left, (float)y / 16 - top, s_, t_, q_, z, {color_[0], color_[1], color_[2], color_[3]}});
    if (waiting_.size() < 3) return;
    if (!isSkipped) fill();
    waiting_.clear();
}

void SceneChip::fill() {
    const Vertex &a = waiting_[0], &b = waiting_[1], &c = waiting_[2];
    const double area = ((double)b.x - a.x) * ((double)c.y - a.y) - ((double)c.x - a.x) * ((double)b.y - a.y);
    if (area == 0) return;
    if (registers_[0x47] != (1 | 7 << 1 | 1u << 16 | 2u << 17)) fail("depths aren't tested", (long long)registers_[0x47]);
    const int toX = (int)(registers_[0x40] >> 16 & 0x7FF), toY = (int)(registers_[0x40] >> 48 & 0x7FF);
    const bool isTextured = (registers_[0] >> 4 & 1) != 0, isBlended = (registers_[0] >> 6 & 1) != 0, leavesDepth = (registers_[0x4E] >> 32 & 1) == 0;
    uint32_t* const picture = &memory_[(size_t)(registers_[0x4C] & 0x1FF) * 2048];
    uint32_t* const depths = &memory_[(size_t)(registers_[0x4E] & 0x1FF) * 2048];
    const uint8_t *places = nullptr, *colors = nullptr;
    int size = 0;
    if (isTextured) {
        const uint64_t texture = registers_[6];
        size = 1 << (texture >> 26 & 15);
        const auto pixels = uploads_.find((int)(texture & 0x3FFF)), palette = uploads_.find((int)(texture >> 37 & 0x3FFF));
        if (pixels == uploads_.end() || palette == uploads_.end() || (texture >> 20 & 63) != 0x13) fail("no such texture", (long long)(texture & 0x3FFF));
        if ((int)pixels->second.size() != size * size || palette->second.size() != 1024) fail("a texture that isn't complete", size);
        places = pixels->second.data();
        colors = palette->second.data();
    }
    const int fromY = std::max((int)std::ceil(std::min({a.y, b.y, c.y})), 0), endY = std::min((int)std::ceil(std::max({a.y, b.y, c.y})), toY + 1);
    const int fromX = std::max((int)std::ceil(std::min({a.x, b.x, c.x})), 0), endX = std::min((int)std::ceil(std::max({a.x, b.x, c.x})), toX + 1);
    for (int y = fromY; y < endY; y++) {
        double left = 1e9, right = -1e9;
        for (int i = 0; i < 3; i++) {
            const Vertex *from = &waiting_[(size_t)i], *to = &waiting_[(size_t)(i + 1) % 3];
            if (from->y > to->y) std::swap(from, to);
            if (y < from->y || y >= to->y) continue;
            const double x = from->x + ((double)to->x - from->x) * (y - from->y) / ((double)to->y - from->y);
            left = std::min(left, x);
            right = std::max(right, x);
        }
        for (int x = std::max((int)std::ceil(left), fromX); x < std::min((int)std::ceil(std::min(right, 1e6)), endX); x++) {
            const double ofB = ((x - a.x) * ((double)c.y - a.y) - ((double)c.x - a.x) * (y - a.y)) / area, ofC = (((double)b.x - a.x) * (y - a.y) - (x - a.x) * ((double)b.y - a.y)) / area;
            const auto mix = [&](double p, double q, double r) { return p + (q - p) * ofB + (r - p) * ofC; };
            const size_t at = (size_t)(y * width + x);
            const uint32_t depth = (uint32_t)std::min(std::max(mix(a.z, b.z, c.z), 0.0), 16777215.0);
            if (depth < depths[at]) continue;
            int color[4];
            for (int k = 0; k < 4; k++) color[k] = std::min(std::max((int)mix(a.color[k], b.color[k], c.color[k]), 0), 255);
            if (isTextured) {
                const double q = mix(a.q, b.q, c.q);
                const int u = (int)std::floor(mix(a.s, b.s, c.s) / q * size) & (size - 1), v = (int)std::floor(mix(a.t, b.t, c.t) / q * size) & (size - 1);
                const int number = places[v * size + u];
                const uint8_t* const texel = colors + ((number & ~0x18) | (number & 8) << 1 | (number & 16) >> 1) * 4;  // the chip's order
                for (int k = 0; k < 4; k++) color[k] = std::min(texel[k] * color[k] >> 7, 255);
            }
            if (color[3] == 0) continue;
            if (isBlended) for (int k = 0; k < 3; k++) color[k] = std::min(std::max(((color[k] - (int)(picture[at] >> k * 8 & 0xFF)) * color[3] >> 7) + (int)(picture[at] >> k * 8 & 0xFF), 0), 255);
            picture[at] = (uint32_t)(color[0] | color[1] << 8 | color[2] << 16);
            if (leavesDepth) depths[at] = depth;
        }
    }
}
#endif
