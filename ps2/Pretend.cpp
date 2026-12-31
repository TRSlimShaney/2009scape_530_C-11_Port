// Stands for a PlayStation 2 on a PC, as far as the test program needs one: follows the chain that Frame makes, runs the
// programs of vu1.vsm as they were assembled, and fills the triangles that come out of them. It shows whether the picture is
// right, and counts how long the vector unit works. What it can't tell is how long the rest takes on a real one.
//
//   pretend <scene.rt4s> <vu1.o> <picture.ppm> [moving|waits]
//
// Anything a real one would trip over, as far as it is known here, stops it with a message.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "Frame.h"
#include "Poses.h"

namespace {

[[noreturn]] void fail(const char* what, long long about = 0) {
    std::fprintf(stderr, "pretend: %s (%lld)\n", what, about);
    std::exit(1);
}

std::vector<uint8_t> read(const char* path) {
    std::FILE* const file = std::fopen(path, "rb");
    if (file == nullptr) fail(path);
    std::vector<uint8_t> all;
    uint8_t part[65536];
    for (size_t count; (count = std::fread(part, 1, sizeof part, file)) != 0;) all.insert(all.end(), part, part + count);
    std::fclose(file);
    return all;
}

// The programs and where they begin, out of the assembler's file
struct Assembled {
    std::vector<uint32_t> code;
    std::map<std::string, int> places;  // in bytes

    explicit Assembled(const std::vector<uint8_t>& elf) {
        const auto word = [&](size_t at) { uint32_t value; std::memcpy(&value, &elf.at(at + 3) - 3, 4); return value; };
        const auto half = [&](size_t at) { return word(at) & 0xFFFF; };
        const uint32_t sections = word(32), names = word(sections + half(50) * 40 + 16);
        for (uint32_t i = 0; i < half(48); i++) {
            const uint32_t head = sections + i * 40, at = word(head + 16), bytes = word(head + 20);
            if (std::strcmp((const char*)&elf[names + word(head)], ".vutext") == 0) {
                code.resize(bytes / 4);
                std::memcpy(code.data(), &elf[at], bytes);
            }
            if (word(head + 4) != 2) continue;  // the symbols
            const uint32_t text = word(sections + word(head + 24) * 40 + 16);
            for (uint32_t s = 0; s < bytes; s += 16) places[(const char*)&elf[text + word(at + s)]] = (int)word(at + s + 4);
        }
    }
    int program(const char* name) const {
        const auto found = places.find(name);
        if (found == places.end()) fail(name);
        return found->second / 8;
    }
};

union Quad {
    float f[4];
    int32_t i[4];
    uint32_t u[4];
};

// ---- the graphics chip ---------------------------------------------------------------------

class Chip {
public:
    static const int WIDTH = ps2::Target::WIDTH, HEIGHT = ps2::Target::HEIGHT;
    std::vector<uint32_t> picture = std::vector<uint32_t>(WIDTH * HEIGHT), depths = std::vector<uint32_t>(WIDTH * HEIGHT);
    std::vector<const scene::Texture*> textures;
    const uint8_t* file = nullptr;
    long long pixels = 0, triangles = 0, notDrawn = 0, taken = 0;
    bool isFinished = false;

    // What a program sends, from this place of its memory to the end that it has itself
    void take(const Quad* memory, int at) {
        for (;;) {
            const Quad& tag = memory[at++ & 1023];
            taken++;
            const int loops = tag.u[0] & 0x7FFF, format = tag.u[1] >> 26 & 3;
            int perLoop = tag.u[1] >> 28;
            if (perLoop == 0) perLoop = 16;
            if (format != 0) fail("a format that isn't used here", format);
            if ((tag.u[1] >> 14 & 1) != 0 && loops != 0) set(0, tag.u[1] >> 15 & 0x7FF);
            for (int i = 0; i < loops * perLoop; i++) {
                const Quad& data = memory[at++ & 1023];
                taken++;
                switch (tag.u[2] >> i % perLoop * 4 & 0xF) {
                    case 1: color_ = {{0}}; for (int k = 0; k < 4; k++) color_.i[k] = data.i[k] & 0xFF; break;
                    case 2: s_ = data.f[0]; t_ = data.f[1]; q_ = data.f[2]; break;
                    case 4: corner(data.u[0] & 0xFFFF, data.u[1] & 0xFFFF, data.u[2] >> 4 & 0xFFFFFF, (data.u[3] >> 15 & 1) != 0); break;
                    case 0xE: set(data.u[2] & 0xFF, (uint64_t)data.u[1] << 32 | data.u[0]); break;
                    default: fail("a register that isn't used here", tag.u[2]);
                }
            }
            if ((tag.u[0] & 0x8000) != 0) return;
            if (taken > 100000000) fail("no end");
        }
    }

private:
    struct Corner {
        float x, y, s, t, q;
        uint32_t z;
        int color[4];
    };
    uint64_t registers_[256] = {};
    Quad color_ = {{0}};
    float s_ = 0, t_ = 0, q_ = 1;
    std::vector<Corner> waiting_;

