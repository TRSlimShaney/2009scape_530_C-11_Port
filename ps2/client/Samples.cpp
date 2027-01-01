#include "Samples.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

#ifdef _EE
#include <kernel.h>
#include <timer.h>
#endif

extern "C" {
extern const samples::Function functions[];
extern const uint32_t functionCount;
extern char _ftext[], _etext[];
}

namespace samples {

namespace {

const int MOST = 2048;  // of one picture
volatile uint32_t s_taken[MOST];  // the address, and the part above it
volatile int s_count = 0;
volatile uint32_t s_pictures = 0;
int s_lost = 0, s_totals[GROUPS] = {};
uint16_t* s_counts = nullptr;  // of each function, one for each group
const char* s_source = "nothing";

int groupOf(int part) {
    switch (part) {
        case clocks::SCENE: case clocks::TRIANGLES: return SCENE;
        case clocks::MODELS: case clocks::POSING: return MODELS;
        case clocks::HUD: case clocks::FRAME: return HUD;
        case clocks::MINIMAP: return MINIMAP;
        case clocks::CHAIN: return CHAIN;
        case clocks::WAITING: return -1;
        default: return STEPS;
    }
}

} // namespace

void (*whenTimer)() = nullptr;

void take(uint32_t at) {
    if (s_count < MOST) s_taken[s_count] = at | (uint32_t)clocks::current() << 25;
    s_count = s_count + 1;
}

void begin() { s_count = 0; }

void end(bool isCounted, bool isSlow) {
    const int count = s_count < MOST ? s_count : MOST;
    if (isCounted && s_counts != nullptr) {
        s_lost += s_count - count;
        for (int i = 0; i < count; i++) {
            const uint32_t taken = s_taken[i], at = taken & 0x1FFFFFF;
            const int group = isSlow ? (int)SLOW : groupOf((int)(taken >> 25));
            if (group < 0) continue;
            s_totals[group]++;
            const Function* const after = std::upper_bound(functions, functions + functionCount, at, [](uint32_t place, const Function& function) { return place < function.at; });
            if (after == functions || at >= functions[functionCount - 1].at + 65536) {  // the system's own
                s_lost++;
                continue;
            }
            s_counts[(after - 1 - functions) * GROUPS + group]++;
        }
    }
    s_count = 0;
}

int total(Group group) { return s_totals[group]; }
int lost() { return s_lost; }
const char* source() { return s_source; }
uint32_t televised() { return s_pictures; }

Share most(Group group, int place) {
    static std::vector<uint32_t> order;  // the count above the number of the function
    static int ordered = -1;
    if (ordered != group) {
        ordered = group;
        order.clear();
        for (uint32_t i = 0; s_counts != nullptr && i < functionCount; i++) if (const uint32_t count = s_counts[i * GROUPS + (uint32_t)group]) order.push_back(count << 16 | i);
        std::sort(order.begin(), order.end(), [](uint32_t a, uint32_t b) { return a > b; });
    }
    if (place >= (int)order.size()) return {nullptr, 0};
    return {functions[order[(size_t)place] & 0xFFFF].name, (int)(order[(size_t)place] >> 16)};
}

#ifdef _EE

namespace {

volatile uint32_t& at(uint32_t address) { return *reinterpret_cast<volatile uint32_t*>(address); }
enum : uint32_t { COUNT = 0x10000800, MODE = 0x10000810, COMPARE = 0x10000820 };  // of timer 1
enum { GIVEN, REGISTER, NEITHER };
// The timer comes in between anything, which the compiler can't know: volatile
volatile int s_from = NEITHER;  // where the address comes from
volatile int s_right[2] = {};   // while it is tried out
volatile bool s_isTried = false;
volatile uint32_t s_came = 0, s_last[2] = {};

__attribute__((noinline, noclone)) uint32_t turnRound(uint32_t times) {
    uint32_t sum = 0;
    while (times-- > 0) {
        sum += times;
        __asm__ volatile("" : "+r"(sum));
    }
    return sum;
}

s32 onTimer(s32, void*, void* given) {
    uint32_t from[2] = {(uint32_t)reinterpret_cast<uintptr_t>(given), 0};
    __asm__ volatile("mfc0 %0, $14" : "=r"(from[REGISTER]));
    at(MODE) = at(MODE) | 0x400;  // it has been seen
    if (s_isTried) {
        const uint32_t start = (uint32_t)reinterpret_cast<uintptr_t>(&turnRound);
        s_came = s_came + 1;
        for (int i = 0; i < 2; i++) {
            s_last[i] = from[i];
            if (from[i] >= start && from[i] < start + 64) s_right[i] = s_right[i] + 1;
        }
    } else if (s_from != NEITHER) {
        take(from[s_from] & 0x1FFFFFF);
    }
    if (whenTimer != nullptr) whenTimer();
    ExitHandler();
    return 0;
}

s32 onPicture(s32, void*, void*) {
    s_pictures = s_pictures + 1;
    ExitHandler();
    return 0;
}

} // namespace

void start() {
    s_counts = static_cast<uint16_t*>(std::calloc(functionCount * GROUPS, 2));
    AddIntcHandler2(INTC_VBLANK_S, onPicture, 0, nullptr);
    EnableIntc(INTC_VBLANK_S);
    at(MODE) = 0xC00;
    at(COUNT) = 0;
    at(COMPARE) = 8887;  // sixteenths of the bus's clock: 1037 a second, not in step with anything of the game
    AddIntcHandler2(INTC_TIM1, onTimer, 0, nullptr);
    EnableIntc(INTC_TIM1);
    s_isTried = true;
    at(MODE) = 0x1 | 0x40 | 0x80 | 0x100 | 0xC00;  // starts again at COMPARE, and interrupts there
    turnRound(6000000);
    s_isTried = false;
    s_from = s_right[GIVEN] >= 10 ? GIVEN : s_right[REGISTER] >= 10 ? REGISTER : NEITHER;
    s_source = s_from == GIVEN ? "the handler" : s_from == REGISTER ? "the register" : "nothing";
    if (s_from == NEITHER) {
        static char all[80];
        std::snprintf(all, sizeof all, "nothing: it came %u times, with %08X and %08X", (unsigned)s_came, (unsigned)s_last[GIVEN], (unsigned)s_last[REGISTER]);
        s_source = all;
    }
    s_count = 0;
}

#endif

} // namespace samples
