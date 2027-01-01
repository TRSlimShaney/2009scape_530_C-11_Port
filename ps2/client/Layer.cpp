// What the client needs of the system (src/platform), for running it on a PlayStation 2 to see how long it takes. Most of it
// does nothing: there is no sound, no controller and no OpenGL, and the picture is only shown now and then. The clock isn't a
// real one: it only goes on while the client waits, so that the game does the same on every computer, however slow.
#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "Clocks.h"
#include "Layer.h"
#include "core/Files.h"
#include "core/MonotonicClock.h"
#include "platform/Fsr.h"
#include "platform/Gamepad.h"
#include "platform/GlWindow.h"
#include "platform/MidiOutput.h"
#include "platform/Net.h"
#include "platform/OpenGL.h"
#include "platform/Overlay.h"
#include "platform/Platform.h"
#include "platform/SharpTexture.h"
#include "platform/Smaa.h"
#include "platform/SoundOutput.h"
#include "platform/Text.h"
#include "platform/TextureCache.h"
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
platform::WindowListener* listener = nullptr;
bool hasController = false;
}

namespace rt4 {
std::atomic<int64_t> MonotonicClock::leapMillis(0);
int64_t MonotonicClock::currentTimeMillis() { return 1700000000000LL + layer::now / 1000000; }
int64_t MonotonicClock::nanoseconds() { return layer::now; }
}

#define RT4_GL_DEFINE(result, name, parameters) result(RT4_GL_API* name) parameters = nullptr;
RT4_GL_FUNCTIONS(RT4_GL_DEFINE)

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

struct WindowState {
    int width = 765, height = 503;
    bool isFixed = false;  // the picture's size, whatever the window's
};
Window::Window() : state_(new WindowState()) {}
Window::~Window() { delete state_; }
void Window::show() {}
void Window::toFront() {}
void Window::center() {}
Window::Size Window::size() const { return {state_->width, state_->height}; }
void Window::setSize(int width, int height) {
    if (state_->isFixed) return;
    state_->width = width;
    state_->height = height;
}
void Window::setPicture(const Size& picture, const Size&, bool, const Size&) {
    state_->isFixed = true;
    state_->width = picture.width;
    state_->height = picture.height;
}
Window::Size Window::shownSize() const { return size(); }
void Window::setTitle(const std::string&) {}
void Window::setIcon(const int*, int, int) {}
bool Window::fillDisplay(const DisplayModeInfo&) { return false; }
void Window::setCanvas(const Box&) {}
void Window::removeCanvas() {}
void Window::drawOnCanvas(const int* pixels, int width, int height, const Box&) { if (layer::whenShown != nullptr) layer::whenShown(pixels, width, height); }
void Window::fillOnCanvas(const Box&, int) {}
void Window::fill(const Box&, int) {}
void endFullScreen() {}
void setWindowListener(WindowListener* to) { layer::listener = to; }
void setCursor(const int*, int, int, int, int) {}
void setUsualCursor() {}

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

GlWindow::GlWindow(Window& window, int) : state_(*window.state()) {}
GlWindow::~GlWindow() {}
bool GlWindow::makeCurrent() { return false; }
void GlWindow::swapBuffers() {}
bool GlWindow::restorePicture() { return false; }
void GlWindow::getCanvasOrigin(int& x, int& y) const { x = y = 0; }
bool OpenGl::isLoaded() { return false; }
int OpenGl::version() { return 0; }
std::string OpenGl::describe(GLenum) { return std::string(); }
bool OpenGl::hasExtension(const char*) { return false; }
void OpenGl::setSwapInterval(int) {}
int OpenGl::newTexture() { return 0; }
int OpenGl::newBuffer() { return 0; }
void OpenGl::deleteTexture(int) {}
void OpenGl::deleteBuffer(int) {}
int OpenGl::contextNumber() { return 0; }
bool SharpTexture::begin(int, int, int, int, int) { return false; }
void SharpTexture::end() {}
Smaa::Preset Smaa::preset_ = Smaa::OFF;
bool Smaa::parse(const std::string&, Preset&) { return false; }
const char* Smaa::name(Preset) { return ""; }
bool Smaa::supported() { return false; }
void Smaa::apply(int, int, int, int) {}
void Fsr::upload(const rt4::Array<int8_t>&, int, int, const rt4::Array<int8_t>&, int) {}
void TextureCache::setFolder(const std::string&) {}
bool TextureCache::has(const Key&) { return false; }
bool TextureCache::load(const Key&, Images&) { return false; }
std::shared_ptr<TextureCache::Job> TextureCache::make(const Key&, const rt4::Array<int8_t>&, bool, bool, bool) { return nullptr; }
int TextureCache::unfinished() { return 0; }
int TextureCache::threads() { return 0; }
void Scaling::enable(bool) {}
bool Scaling::enabled() { return false; }
void Scaling::fillWindow(bool) {}
bool Scaling::fillsWindow() { return false; }

std::vector<std::string> MidiOutput::devices() { return std::vector<std::string>(); }
std::unique_ptr<MidiOutput> MidiOutput::open(const std::string&) { return nullptr; }
MidiOutput::~MidiOutput() {}
void MidiOutput::send(uint32_t, int64_t) {}
void MidiOutput::setVolume(int) {}
void MidiOutput::silence() {}
std::unique_ptr<SoundOutput> SoundOutput::open(int, int, int) { return nullptr; }
SoundOutput::~SoundOutput() {}
void SoundOutput::write(const int16_t*, int) {}
int SoundOutput::queuedFrames() const { return 0; }
void SoundOutput::clear() {}

bool Overlay::isOpen() { return false; }
void Overlay::close() {}
void Overlay::toggle() {}
void Overlay::press(Key) {}
bool Overlay::next(Input&) { return false; }
void Overlay::show(const Picture&) {}
int textWidth(const std::string&, int, int size, const std::string& s) { return (int)s.size() * size / 2; }
int textAscent(const std::string&, int, int size) { return size; }
int textDescent(const std::string&, int, int size) { return size / 4; }
int textLeading(const std::string&, int, int) { return 0; }
bool renderText(const std::string&, int, int, const std::string&, std::vector<uint8_t>&, int&, int&, int&) { return false; }
void forgetFonts() {}

} // namespace platform