    void set(int number, uint64_t value) {
        registers_[number] = value;
        if (number == 0) waiting_.clear();
        if (number == 1) for (int k = 0; k < 4; k++) color_.i[k] = (int)(value >> k * 8 & 0xFF);
        if (number == 5) corner((uint32_t)value & 0xFFFF, (uint32_t)(value >> 16) & 0xFFFF, (uint32_t)(value >> 32), false);
        if (number == 0x61) isFinished = true;
    }

    void corner(uint32_t x, uint32_t y, uint32_t z, bool isSkipped) {
        const float left = (float)(registers_[0x18] & 0xFFFF) / 16, top = (float)(registers_[0x18] >> 32 & 0xFFFF) / 16;
        if (registers_[0x1A] != 1) fail("nobody said where the kind of triangles is set");
        waiting_.push_back({(float)x / 16 - left, (float)y / 16 - top, s_, t_, q_, z, {color_.i[0], color_.i[1], color_.i[2], color_.i[3]}});
        const int kind = registers_[0] & 7;
        if (waiting_.size() < (kind == 6 ? 2u : 3u)) return;
        if (isSkipped) notDrawn++;
        else if (kind == 6) sprite();
        else if (kind == 3) triangle();
        else fail("a kind that isn't used here", kind);
        waiting_.clear();
    }

    void sprite() {
        const int toX = (int)(registers_[0x40] >> 16 & 0x7FF), toY = (int)(registers_[0x40] >> 48 & 0x7FF);
        for (int y = (int)waiting_[0].y; y < std::min((int)waiting_[1].y, toY + 1); y++) {
            for (int x = (int)waiting_[0].x; x < std::min((int)waiting_[1].x, toX + 1); x++) {
                picture[(size_t)(y * WIDTH + x)] = 0;
                depths[(size_t)(y * WIDTH + x)] = waiting_[1].z;
            }
        }
    }

