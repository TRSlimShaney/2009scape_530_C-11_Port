// Stands for a PlayStation 2's vector unit 1 on a PC, with its input and the DMA controller that feeds it, as far as Frame's
// chains need them: for Pretend.cpp, and for the client's test. Anything a real one would trip over, as far as it is known
// here, stops it with a message.
#ifndef RT4_PS2_HARDWARE_H
#define RT4_PS2_HARDWARE_H

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace hardware {

[[noreturn]] inline void fail(const char* what, long long about = 0) {
    std::fprintf(stderr, "pretend: %s (%lld)\n", what, about);
    std::exit(1);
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

class Output {  // the graphics chip
public:
    virtual ~Output() {}
    long long taken = 0;  // of 128 bits
    virtual void take(const Quad* memory, int at) = 0;  // what a program sends, from this place of its memory to the end that it has itself
    virtual void direct(const uint32_t* words, int quadwords) = 0;
};

// ---- vector unit 1 and its input -----------------------------------------------------------

class Unit {
public:
    Quad memory[1024];
    Quad vf[32];
    int32_t vi[16] = {};
    long long cycles = 0, waited = 0, kickWaits = 0;

    Unit(const std::vector<uint32_t>& code, Output& chip) : code_(code), chip_(chip) {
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
    Output& chip_;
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
    Input(Unit& unit, Output& chip) : unit_(unit), chip_(chip) {}
    long long words = 0, calls = 0;
    int onlyProgram = -1;  // or all the others are passed over, to save time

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
                if (onlyProgram < 0 || onlyProgram == (int)(code & 0xFFFF)) unit_.run(code & 0xFFFF, now);
                at++;
            } else if (kind == 0x50) {  // for the chip as it is
                const size_t quadwords = code & 0xFFFF;
                if ((words - (long long)(waiting_.size() - at - 1)) % 4 != 0) fail("it doesn't begin with a quadword", (long long)at);
                if (at + 1 + quadwords * 4 > waiting_.size()) break;
                chip_.direct(&waiting_[at + 1], (int)quadwords);
                at += 1 + quadwords * 4;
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
    Output& chip_;
    std::vector<uint32_t> waiting_;
    int base_ = 0, offset_ = 0, top_ = 0;
};

// A chain from its first tag to the end. "from" gives this many quadwords at an address.
template <typename From>
void follow(uint32_t at, Input& input, From from) {
    for (bool isLast = false; !isLast;) {
        const std::vector<uint32_t> tag = from(at, 1);
        const int id = tag[0] >> 28 & 7, quadwords = tag[0] & 0xFFFF;
        input.take({0, 0, tag[2], tag[3]});  // the address counts as nothing to do
        if (id == 3) input.take(from(tag[1], quadwords));
        else if (quadwords != 0) input.take(from(at + 16, quadwords));
        isLast = id == 7;
        if (id != 1 && id != 2 && id != 3 && id != 7) fail("a tag that isn't used here", id);
        at = id == 2 ? tag[1] : id == 3 ? at + 16 : at + 16 + (uint32_t)quadwords * 16;
    }
}

} // namespace hardware

#endif
