#include "platform/Platform.h"

#include "core/QuickExit.h"

#include <SDL.h>

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <thread>

#include "core/Options.h"
#include "core/Errors.h"
#include "core/OneThread.h"
#include "platform/Gamepad.h"
#include "platform/WindowState.h"

#if defined(_WIN32)
extern "C" __declspec(dllimport) unsigned __stdcall timeBeginPeriod(unsigned);  // winmm
#endif

namespace platform {

namespace {

std::thread::id s_thread;  // the platform's
Uint32 s_wakeEvent = (Uint32)-1;
std::atomic<bool> s_isWaking(false);
std::mutex s_postedLock;
std::deque<std::function<void()>> s_posted;

bool isPlatformThread() { return std::this_thread::get_id() == s_thread; }

void runPosted() {
    for (;;) {
        std::function<void()> fn;
        {
            std::lock_guard<std::mutex> lock(s_postedLock);
            if (s_posted.empty()) return;
            fn = s_posted.front();
            s_posted.pop_front();
        }
        fn();
    }
}

DisplayModeInfo infoOf(const SDL_DisplayMode& mode) { return DisplayModeInfo{mode.w, mode.h, (int)SDL_BYTESPERPIXEL(mode.format) * 8, mode.refresh_rate}; }

} // namespace

bool init() {
    s_thread = std::this_thread::get_id();
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_WINDOWS_DISABLE_THREAD_NAMING, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        std::fprintf(stderr, "platform: SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }
    Gamepad::init();
    s_wakeEvent = SDL_RegisterEvents(1);
    SDL_StartTextInput();
    return true;
}

namespace {

void handleWaiting(int milliseconds) {
    static const Uint32 start = SDL_GetTicks();
    runTestControl(SDL_GetTicks() - start);
    SDL_Event e;
    for (bool isEvent = (milliseconds > 0 ? SDL_WaitEventTimeout(&e, milliseconds) : SDL_PollEvent(&e)) != 0; isEvent; isEvent = SDL_PollEvent(&e) != 0) {
        if (e.type == s_wakeEvent) s_isWaking = false;
        else handleEvent(e);
    }
    runPosted();
    for (WindowState* state : allWindows()) present(*state);
}

} // namespace

void runEventLoop() {
    for (;;) handleWaiting(16);
}

void catchUp() { handleWaiting(0); }

void wake() {
    if (rt4::OneThread::isOn()) return;  // it is awake
    if (s_wakeEvent == (Uint32)-1 || s_isWaking.exchange(true)) return;
    SDL_Event e = {};
    e.type = s_wakeEvent;
    SDL_PushEvent(&e);
}

void post(const std::function<void()>& fn) {
    if (isPlatformThread()) return fn();
    {
        std::lock_guard<std::mutex> lock(s_postedLock);
        s_posted.push_back(fn);
    }
    s_isWaking = false;
    wake();
}

void callOnPlatform(const std::function<void()>& fn) {
    if (s_thread == std::thread::id()) throw rt4::Error("platform::init() has not been called");
    if (isPlatformThread()) return fn();
    std::mutex mutex;
    std::condition_variable changed;
    bool isDone = false;
    post([&] {
        fn();
        std::lock_guard<std::mutex> lock(mutex);
        isDone = true;
        changed.notify_one();
    });
    std::unique_lock<std::mutex> lock(mutex);
    changed.wait(lock, [&] { return isDone; });
}

void exit(int code) {
    startAgainIfAsked();
    rt4::quickExit(code);
}

void sleep(int64_t milliseconds) {
#if defined(_WIN32)
    // Windows may wake sleepers only every 15.6 ms unless asked for better, too coarse for pacing frames.
    static const unsigned asked = timeBeginPeriod(1);
    (void)asked;
#endif
    if (milliseconds > 0) std::this_thread::sleep_for(std::chrono::milliseconds(milliseconds));
}

int displayRefreshRate() {
    SDL_DisplayMode mode;
    return SDL_GetCurrentDisplayMode(0, &mode) == 0 ? mode.refresh_rate : 0;
}

void displayArea(int& width, int& height) {
    SDL_Rect area;
    const bool isKnown = SDL_GetDisplayUsableBounds(0, &area) == 0;
    width = isKnown ? area.w : 0;
    height = isKnown ? area.h : 0;
}

std::vector<DisplayModeInfo> displayModes() {
    std::vector<DisplayModeInfo> modes;
    callOnPlatform([&modes] {
        for (int i = 0; i < SDL_GetNumDisplayModes(0); i++) {
            SDL_DisplayMode mode;
            if (SDL_GetDisplayMode(0, i, &mode) == 0) modes.push_back(infoOf(mode));
        }
    });
    return modes;
}

bool currentDisplayMode(DisplayModeInfo& mode) {
    bool isKnown = false;
    callOnPlatform([&] {
        SDL_DisplayMode now;
        isKnown = SDL_GetCurrentDisplayMode(0, &now) == 0;
        if (isKnown) mode = infoOf(now);
    });
    return isKnown;
}


} // namespace platform