    void triangle() {
        triangles++;
        const Corner &a = waiting_[0], &b = waiting_[1], &c = waiting_[2];
        const double area = ((double)b.x - a.x) * ((double)c.y - a.y) - ((double)c.x - a.x) * ((double)b.y - a.y);
        if (area == 0) return;
        const int toX = (int)(registers_[0x40] >> 16 & 0x7FF), toY = (int)(registers_[0x40] >> 48 & 0x7FF);
        const bool isTextured = (registers_[0] >> 4 & 1) != 0, isBlended = (registers_[0] >> 6 & 1) != 0, leavesDepth = (registers_[0x4E] >> 32 & 1) == 0;
        const scene::Texture* texture = nullptr;
        if (isTextured) {
            const size_t number = (size_t)(registers_[6] & 0x3FFF);
            if (number >= textures.size()) fail("no such texture", (long long)number);
            texture = textures[number];
        }
        const int fromY = std::max((int)std::ceil(std::min({a.y, b.y, c.y})), 0), endY = std::min((int)std::ceil(std::max({a.y, b.y, c.y})), toY + 1);
        const int fromX = std::max((int)std::ceil(std::min({a.x, b.x, c.x})), 0), endX = std::min((int)std::ceil(std::max({a.x, b.x, c.x})), toX + 1);
        for (int y = fromY; y < endY; y++) {
            double left = 1e9, right = -1e9;
            for (int i = 0; i < 3; i++) {
                const Corner *from = &waiting_[(size_t)i], *to = &waiting_[(size_t)(i + 1) % 3];
                if (from->y > to->y) std::swap(from, to);
                if (y < from->y || y >= to->y) continue;
                const double x = from->x + ((double)to->x - from->x) * (y - from->y) / ((double)to->y - from->y);
                left = std::min(left, x);
                right = std::max(right, x);
            }
            for (int x = std::max((int)std::ceil(left), fromX); x < std::min((int)std::ceil(std::min(right, 1e6)), endX); x++) {
                const double ofB = ((x - a.x) * ((double)c.y - a.y) - ((double)c.x - a.x) * (y - a.y)) / area, ofC = (((double)b.x - a.x) * (y - a.y) - (x - a.x) * ((double)b.y - a.y)) / area;
                const auto mix = [&](double p, double q, double r) { return p + (q - p) * ofB + (r - p) * ofC; };
                const size_t at = (size_t)(y * WIDTH + x);
                const uint32_t depth = (uint32_t)std::min(std::max(mix(a.z, b.z, c.z), 0.0), 16777215.0);
                if (depth < depths[at]) continue;
                int color[4];
                for (int k = 0; k < 4; k++) color[k] = std::min(std::max((int)mix(a.color[k], b.color[k], c.color[k]), 0), 255);
                if (texture != nullptr) {
                    const double q = mix(a.q, b.q, c.q);
                    const int size = (int)texture->size;
                    const int u = (int)std::floor(mix(a.s, b.s, c.s) / q * size) & (size - 1), v = (int)std::floor(mix(a.t, b.t, c.t) / q * size) & (size - 1);
                    const int number = file[texture->placesAt + (uint32_t)(v * size + u)];
                    uint32_t rgb;
                    std::memcpy(&rgb, file + texture->colorsAt + number * 4, 4);
                    const int alpha = texture->opaque || rgb != 0 ? 128 : 0;
                    for (int k = 0; k < 3; k++) color[k] = std::min((int)(rgb >> (16 - k * 8) & 0xFF) * color[k] >> 7, 255);
                    color[3] = std::min(alpha * color[3] >> 7, 255);
                }
                if (color[3] == 0) continue;
                if (isBlended) for (int k = 0; k < 3; k++) color[k] = std::min(std::max(((color[k] - (int)(picture[at] >> k * 8 & 0xFF)) * color[3] >> 7) + (int)(picture[at] >> k * 8 & 0xFF), 0), 255);
                picture[at] = (uint32_t)(color[0] | color[1] << 8 | color[2] << 16);
                if (leavesDepth) depths[at] = depth;
                pixels++;
            }
        }
    }
};

// ---- vector unit 1 and its input -----------------------------------------------------------

class Unit {
public:
    Quad memory[1024];
    Quad vf[32];
    int32_t vi[16] = {};
    long long cycles = 0, waited = 0, kickWaits = 0;

    Unit(const std::vector<uint32_t>& code, Chip& chip) : code_(code), chip_(chip) {
        std::memset(memory, 0, sizeof memory);
        std::memset(vf, 0, sizeof vf);
        vf[0].f[3] = 1;
    }

    void run(int program, int top) {
        int at = program, after = -1;
        bool isEnding = false;
        for (long steps = 0;; steps++) {
            if (steps > 100000) fail("a program without an end", program);
            if ((size_t)at * 2 + 1 >= code_.size()) fail("outside of the programs", at);
            const uint32_t low = code_[(size_t)at * 2], high = code_[(size_t)at * 2 + 1];
            if ((high & 0x80000000) != 0) fail("a constant isn't used here", at);
            waitFor(low, high);
            // Both take what was there before.
            Quad fromUpper = {{0}};
            int upperTo = 0, upperMask = 0;
            upper(high, fromUpper, upperTo, upperMask);
            int next = after >= 0 ? after : at + 1;
            after = -1;
            lower(low, top, at, after);
            if (upperTo != 0) {
                for (int k = 0; k < 4; k++) if ((upperMask >> (3 - k) & 1) != 0) vf[upperTo].i[k] = fromUpper.i[k];
                ready_[upperTo] = cycles + 4;
            }
            cycles++;
            if (isEnding) break;
            isEnding = (high & 0x40000000) != 0;
            at = next;
        }
    }

private:
    const std::vector<uint32_t>& code_;
    Chip& chip_;
    long long ready_[32] = {}, quotientAt_ = 0, kickEnds_ = 0, viChanged_[16] = {};
    float quotient_ = 0, nextQuotient_ = 0;
    int flags_[8] = {};           // of the last upper instructions, by when they can be seen
    long long flagsAt_[8] = {};
    int flagCount_ = 0;

