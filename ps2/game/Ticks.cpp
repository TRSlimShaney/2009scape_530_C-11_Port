#include "Ticks.h"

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

void wake(Kind kind) {
    const int thread = s_waiting[kind];
    if (thread < 0) return;
    s_waiting[kind] = -1;
    iWakeupThread(thread);
}

bool isInAtomics(uint32_t place) { return place >= (uint32_t)reinterpret_cast<uintptr_t>(AtomicsStart) && place < (uint32_t)reinterpret_cast<uintptr_t>(AtomicsEnd); }

s32 onTimer(s32, void*, void* given) {
    uint32_t place;
    __asm__ volatile("mfc0 %0, $14" : "=r"(place));
    at(MODE) = at(MODE) | 0x400;  // it has been seen
    chain::poll();
    wake(SOON);
    // While another thread runs there is no telling where the game's was interrupted. None does for long.
    const int running = _iGetThreadId();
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
    at(MODE) = 0x2 | 0x40 | 0x80 | 0x100 | 0xC00;  // starts again at COMPARE, and interrupts there
}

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

uint32_t pictures() { return s_pictures; }

} // namespace ticks
