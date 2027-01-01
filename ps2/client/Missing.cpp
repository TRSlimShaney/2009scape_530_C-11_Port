// What a PlayStation 2 doesn't have of the system that the client knows (src/platform): OpenGL and what belongs to it, fonts of the
// system, MIDI devices, windows over the game's, and a real window: the one there is has the television's picture.
#include "Layer.h"

#include <memory>
#include <string>
#include <vector>

#include "platform/Fsr.h"
#include "platform/GlWindow.h"
#include "platform/MidiOutput.h"
#include "platform/OpenGL.h"
#include "platform/Overlay.h"
#include "platform/SharpTexture.h"
#include "platform/Smaa.h"
#include "platform/Text.h"
#include "platform/TextureCache.h"
#include "platform/Window.h"

#define RT4_GL_DEFINE(result, name, parameters) result(RT4_GL_API* name) parameters = nullptr;
RT4_GL_FUNCTIONS(RT4_GL_DEFINE)

namespace platform {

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
void Window::fillOnCanvas(const Box& area, int rgb) { if (layer::whenFilled != nullptr) layer::whenFilled(area, rgb); }
void Window::fill(const Box&, int) {}
void endFullScreen() {}
void setWindowListener(WindowListener* to) { layer::listener = to; }
void setCursor(const int*, int, int, int, int) {}
void setUsualCursor() {}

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

bool Overlay::isOpen() { return false; }
void Overlay::close() {}
void Overlay::toggle() {}
void Overlay::press(Key) {}
bool Overlay::next(Input&) { return false; }
void Overlay::show(const Picture&) {}
// The only text that the client wants from the system is beside its bar at the start. The kit has letters of 8 x 8 for that.
enum { ACROSS = 11, DOWN = 14, ABOVE = 12 };
int textWidth(const std::string&, int, int, const std::string& s) { return (int)s.size() * ACROSS; }
int textAscent(const std::string&, int, int) { return ABOVE; }
int textDescent(const std::string&, int, int) { return DOWN - ABOVE; }
int textLeading(const std::string&, int, int) { return 0; }
#ifdef _EE
extern "C" const uint8_t msx[];
bool renderText(const std::string&, int, int, const std::string& s, std::vector<uint8_t>& mask, int& width, int& height, int& baseline) {
    width = (int)s.size() * ACROSS;
    height = DOWN;
    baseline = ABOVE;
    mask.assign((size_t)(width * height), 0);
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) {
            const int letter = (uint8_t)s[(size_t)(x / ACROSS)] & 127;
            if ((msx[letter * 8 + y * 8 / DOWN] & 128 >> x % ACROSS * 8 / ACROSS) != 0) mask[(size_t)(y * width + x)] = 255;
        }
    return true;
}
#else
bool renderText(const std::string&, int, int, const std::string&, std::vector<uint8_t>&, int&, int&, int&) { return false; }
#endif
void forgetFonts() {}

} // namespace platform
