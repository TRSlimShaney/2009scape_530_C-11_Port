// platform/Platform.h and the clock for the console, and what ps2/client needs of Layer.h and Clocks.h.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include <delaythread.h>
#include <kernel.h>
#include <pthread.h>
#include <timer.h>

#include "Sound.h"
#include "Ticks.h"
#include "core/MonotonicClock.h"
#include "core/Random.h"
#include "platform/Platform.h"
#include "ps2/client/Clocks.h"
#include "ps2/client/Layer.h"

namespace layer {
void (*whenIdle)() = nullptr;
void (*whenShown)(const int*, int, int) = nullptr;
void (*whenFilled)(const platform::Window::Box&, int) = nullptr;
platform::WindowListener* listener = nullptr;
}

namespace clocks {  // nothing is measured
Scope::Scope(Part part) : before_(part), start_(0), part_(part) {}
Scope::~Scope() {}
}

namespace rt4 {

std::atomic<int64_t> MonotonicClock::leapMillis(0);

// The console's timer counts 147456 in a millisecond, which is 9 << 14. Its processor only divides numbers of 32 bits itself, and the
// client asks for the time very often. Good for 2^48 (a ninth) and 22 days.
static uint64_t ninth(uint64_t of) {
    const uint32_t high = (uint32_t)(of >> 16), part = high / 9;
    return ((uint64_t)part << 16) + ((high - part * 9) << 16 | (uint32_t)(of & 0xFFFF)) / 9;
}
int64_t MonotonicClock::nanoseconds() {  // times 15625 / 2304
    const uint64_t time = GetTimerSystemTime(), parts = ninth(time >> 8);
    return (int64_t)(parts * 15625 + (uint32_t)(time - parts * 2304) * 15625u / 2304);
}
int64_t MonotonicClock::currentTimeMillis() {
    const int64_t now = (int64_t)ninth(GetTimerSystemTime() >> 14);
    static const int64_t atStart = (int64_t)std::time(nullptr) * 1000 - now;  // the console's own clock
    return atStart + now;
}

namespace {

Random& shared() {
    static Random random;
    return random;
}

} // namespace

Random::Random() {
    static uint64_t before = 0;
    before = before * 6364136223846793005u + (uint64_t)std::time(nullptr) * 1000003 + GetTimerSystemTime() + cpu_ticks();
    setSeed((int64_t)before);
}
double randomDouble() { return shared().nextDouble(); }
void seedRandomDouble(int64_t seed) { shared().setSeed(seed); }

} // namespace rt4

// The thread that mixes the sound is a std::thread. The kit would give it 4 KB for its stack.
extern "C" int __real_pte_osThreadCreate(void* run, int stack, int priority, void* argument, void* handle);
extern "C" int __wrap_pte_osThreadCreate(void* run, int stack, int priority, void* argument, void* handle) { return __real_pte_osThreadCreate(run, std::max(stack, 48 * 1024), priority, argument, handle); }

namespace platform {

bool init() { return true; }
void runEventLoop() { exit(0); }
void catchUp() {  // the ticks do the rest
    if (layer::whenIdle != nullptr) layer::whenIdle();
    if (ticks::printProfile()) sound::report();
}
void post(const std::function<void()>& fn) { fn(); }
void exit(int code) { layer::finish(code); }
void restartOnExit() {}
void keepArguments(char**) {}
void startAgainIfAsked() {}
void noteFrame() {}
void allowPlayedInput(bool) {}

void sleep(int64_t milliseconds) {
    if (milliseconds <= 0) return;
    if (ticks::isGameThread()) {
        DelayThread((s32)milliseconds * 1000);
        return;
    }
    static bool isFirst = true;
    if (isFirst) ChangeThreadPriority(GetThreadId(), ticks::MIXING_PRIORITY);
    isFirst = false;
    const int64_t until = rt4::MonotonicClock::nanoseconds() + (milliseconds - 2) * 1000000;
    do ticks::wait(ticks::SAFELY);
    while (rt4::MonotonicClock::nanoseconds() < until);
}

int displayRefreshRate() { return 60; }
void displayArea(int& width, int& height) {
    width = 1920;  // for the client's choice of sizes. Its picture is the television's
    height = 1080;
}
std::vector<DisplayModeInfo> displayModes() { return std::vector<DisplayModeInfo>(); }
bool currentDisplayMode(DisplayModeInfo&) { return false; }

} // namespace platform