    static bool isLoadStore(uint32_t op) { return op <= 1; }

    void waitFor(uint32_t low, uint32_t high) {
        long long until = cycles;
        const auto needs = [&](uint32_t reg) { until = std::max(until, ready_[reg]); };
        const bool upperIsNothing = (high & 0x7FF) == 0x2FF;
        if (!upperIsNothing) {
            needs(high >> 11 & 31);
            const bool isConversion = (high & 0x3C) == 0x3C && (high >> 6 & 31) >= 4 && (high >> 6 & 31) <= 5;
            if (!isConversion) needs(high >> 16 & 31);
        }
        const uint32_t op = low >> 25;
        if (op == 1) needs(low >> 11 & 31);
        if (op == 0x40 && (low & 0x3C) == 0x3C) {
            const uint32_t special = (low >> 6 & 31) << 2 | (low & 3);
            if (special == 53) needs(low >> 11 & 31);
            if (special == 56) {
                needs(low >> 11 & 31);
                needs(low >> 16 & 31);
                until = std::max(until, quotientAt_);
            }
            if (special == 108) {
                if (kickEnds_ > until) kickWaits += kickEnds_ - until;
                until = std::max(until, kickEnds_);
            }
        }
        waited += until - cycles;
        cycles = until;
        if (quotientAt_ <= cycles) quotient_ = nextQuotient_;
    }

    void upper(uint32_t word, Quad& to, int& reg, int& mask) {
        const int ft = word >> 16 & 31, fs = word >> 11 & 31, fd = word >> 6 & 31, op = word & 63, part = op & 3;
        const Quad s = vf[fs], t = vf[ft];
        mask = word >> 21 & 15;
        reg = fd;
        bool isSum = true;
        const auto each = [&](float (*act)(float, float, float), float other) { for (int k = 0; k < 4; k++) to.f[k] = act(s.f[k], other, accumulator_.f[k]); };
        const auto toAccumulator = [&]() {
            for (int k = 0; k < 4; k++) if ((mask >> (3 - k) & 1) != 0) accumulator_.f[k] = to.f[k];
            reg = 0;
        };
        if (op < 60) {
            if (op < 4) each([](float a, float b, float) { return a + b; }, t.f[part]);
            else if (op >= 8 && op < 12) each([](float a, float b, float c) { return c + a * b; }, t.f[part]);
            else if (op >= 24 && op < 28) each([](float a, float b, float) { return a * b; }, t.f[part]);
            else if (op == 28) {
                if (quotientAt_ > cycles && quotientAt_ - cycles > 7) fail("a quotient that isn't ready");
                each([](float a, float b, float) { return a * b; }, quotient_);
            } else if (op == 44) for (int k = 0; k < 4; k++) to.f[k] = s.f[k] - t.f[k];
            else if (op == 46) for (int k = 0; k < 3; k++) to.f[k] = accumulator_.f[k] - s.f[(k + 1) % 3] * t.f[(k + 2) % 3];
            else fail("an upper instruction that isn't used here", op);
        } else {
            const int special = fd << 2 | part;
            if (special == 47) {
                reg = 0;
                return;
            }
            if (special >= 8 && special < 12) {
                each([](float a, float b, float c) { return c + a * b; }, t.f[part]);
                toAccumulator();
            } else if (special >= 24 && special < 28) {
                each([](float a, float b, float) { return a * b; }, t.f[part]);
                toAccumulator();
            } else if (special == 46) {
                for (int k = 0; k < 3; k++) to.f[k] = s.f[(k + 1) % 3] * t.f[(k + 2) % 3];
                toAccumulator();
            } else {
                isSum = false;
                reg = ft;
                if (special == 16) for (int k = 0; k < 4; k++) to.f[k] = (float)s.i[k];
                else if (special == 18) for (int k = 0; k < 4; k++) to.f[k] = (float)s.i[k] / 4096;
                else if (special == 21) for (int k = 0; k < 4; k++) to.i[k] = (int32_t)std::min(std::max((double)s.f[k] * 16, -2147483648.0), 2147483647.0);
                else fail("an upper instruction that isn't used here", special);
            }
        }
        if (!isSum) return;
        int flags = 0;
        for (int k = 0; k < 4; k++) {
            if ((mask >> (3 - k) & 1) == 0) continue;
            if (to.f[k] == 0) flags |= 1 << (3 - k);
            if (to.f[k] < 0) flags |= 16 << (3 - k);
        }
        flags_[flagCount_ & 7] = flags;
        flagsAt_[flagCount_++ & 7] = cycles + 4;
    }
    Quad accumulator_ = {{0}};

