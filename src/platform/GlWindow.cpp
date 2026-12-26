#include "platform/GlWindow.h"

#include <algorithm>
#include <cstdio>
#include <stdexcept>

#include "platform/OpenGL.h"
#include "platform/Overlay.h"
#include "platform/Png.h"
#include "platform/Window.h"
#include "platform/WindowState.h"

namespace platform {

namespace {

SDL_GLContext createContext(WindowState& state) {
    // A compatibility context: SDL then asks for a legacy context, which drivers give at their highest
    // compatibility-profile version.
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
    SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 0);
    for (;;) {
        const SDL_GLContext context = SDL_GL_CreateContext(state.window);
        if (context == nullptr) {
            std::fprintf(stderr, "platform: SDL_GL_CreateContext failed: %s\n", SDL_GetError());
            return nullptr;
        }
        if (state.samples == 0) return context;
        // A window can be created with a sample count the driver has no pixel format for; the format is
        // then not multisampled at all. Fewer may do.
        int buffers = 0, samples = 0;
        SDL_GL_GetAttribute(SDL_GL_MULTISAMPLEBUFFERS, &buffers);
        SDL_GL_GetAttribute(SDL_GL_MULTISAMPLESAMPLES, &samples);
        if (buffers != 0 && samples > 0) {
            std::printf("platform: GL context with %d samples\n", samples);
            std::fflush(stdout);
            return context;
        }
        SDL_GL_MakeCurrent(state.window, nullptr);
        SDL_GL_DeleteContext(context);
        const int requested = state.requestedSamples, fewer = state.samples > 2 ? state.samples / 2 : 0;
        std::fprintf(stderr, "platform: no %d-sample pixel format; trying %d\n", state.samples, fewer);
        recreateWindow(state, fewer);
        state.requestedSamples = requested;  // so that it is not tried again
    }
}

// What is about to be shown
void capture(const std::string& path, int width, int height) {
    if (width <= 0 || height <= 0) return;
    std::vector<uint32_t> pixels((size_t)width * height);
    glReadBuffer(GL_BACK);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, width, height, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, pixels.data());
    for (int y = 0; y < height / 2; y++) std::swap_ranges(pixels.begin() + (size_t)y * width, pixels.begin() + (size_t)(y + 1) * width, pixels.begin() + (size_t)(height - 1 - y) * width);
    writePng(path, pixels.data(), width, height);
    std::printf("platform: screenshot %s (%dx%d, GL)\n", path.c_str(), width, height);
    std::fflush(stdout);
}

} // namespace

GlWindow::GlWindow(Window& window, int samples) : state_(*window.state()) {
    bool isDone = false;
    callOnPlatform([this, samples, &isDone] {
        createWindow(state_);
        if (state_.window != nullptr && samples >= 0 && state_.requestedSamples != samples) recreateWindow(state_, samples);
        if (state_.window == nullptr || !(SDL_GetWindowFlags(state_.window) & SDL_WINDOW_OPENGL)) return;
        destroyRenderer(state_);
        state_.isGl = true;
        isDone = true;
    });
    if (!isDone) throw std::runtime_error("the window has no pixel format for OpenGL");
}

GlWindow::~GlWindow() {
    if (isCurrent_) {
        OpenGl::unload();
        SDL_GL_MakeCurrent(state_.window, nullptr);
    }
    if (context_ != nullptr) SDL_GL_DeleteContext(static_cast<SDL_GLContext>(context_));
    callOnPlatform([this] {
        state_.isGl = false;
        std::lock_guard<std::mutex> lock(state_.lock);
        state_.isChanged = true;
    });
}

bool GlWindow::makeCurrent() {
    if (state_.window == nullptr) return false;
    if (context_ == nullptr) {
        // SDL's attributes are for the whole program, so it is made on the platform's thread, which then
        // lets go of it.
        callOnPlatform([this] {
            context_ = createContext(state_);
            if (context_ != nullptr) SDL_GL_MakeCurrent(state_.window, nullptr);
        });
        if (context_ == nullptr) return false;
    }
    if (SDL_GL_MakeCurrent(state_.window, static_cast<SDL_GLContext>(context_)) != 0) {
        std::fprintf(stderr, "platform: SDL_GL_MakeCurrent failed: %s\n", SDL_GetError());
        return false;
    }
    if (!isCurrent_) OpenGl::load();
    isCurrent_ = true;
    return true;
}

void GlWindow::swapBuffers() {
    int width = 0, height = 0;
    SDL_GL_GetDrawableSize(state_.window, &width, &height);
    if (Overlay::isOpen()) Overlay::drawGl(width, height);
    const std::string path = state_.takeCapturePath();
    if (!path.empty()) capture(path, width, height);
    SDL_GL_SwapWindow(state_.window);
}

void GlWindow::getCanvasOrigin(int& x, int& y) const {
    x = y = 0;
    std::lock_guard<std::mutex> lock(state_.lock);
    if (Scaling::fillsWindow() || !state_.hasCanvas) return;
    x = state_.canvas.x;
    y = state_.height - (state_.canvas.y + state_.canvas.height);
}

} // namespace platform
