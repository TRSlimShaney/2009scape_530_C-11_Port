#include "platform/Window.h"

#include <algorithm>
#include <cstdio>

#include "platform/Platform.h"
#include "platform/WindowState.h"

namespace platform {

namespace {

std::mutex s_windowsLock;
std::vector<WindowState*> s_windows;
WindowState* s_fullScreen = nullptr;  // of the platform's thread

// The pixel format of a window is fixed when it is created (Windows), so every window is made for OpenGL.
void setGlAttributes(int samples) {
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples > 0 ? 1 : 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
    for (SDL_GLattr color : {SDL_GL_RED_SIZE, SDL_GL_GREEN_SIZE, SDL_GL_BLUE_SIZE, SDL_GL_ALPHA_SIZE}) SDL_GL_SetAttribute(color, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
}

// The size that the window really has
void readSize(WindowState& state) {
    int width = 0, height = 0;
    SDL_GetWindowSize(state.window, &width, &height);
    std::lock_guard<std::mutex> lock(state.lock);
    if (width > 0) state.resize(width, height);
}

void leaveFullScreen() {
    if (s_fullScreen != nullptr && s_fullScreen->window != nullptr) {
        SDL_SetWindowFullscreen(s_fullScreen->window, 0);
        readSize(*s_fullScreen);
    }
    s_fullScreen = nullptr;
}

// Runs change(SDL_Window*) on the platform's thread, some time soon.
template <typename Change> void later(WindowState* state, const Change& change) {
    post([state, change] { if (state->window != nullptr) change(state->window); });
}

Window::Box common(const Window::Box& a, const Window::Box& b) {
    const int x = std::max(a.x, b.x), y = std::max(a.y, b.y);
    return Window::Box{x, y, std::min(a.x + a.width, b.x + b.width) - x, std::min(a.y + a.height, b.y + b.height) - y};
}

// With the lock, which it may give back. Areas are in the window.
void fillArea(WindowState& state, std::unique_lock<std::mutex>& lock, const Window::Box& wanted, int rgb) {
    const Window::Box area = common(wanted, {0, 0, state.width, state.height});
    if (area.width <= 0 || area.height <= 0) return;
    if (!state.keepsPixels) {
        lock.unlock();
        const std::vector<uint32_t> pixels((size_t)area.width * area.height, (uint32_t)rgb & 0xFFFFFF);
        callOnPlatform([&] { updateTexture(state, area, pixels.data(), area.width); });
        return;
    }
    for (int row = area.y; row < area.y + area.height; row++) std::fill_n(state.pixels.begin() + (size_t)row * state.width + area.x, area.width, (uint32_t)rgb & 0xFFFFFF);
    state.isChanged = true;
}

SDL_Cursor* s_cursor = nullptr;  // our own that is in use: SDL doesn't copy it

void useCursor(SDL_Cursor* cursor) {
    SDL_SetCursor(cursor != nullptr ? cursor : SDL_GetDefaultCursor());
    if (s_cursor != nullptr) SDL_FreeCursor(s_cursor);
    s_cursor = cursor;
}

} // namespace

// ---- for the platform's other files ------------------------------------------------------------

Scaling::Box WindowState::pictureBox() const {
    return picture.width == 0 ? Scaling::Box{0, 0, width, height} : Scaling::fit(shownWidth, shownHeight, shape);
}

void WindowState::resize(int newWidth, int newHeight) {
    shownWidth = newWidth;
    shownHeight = newHeight;
    if (picture.width != 0) {
        newWidth = picture.width;
        newHeight = picture.height;
    }
    if (width == newWidth && height == newHeight && pixels.empty() != keepsPixels) return;
    width = newWidth;
    height = newHeight;
    std::vector<uint32_t>(keepsPixels ? (size_t)width * height : 0).swap(pixels);
    isChanged = true;
}

std::string WindowState::takeCapturePath() {
    std::lock_guard<std::mutex> guard(lock);
    std::string path;
    path.swap(capturePath);
    return path;
}

void createWindow(WindowState& state) {
    if (state.window != nullptr) return;
    const int width = state.shownWidth > 0 ? state.shownWidth : 765, height = state.shownHeight > 0 ? state.shownHeight : 503;
    setGlAttributes(state.samples);
    for (Uint32 gl : {(Uint32)SDL_WINDOW_OPENGL, 0u}) {
        state.window = SDL_CreateWindow(state.title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, width, height, SDL_WINDOW_HIDDEN | SDL_WINDOW_RESIZABLE | gl);
        if (state.window != nullptr) break;
        std::fprintf(stderr, gl != 0 ? "platform: no OpenGL window (%s); HD will be unavailable\n" : "platform: SDL_CreateWindow failed: %s\n", SDL_GetError());
    }
    if (state.window == nullptr) return;
    SDL_SetWindowData(state.window, "rt4", &state);
    createRenderer(state);
    std::lock_guard<std::mutex> lock(state.lock);
    state.resize(width, height);
}

// Another number of samples needs another window. It gets the old one's title, place, size and looks, and
// fewer samples if the driver has no such format.
int recreateWindow(WindowState& state, int samples) {
    state.requestedSamples = samples;
    if (state.window == nullptr) {
        state.samples = samples;
        createWindow(state);
        return state.samples;
    }
    int x, y, width, height;
    SDL_GetWindowPosition(state.window, &x, &y);
    SDL_GetWindowSize(state.window, &width, &height);
    const Uint32 looks = SDL_GetWindowFlags(state.window)
                         & (SDL_WINDOW_RESIZABLE | SDL_WINDOW_BORDERLESS | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_SHOWN | SDL_WINDOW_HIDDEN);
    SDL_Window* window = nullptr;
    int got = samples;
    for (;; got = got > 2 ? got / 2 : 0) {
        setGlAttributes(got);
        window = SDL_CreateWindow(state.title.c_str(), x, y, width, height, looks | SDL_WINDOW_OPENGL);
        if (window != nullptr || got == 0) break;
    }
    if (window == nullptr) {
        std::fprintf(stderr, "platform: could not recreate the window: %s\n", SDL_GetError());
        return state.samples;
    }
    if (got != samples) std::fprintf(stderr, "platform: no %d-sample pixel format; using %d\n", samples, got);
    destroyRenderer(state);
    SDL_Window* const old = state.window;
    state.window = window;
    state.samples = got;
    SDL_SetWindowData(window, "rt4", &state);
    SDL_DestroyWindow(old);
    if (state.picture.width != 0) SDL_SetWindowMinimumSize(window, state.picture.width, state.picture.height);
    if (looks & SDL_WINDOW_SHOWN) SDL_RaiseWindow(window);
    return got;
}

std::vector<WindowState*> allWindows() {
    std::lock_guard<std::mutex> lock(s_windowsLock);
    return s_windows;
}

WindowState* stateOf(Uint32 windowId) {
    SDL_Window* const window = SDL_GetWindowFromID(windowId);
    return window == nullptr ? nullptr : static_cast<WindowState*>(SDL_GetWindowData(window, "rt4"));
}

WindowState* frontWindow() {
    if (s_fullScreen != nullptr && s_fullScreen->window != nullptr) return s_fullScreen;
    const std::vector<WindowState*> windows = allWindows();
    return windows.empty() || windows[0]->window == nullptr ? nullptr : windows[0];
}

void overlayChanged() {
    {
        std::lock_guard<std::mutex> all(s_windowsLock);
        for (WindowState* state : s_windows) {
            std::lock_guard<std::mutex> lock(state->lock);
            state->isChanged = true;
        }
    }
    wake();
}

// ---- Window ------------------------------------------------------------------------------------

Window::Window() : state_(new WindowState()) {
    std::lock_guard<std::mutex> lock(s_windowsLock);
    s_windows.push_back(state_);
}

Window::~Window() {
    removeCanvas();
    WindowState* const state = state_;
    {
        std::lock_guard<std::mutex> lock(s_windowsLock);
        s_windows.erase(std::remove(s_windows.begin(), s_windows.end(), state), s_windows.end());
    }
    post([state] {
        if (s_fullScreen == state) leaveFullScreen();
        destroyRenderer(*state);
        if (state->window != nullptr) SDL_DestroyWindow(state->window);
        delete state;
    });
}

void Window::show() {
    callOnPlatform([this] {
        createWindow(*state_);
        if (state_->window == nullptr) return;
        SDL_ShowWindow(state_->window);
        readSize(*state_);
    });
}

void Window::toFront() { later(state_, SDL_RaiseWindow); }

void Window::center() {
    later(state_, [](SDL_Window* window) { SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED); });
}

Window::Size Window::size() const {
    std::lock_guard<std::mutex> lock(state_->lock);
    return Size{state_->width, state_->height};
}

void Window::setSize(int width, int height) {
    callOnPlatform([=] {
        if (state_->window != nullptr) SDL_SetWindowSize(state_->window, width, height);
        std::lock_guard<std::mutex> lock(state_->lock);
        state_->resize(width, height);
    });
}

void Window::setPicture(const Size& picture, const Size& shape, bool isKept, const Size& output) {
    callOnPlatform([=] {
        if (state_->window != nullptr) SDL_SetWindowMinimumSize(state_->window, picture.width, picture.height);  // it is drawn at its size first
        std::lock_guard<std::mutex> lock(state_->lock);
        state_->picture = {0, 0, picture.width, picture.height};
        state_->shape = {0, 0, shape.width, shape.height};
        state_->keepsPixels = isKept;
        state_->outputWidth = output.width;
        state_->outputHeight = output.height;
        state_->resize(state_->shownWidth, state_->shownHeight);
    });
}

Window::Size Window::shownSize() const {
    std::lock_guard<std::mutex> lock(state_->lock);
    return Size{state_->shownWidth, state_->shownHeight};
}

void Window::setTitle(const std::string& title) {
    {
        std::lock_guard<std::mutex> lock(state_->lock);
        if (state_->title == title) return;
        state_->title = title;
    }
    later(state_, [title](SDL_Window* window) { SDL_SetWindowTitle(window, title.c_str()); });
}

void Window::setIcon(const int* rgb, int width, int height) {
    const std::vector<int> pixels(rgb, rgb + (size_t)width * height);
    later(state_, [=](SDL_Window* window) {
        SDL_Surface* const surface = SDL_CreateRGBSurfaceWithFormatFrom(const_cast<int*>(pixels.data()), width, height, 32, width * 4, SDL_PIXELFORMAT_RGB888);
        if (surface == nullptr) return;
        SDL_SetWindowIcon(window, surface);  // copies it
        SDL_FreeSurface(surface);
    });
}

bool Window::fillDisplay(const DisplayModeInfo& mode) {
    bool isDone = false;
    callOnPlatform([&] {
        leaveFullScreen();
        createWindow(*state_);
        SDL_Window* const window = state_->window;
        if (window == nullptr) return;
        SDL_SetWindowResizable(window, SDL_FALSE);
        SDL_SetWindowBordered(window, SDL_FALSE);
        SDL_DisplayMode wanted = {}, closest;
        wanted.w = mode.width;
        wanted.h = mode.height;
        wanted.refresh_rate = mode.refreshRate;
        if (SDL_GetClosestDisplayMode(0, &wanted, &closest) == nullptr) return;
        s_fullScreen = state_;
        SDL_SetWindowDisplayMode(window, &closest);
        SDL_SetWindowFullscreen(window, SDL_WINDOW_FULLSCREEN);
        SDL_ShowWindow(window);
        SDL_RaiseWindow(window);
        readSize(*state_);
        isDone = true;
    });
    return isDone;
}

void endFullScreen() { callOnPlatform(leaveFullScreen); }

void Window::setCanvas(const Box& place) {
    std::lock_guard<std::mutex> lock(state_->lock);
    state_->hasCanvas = true;
    state_->canvas = place;
}

void Window::removeCanvas() {
    {
        std::lock_guard<std::mutex> lock(state_->lock);
        state_->hasCanvas = false;
    }
    post(forgetMouse);
}

void Window::drawOnCanvas(const int* pixels, int width, int height, const Box& part) {
    {
        std::unique_lock<std::mutex> lock(state_->lock);
        const Box canvas = state_->canvas;
        const Box onCanvas = common(common(part, {0, 0, width, height}), {0, 0, canvas.width, canvas.height});
        const Box area = common({onCanvas.x + canvas.x, onCanvas.y + canvas.y, onCanvas.width, onCanvas.height}, {0, 0, state_->width, state_->height});
        if (!state_->hasCanvas || area.width <= 0 || area.height <= 0) return;
        if (!state_->keepsPixels) {
            lock.unlock();
            const int* const first = pixels + (size_t)(area.y - canvas.y) * width + (area.x - canvas.x);
            callOnPlatform([&] { updateTexture(*state_, area, reinterpret_cast<const uint32_t*>(first), width); });
            return;
        }
        for (int row = area.y; row < area.y + area.height; row++)
            std::copy_n(pixels + (size_t)(row - canvas.y) * width + (area.x - canvas.x), area.width, state_->pixels.begin() + (size_t)row * state_->width + area.x);
        state_->isChanged = true;
    }
    wake();
}

void Window::fillOnCanvas(const Box& area, int rgb) {
    {
        std::unique_lock<std::mutex> lock(state_->lock);
        const Box canvas = state_->canvas;
        if (state_->hasCanvas) fillArea(*state_, lock, common({area.x + canvas.x, area.y + canvas.y, area.width, area.height}, canvas), rgb);
    }
    wake();
}

void Window::fill(const Box& area, int rgb) {
    {
        std::unique_lock<std::mutex> lock(state_->lock);
        fillArea(*state_, lock, area, rgb);
    }
    wake();
}

// ---- the pointer -------------------------------------------------------------------------------

void setCursor(const int* argb, int width, int height, int hotX, int hotY) {
    if (width <= 0 || height <= 0) return;
    const std::vector<int> pixels(argb, argb + (size_t)width * height);
    const int x = std::max(0, std::min(hotX, width - 1)), y = std::max(0, std::min(hotY, height - 1));
    post([=] {
        SDL_Surface* const surface = SDL_CreateRGBSurfaceWithFormatFrom(const_cast<int*>(pixels.data()), width, height, 32, width * 4, SDL_PIXELFORMAT_ARGB8888);
        if (surface == nullptr) return;
        SDL_Cursor* const cursor = SDL_CreateColorCursor(surface, x, y);
        SDL_FreeSurface(surface);
        if (cursor != nullptr) useCursor(cursor);
    });
}

void setUsualCursor() { post([] { useCursor(nullptr); }); }

} // namespace platform
