// What the client needs of the system (src/platform), for running it on a PlayStation 2 to see how long it takes. Most of it
// does nothing: there is no sound and no controller, and the picture is only shown now and then. The clock isn't a
// real one: it only goes on while the client waits, so that the game does the same on every computer, however slow.
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "Clocks.h"
#include "Layer.h"
#include "core/Files.h"
#include "core/MonotonicClock.h"
#include "platform/Gamepad.h"
#include "platform/Net.h"
#include "platform/Platform.h"
#include "platform/SoundOutput.h"
#include "platform/Window.h"

namespace layer {
int64_t now = 1000000000LL * 1000;  // nanoseconds
bool isReal = false;
void (*whenIdle)() = nullptr;

// What went by since the last time; less than the counter of ticks goes around in
void followClock() {
    static uint32_t last = 0;
    static int64_t left = 0;
    static bool wasReal = false;
    const uint32_t ticks = clocks::ticks();
    if (isReal && wasReal) {
        left += (int64_t)(uint32_t)(ticks - last) * 1000000;
        now += left / clocks::ticksPerMillisecond();
        left %= clocks::ticksPerMillisecond();
    }
    wasReal = isReal;
    last = ticks;
}
void (*whenShown)(const int*, int, int) = nullptr;
void (*whenFilled)(const platform::Window::Box&, int) = nullptr;
platform::WindowListener* listener = nullptr;
bool hasController = false;
}

namespace rt4 {
std::atomic<int64_t> MonotonicClock::leapMillis(0);
int64_t MonotonicClock::currentTimeMillis() { return 1700000000000LL + layer::now / 1000000; }
int64_t MonotonicClock::nanoseconds() { return layer::now; }
}

namespace platform {

Network* network = nullptr;  // main.cpp has one
void Network::start(const std::function<void()>& job) { job(); }
std::unique_ptr<Socket> Network::connect(const std::string&, int) { return nullptr; }
std::string Network::hostName(int) { return std::string(); }
std::vector<std::string> Network::addresses(const std::string&) { return std::vector<std::string>(); }
void Network::openBrowser(const std::string&) {}


bool init() { return true; }
void runEventLoop() { exit(0); }
void catchUp() {
    layer::followClock();
    if (layer::whenIdle != nullptr) layer::whenIdle();
}
void post(const std::function<void()>& fn) { fn(); }
void exit(int code) { layer::finish(code); }
void restartOnExit() {}
void keepArguments(char**) {}
void startAgainIfAsked() {}
void noteFrame() {}
void allowPlayedInput(bool) {}
void sleep(int64_t milliseconds) {
    const int64_t until = layer::now + std::max<int64_t>(milliseconds, 1) * 1000000;
    if (!layer::isReal) layer::now = until;
    while (layer::now < until) layer::followClock();
}
int displayRefreshRate() { return 60; }
void displayArea(int& width, int& height) { width = 1920; height = 1080; }
std::vector<DisplayModeInfo> displayModes() { return std::vector<DisplayModeInfo>(); }
bool currentDisplayMode(DisplayModeInfo&) { return false; }

bool Gamepad::connected() { return false; }
void Gamepad::assign(const int*) {}
Gamepad::Button Gamepad::shown(Button button) { return button; }
const char* Gamepad::nameOf(Button) { return ""; }
void Gamepad::nameLikePlayStation(bool) {}
bool Gamepad::isPlayStation() { return true; }
void Gamepad::deadZone(float) {}
void Gamepad::rumble(float, int) {}
bool Gamepad::inUse() { return layer::hasController; }
bool Gamepad::held(Button) { return false; }
bool Gamepad::next(Button&) { return false; }
Gamepad::Stick Gamepad::leftStick() { return {0, 0}; }
Gamepad::Stick Gamepad::rightStick() { return {0, 0}; }

std::unique_ptr<SoundOutput> SoundOutput::open(int, int, int) { return nullptr; }
SoundOutput::~SoundOutput() {}
void SoundOutput::write(const int16_t*, int) {}
int SoundOutput::queuedFrames() const { return 0; }
void SoundOutput::clear() {}

} // namespace platform