    static int sign11(uint32_t word) { return (int)(word << 21) >> 21; }

    Quad& place(int at) {
        if (at < 0 || at > 1023) fail("outside of the unit's memory", at);
        return memory[at];
    }

    void setVi(int reg, int value) {
        if (reg == 0) return;
        vi[reg] = value & 0xFFFF;
        viChanged_[reg] = cycles;
    }

    void lower(uint32_t word, int top, int at, int& after) {
        const uint32_t op = word >> 25;
        const int it = word >> 16 & 31, is = word >> 11 & 31, mask = word >> 21 & 15;
        const auto store = [&](Quad& to, const Quad& from) { for (int k = 0; k < 4; k++) if ((mask >> (3 - k) & 1) != 0) to.u[k] = from.u[k]; };
        switch (op) {
            case 0:
                store(vf[it], place(vi[is] + sign11(word)));
                ready_[it] = cycles + 4;
                return;
            case 1: store(place(vi[it] + sign11(word)), vf[is]); return;
            case 4: {
                const Quad& from = place(vi[is] + sign11(word));
                for (int k = 0; k < 4; k++) if ((mask >> (3 - k) & 1) != 0) setVi(it, from.i[k]);
                viChanged_[it] = cycles + 3;
                return;
            }
            case 5:
                for (int k = 0; k < 4; k++) if ((mask >> (3 - k) & 1) != 0) place(vi[is] + sign11(word)).u[k] = (uint32_t)vi[it];
                return;
            case 8: setVi(it, vi[is] + (int)((word >> 10 & 0x7800) | (word & 0x7FF))); return;
            case 9: setVi(it, vi[is] - (int)((word >> 10 & 0x7800) | (word & 0x7FF))); return;
            case 0x1A: {
                int seen = 0;
                for (int i = std::max(flagCount_ - 8, 0); i < flagCount_; i++) if (flagsAt_[i & 7] <= cycles) seen = flags_[i & 7];
                setVi(it, vi[is] & seen);
                return;
            }
            case 0x29:
                if (viChanged_[it] >= cycles - 1 && viChanged_[it] != 0) fail("a branch that would see the number before", at);
                if (vi[it] != vi[is]) after = at + 1 + sign11(word);
                return;
            case 0x40: break;
            default: fail("a lower instruction that isn't used here", op);
        }
        if ((word & 63) == 0x30) return setVi(word >> 6 & 31, vi[is] + vi[it]);
        if ((word & 0x3C) != 0x3C) fail("a lower instruction that isn't used here", word & 63);
        switch ((word >> 6 & 31) << 2 | (word & 3)) {
            case 48: return;  // from VF00 to VF00: nothing
            case 52:
                store(vf[it], place(vi[is]));
                ready_[it] = cycles + 4;
                return setVi(is, vi[is] + 1);
            case 53:
                store(place(vi[it]), vf[is]);
                return setVi(it, vi[it] + 1);
            case 56:
                nextQuotient_ = vf[is].f[word >> 21 & 3] / vf[it].f[word >> 23 & 3];
                quotientAt_ = cycles + 7;
                return;
            case 104: return setVi(it, top);
            case 108: {
                const long long before = chip_.taken;
                chip_.take(memory, vi[is]);
                kickEnds_ = cycles + (chip_.taken - before) * 2;  // half as fast as the unit
                return;
            }
            default: fail("a lower instruction that isn't used here", (word >> 6 & 31) << 2 | (word & 3));
        }
    }
};

class Input {  // VIF 1
public:
    Input(Unit& unit) : unit_(unit) {}
    long long words = 0, calls = 0;

