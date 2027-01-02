#include "Ticks.h"

#include <cstdio>
#include <cstdlib>
#include <malloc.h>

#include <kernel.h>

#include "ps2/client/Chain.h"

extern "C" {
extern const char AtomicsStart[], AtomicsEnd[];  // where Atomics.c's functions are, by build.sh
}

namespace ticks {

namespace {

volatile uint32_t& at(uint32_t address) { return *reinterpret_cast<volatile uint32_t*>(address); }
enum : uint32_t { COUNT = 0x10000800, MODE = 0x10000810, COMPARE = 0x10000820 };  // of timer 1

int s_game = -1;                     // its thread
volatile int s_waiting[3] = {-1, -1, -1};  // threads
volatile uint32_t s_pictures = 0;

// Since the game's last sign of life, in ticks of onTimer
enum { PER_SECOND = 200, SILENCE = 12 * PER_SECOND, BETWEEN_MOMENTS = 7 };
volatile uint32_t s_silent = 0;
volatile int s_watching = -1;  // a thread
Moment s_moments[MOMENTS];

void listen(int running, uint32_t place, uint32_t from) {
    const uint32_t silent = s_silent + 1;
    s_silent = silent;
    if (s_watching < 0 || silent < SILENCE || (silent - SILENCE) % BETWEEN_MOMENTS != 0) return;
    const uint32_t number = (silent - SILENCE) / BETWEEN_MOMENTS;
    if (number < MOMENTS) s_moments[number] = {(uint32_t)running, place, from};
    if (number != MOMENTS) return;
    const int thread = s_watching;
    s_watching = -1;
    iWakeupThread(thread);
}

void wake(Kind kind) {
    const int thread = s_waiting[kind];
    if (thread < 0) return;
    s_waiting[kind] = -1;
    iWakeupThread(thread);
}

#ifdef PROFILE  // where the time goes: build.sh with PROFILE=1, and profile.py for what it prints
enum { MOST_SAMPLES = 2048 };
uint32_t s_samples[MOST_SAMPLES][3];
volatile int s_sampled = 0;
volatile uint32_t s_all = 0, s_nobody = 0, s_ofGame = 0;
bool s_onlyCounts = false;

// By a timer of its own that is never in step with the other: what that one wakes would mostly be done before the next sample.
enum : uint32_t { COUNT_0 = 0x10000000, MODE_0 = 0x10000010, COMPARE_0 = 0x10000020 };

s32 onSample(s32, void*, void* given) {
    uint32_t place;
    __asm__ volatile("mfc0 %0, $14" : "=r"(place));  // before any call of the system, which changes it
    at(MODE_0) = at(MODE_0) | 0x400;
    const int running = _iGetThreadId();
    s_all = s_all + 1;
    if (running == 0) s_nobody = s_nobody + 1;
    if (running == s_game) s_ofGame = s_ofGame + 1;
    if (!s_onlyCounts && s_sampled < MOST_SAMPLES) {
        s_samples[s_sampled][0] = (uint32_t)_iGetThreadId();
        s_samples[s_sampled][1] = place;
        s_samples[s_sampled][2] = (uint32_t)reinterpret_cast<uintptr_t>(given);
        s_sampled = s_sampled + 1;
    }
    ExitHandler();
    return 0;
}
#endif

bool isInAtomics(uint32_t place) { return place >= (uint32_t)reinterpret_cast<uintptr_t>(AtomicsStart) && place < (uint32_t)reinterpret_cast<uintptr_t>(AtomicsEnd); }

s32 onTimer(s32, void*, void* given) {
    uint32_t place;
    __asm__ volatile("mfc0 %0, $14" : "=r"(place));
    at(MODE) = at(MODE) | 0x400;  // it has been seen
    chain::poll();
    wake(SOON);
    // While another thread runs there is no telling where the game's was interrupted. None does for long.
    const int running = _iGetThreadId();
    listen(running, place, (uint32_t)reinterpret_cast<uintptr_t>(given));
    const bool isGame = running == s_game, isNobody = running == 0;
    if (isNobody || (isGame && !isInAtomics(place & 0x1FFFFFF) && !isInAtomics((uint32_t)reinterpret_cast<uintptr_t>(given) & 0x1FFFFFF))) wake(SAFELY);
    ExitHandler();
    return 0;
}

s32 onPicture(s32, void*, void*) {
    s_pictures = s_pictures + 1;
    wake(EVERY_PICTURE);
    ExitHandler();
    return 0;
}

} // namespace

void start() {
    s_game = GetThreadId();
    ChangeThreadPriority(s_game, GAME_PRIORITY);
    AddIntcHandler2(INTC_VBLANK_S, onPicture, 0, nullptr);
    EnableIntc(INTC_VBLANK_S);
    at(MODE) = 0xC00;
    at(COUNT) = 0;
    at(COMPARE) = 2880;  // of the bus's clock / 256
    AddIntcHandler2(INTC_TIM1, onTimer, 0, nullptr);
    EnableIntc(INTC_TIM1);
#ifdef PROFILE
    at(MODE_0) = 0xC00;
    at(COUNT_0) = 0;
    at(COMPARE_0) = 3001;
    AddIntcHandler2(INTC_TIM0, onSample, 0, nullptr);
    EnableIntc(INTC_TIM0);
    at(MODE_0) = 0x2 | 0x40 | 0x80 | 0x100 | 0xC00;
#endif
    at(MODE) = 0x2 | 0x40 | 0x80 | 0x100 | 0xC00;  // starts again at COMPARE, and interrupts there
}

void alive() { s_silent = 0; }
int silentFor() { return (int)(s_silent / PER_SECOND); }
const Moment* waitForSilence() {
    s_watching = GetThreadId();
    SleepThread();
    return s_moments;
}

int gameThread() { return s_game; }
bool isGameThread() { return s_game < 0 || GetThreadId() == s_game; }

void startThread(void (*run)(), int stack, int priority) {
    ee_thread_t wanted = {};
    wanted.func = reinterpret_cast<void*>(run);
    wanted.stack = memalign(16, (size_t)stack);
    wanted.stack_size = stack;
    wanted.gp_reg = &_gp;
    wanted.initial_priority = priority;
    const int thread = CreateThread(&wanted);
    StartThread(thread, nullptr);
}

void wait(Kind kind) {
    s_waiting[kind] = GetThreadId();
    SleepThread();
}

#ifdef PROFILE
Load load() { return {s_all, s_nobody, s_ofGame}; }

void forgetSamples() { s_sampled = 0; }

void onlyCount() {
    s_onlyCounts = true;
    at(COMPARE_0) = 577;
    at(COUNT_0) = 0;
}

bool printProfile() {
    if (s_sampled < MOST_SAMPLES) return false;
    std::printf("PROFILE game %d\n", s_game);
    for (int i = 0; i < MOST_SAMPLES; i += 8) {
        char line[300];
        int length = 0;
        for (int j = i; j < i + 8; j++) length += std::snprintf(line + length, sizeof line - (size_t)length, " %x:%x:%x", (unsigned)s_samples[j][0], (unsigned)s_samples[j][1], (unsigned)s_samples[j][2]);
        std::printf("P%s\n", line);
    }
    s_sampled = 0;
    return true;
}
#else
bool printProfile() { return false; }
#endif

uint32_t pictures() { return s_pictures; }

} // namespace ticks