    void take(const std::vector<uint32_t>& from) {
        words += (long long)from.size();
        waiting_.insert(waiting_.end(), from.begin(), from.end());
        size_t at = 0;
        while (at < waiting_.size()) {
            const uint32_t code = waiting_[at];
            const int kind = code >> 24 & 0x7F, count = (code >> 16 & 0xFF) == 0 ? 256 : code >> 16 & 0xFF;
            if (kind == 0) at++;
            else if (kind == 1) at += (code & 0xFFFF) == 0x101 ? 1 : (fail("skipping isn't used here"), 0);
            else if (kind == 2) {
                offset_ = code & 0x3FF;
                top_ = base_;
                at++;
            } else if (kind == 3) base_ = code & 0x3FF, at++;
            else if (kind == 5 || kind == 0x11) at++;
            else if (kind == 0x14) {
                calls++;
                const int now = top_;
                top_ = top_ == base_ ? base_ + offset_ : base_;
                unit_.run(code & 0xFFFF, now);
                at++;
            } else if (kind >= 0x60) {
                const int bits = 32 >> (kind & 3), parts = (kind >> 2 & 3) + 1;
                const size_t needed = (size_t)(count * parts * bits + 31) / 32;
                if (at + 1 + needed > waiting_.size()) break;  // the rest comes later
                const uint8_t* bytes = reinterpret_cast<const uint8_t*>(&waiting_[at + 1]);
                const int to = (code & 0x3FF) + ((code & 0x8000) != 0 ? top_ : 0);
                if ((code & 0x3FF) + count > 209) fail("more than a half has room for", count);
                for (int i = 0; i < count; i++) {
                    Quad& quad = unit_.memory[to + i];
                    for (int k = 0; k < 4; k++) {
                        if (k >= parts) {
                            quad.u[k] = 0x7F7F7F7F;  // no one knows
                            continue;
                        }
                        if (bits == 32) std::memcpy(&quad.u[k], bytes, 4);
                        else if (bits == 16) quad.i[k] = (code & 0x4000) != 0 ? (int)(bytes[0] | bytes[1] << 8) : (int)(int16_t)(bytes[0] | bytes[1] << 8);
                        else quad.i[k] = (code & 0x4000) != 0 ? (int)bytes[0] : (int)(int8_t)bytes[0];
                        bytes += bits / 8;
                    }
                }
                at += 1 + needed;
            } else fail("a code that isn't used here", kind);
        }
        waiting_.erase(waiting_.begin(), waiting_.begin() + (long)at);
    }
    bool isEmpty() const { return waiting_.empty(); }

private:
    Unit& unit_;
    std::vector<uint32_t> waiting_;
    int base_ = 0, offset_ = 0, top_ = 0;
};

void* aligned(std::vector<uint8_t>& memory) { return memory.data() + (64 - (reinterpret_cast<uintptr_t>(memory.data()) & 63)) % 64; }

} // namespace

int main(int argc, char** argv) {
    if (argc < 4) fail("pretend <scene.rt4s> <vu1.o> <picture.ppm> [moving]");
    std::vector<uint8_t> loaded = read(argv[1]), file(loaded.size() + 64);
    uint8_t* const scene = static_cast<uint8_t*>(aligned(file));
    std::memcpy(scene, loaded.data(), loaded.size());
    const Assembled assembled(read(argv[2]));
    if (assembled.code.size() / 2 > 2048) fail("too much for the unit's program memory");

    Chip chip;
    chip.file = scene;
    const scene::Header& header = *reinterpret_cast<const scene::Header*>(scene);
    ps2::Target target;
    target.depthPage = 448;
    for (uint32_t i = 0; i < header.textures.count; i++) {
        chip.textures.push_back(reinterpret_cast<const scene::Texture*>(scene + header.textures.at) + i);
        target.textures.push_back(i);  // only its number
    }
    const size_t KEPT = 6 << 20, ROOM = 4 << 20;
    std::vector<uint8_t> keptMemory(KEPT + 64), roomMemory(ROOM + 64);
    const uint32_t keptAt = 0x1000000, roomAt = 0x1800000;
    ps2::Room kept(aligned(keptMemory), keptAt, KEPT), room(aligned(roomMemory), roomAt, ROOM);
    ps2::Frame frame(scene, {assembled.program("VuShared"), assembled.program("VuPlain"), assembled.program("VuTextured"), assembled.program("VuCopied")}, target, kept);
    if (!frame.isValid()) fail("the scene can't be used");
    ps2::Frame::Choice choice;
    choice.onlyMoving = argc > 4 && std::strcmp(argv[4], "moving") == 0;
    choice.waits = argc > 4 && !choice.onlyMoving;
    uint32_t at = frame.make(room, choice);
    if (at == 0) fail("not enough room");

    Unit unit(assembled.code, chip);
    Input input(unit);
    const auto from = [&](uint32_t address, int quadwords) {
        const bool isKept = address < roomAt;
        const ps2::Room& where = isKept ? kept : room;
        if ((address & 15) != 0 || address < keptAt || address + (uint32_t)quadwords * 16 > (isKept ? keptAt + kept.used() : roomAt + room.used())) fail("outside of what was made", address);
        const uint32_t* const words = reinterpret_cast<const uint32_t*>(where.at(address));
        return std::vector<uint32_t>(words, words + quadwords * 4);
    };
    int longest = 0;
    for (bool isLast = false; !isLast;) {
        const std::vector<uint32_t> tag = from(at, 1);
        const int id = tag[0] >> 28 & 7, quadwords = tag[0] & 0xFFFF;
        longest = std::max(longest, quadwords);
        input.take({tag[2], tag[3]});
        if (id == 3) input.take(from(tag[1], quadwords));
        else if (quadwords != 0) input.take(from(at + 16, quadwords));
        isLast = id == 7;
        if (id != 1 && id != 2 && id != 3 && id != 7) fail("a tag that isn't used here", id);
        at = id == 2 ? tag[1] : id == 3 ? at + 16 : at + 16 + (uint32_t)quadwords * 16;
    }
    if (!input.isEmpty() || !chip.isFinished) fail("it never ends");

    const ps2::Frame::Counts& counts = frame.counts;
    std::printf("%d models, %d of them moving, %d turned by the processor; %d triangles to the unit, %d of them move, with %d corners written anew; %d copied, %d batches; the processor cut %d, left out %d\n", counts.placements, counts.moving, counts.near, counts.triangles, counts.movingTriangles, counts.corners, counts.copied, counts.batches, counts.turned, counts.leftOut);
    std::printf("%lld triangles drawn, %lld seen from behind; %lld pixels; %lld KB to the chip; %u textures\n", chip.triangles, chip.notDrawn, chip.pixels, chip.taken * 16 >> 10, header.textures.count);
    std::printf("the unit: %.2f million cycles, %.2f of them waiting; %.1f ms at 294.9 MHz; %lld KB to it, at least %.1f ms\n", (double)unit.cycles / 1e6, (double)(unit.waited) / 1e6, (double)unit.cycles / 294912, input.words * 4 >> 10, (double)input.words * 4 / 2.4e6);
    std::printf("memory: %zu KB kept, %zu KB for the frame\n", kept.used() >> 10, room.used() >> 10);

    ps2::Poses poses(scene);
    if (poses.count() != 0) {
        double best = 1e9;
        for (int i = 0; i < 200; i++) {
            const auto start = std::chrono::steady_clock::now();
            poses.run();
            best = std::min(best, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
        }
        std::printf("animating: %d poses of %d corners in all, %d changes; %.3f ms on this PC; %d came out wrong\n", poses.count(), poses.vertices, poses.changes, best, poses.wrong());
        if (poses.wrong() != 0) fail("a pose is wrong", poses.wrong());
        const auto start = std::chrono::steady_clock::now();
        for (int i = 0; i < 200; i++) poses.runByParts();
        const double byParts = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / 200;
        const ps2::Poses::Difference difference = poses.difference();
        std::printf("by parts: %.3f ms; %d vertices are elsewhere, %d by more than 1, by %d at most; %d poses can't be done that way\n", byParts, difference.other, difference.more, difference.most, difference.asBefore);
    }

    std::FILE* const to = std::fopen(argv[3], "wb");
    if (to == nullptr) fail(argv[3]);
    std::fprintf(to, "P6 %d %d 255\n", Chip::WIDTH, Chip::HEIGHT);
    for (const uint32_t pixel : chip.picture) std::fwrite(&pixel, 1, 3, to);
    std::fclose(to);
}
