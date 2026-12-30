// Shows what the software renderer drew.
#include <cstdio>
#include <cstring>

#include "platform/Overlay.h"
#include "platform/Png.h"
#include "platform/WindowState.h"

namespace platform {

namespace {

SDL_Rect rectOf(const Scaling::Box& box) { return SDL_Rect{box.x, box.y, box.width, box.height}; }

void destroy(SDL_Texture*& texture) {
    if (texture != nullptr) SDL_DestroyTexture(texture);
    texture = nullptr;
}

// Where the canvas is, and where it is shown. False if that is where it is.
bool isScaled(WindowState& state, Scaling::Box& canvas, Scaling::Box& shown) {
    const bool isFilling = state.isGl && Scaling::fillsWindow();
    std::lock_guard<std::mutex> lock(state.lock);
    if (!isFilling && (state.isGl || (!Scaling::enabled() && state.picture.width == 0))) return false;
    if (!state.hasCanvas) return false;
    canvas = state.canvas;
    if (isFilling) {  // it can be larger than the window, too
        shown = state.pictureBox();
        return true;
    }
    if (canvas.width <= 0 || canvas.height <= 0 || canvas.x < 0 || canvas.y < 0 || canvas.x + canvas.width > state.width || canvas.y + canvas.height > state.height) return false;
    if (state.picture.width != 0) {
        shown = state.pictureBox();
        return true;
    }
    shown = Scaling::fit(state.width, state.height, canvas);
    return shown.width != canvas.width || shown.height != canvas.height || shown.x != canvas.x || shown.y != canvas.y;
}

void drawPicture(WindowState& state) {
    SDL_Renderer* const renderer = state.renderer;
    Scaling::Box canvas, shown;
    if (!isScaled(state, canvas, shown)) {
        SDL_RenderCopy(renderer, state.texture, nullptr, nullptr);
        return;
    }
    const SDL_Rect from = rectOf(canvas), to = rectOf(shown);
    // On the way it is made larger, each pixel repeated, or as small as a console's output
    const bool isReduced = state.outputWidth > 0;
    const int times = Scaling::repeat(canvas, shown);
    const int width = isReduced ? state.outputWidth : canvas.width * times, height = isReduced ? state.outputHeight : canvas.height * times;
    if (state.repeated == nullptr || state.repeatedWidth != width || state.repeatedHeight != height) {
        destroy(state.repeated);
        state.repeated = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_TARGET, width, height);
        state.repeatedWidth = width;
        state.repeatedHeight = height;
    }
    if (state.repeated != nullptr && SDL_SetRenderTarget(renderer, state.repeated) == 0) {
        SDL_SetTextureScaleMode(state.texture, isReduced ? SDL_ScaleModeLinear : SDL_ScaleModeNearest);
        SDL_RenderCopy(renderer, state.texture, &from, nullptr);
        SDL_SetRenderTarget(renderer, nullptr);
        SDL_SetTextureScaleMode(state.repeated, SDL_ScaleModeLinear);
        SDL_RenderCopy(renderer, state.repeated, nullptr, &to);
    } else {  // a renderer that can't: bilinear alone
        SDL_SetTextureScaleMode(state.texture, SDL_ScaleModeLinear);
        SDL_RenderCopy(renderer, state.texture, &from, &to);
    }
}

// The port's own menu
void drawOverlay(WindowState& state) {
    SDL_Renderer* const renderer = state.renderer;
    Overlay::Picture picture;
    if (!Overlay::current(picture)) return;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, (Uint8)(Overlay::DIM >> 24));
    SDL_RenderFillRect(renderer, nullptr);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    int width = 0, height = 0;
    if (state.overlay != nullptr && (SDL_QueryTexture(state.overlay, nullptr, nullptr, &width, &height) != 0 || width != picture.width || height != picture.height)) destroy(state.overlay);
    if (state.overlay == nullptr) {
        state.overlay = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, picture.width, picture.height);
        if (state.overlay == nullptr) return;
        SDL_SetTextureBlendMode(state.overlay, SDL_BLENDMODE_BLEND);
    }
    SDL_UpdateTexture(state.overlay, nullptr, picture.pixels.data(), picture.width * 4);
    const SDL_Rect to = {picture.x, picture.y, picture.width, picture.height};
    SDL_RenderCopy(renderer, state.overlay, nullptr, &to);
}

void capture(SDL_Renderer* renderer, const std::string& path) {
    int width = 0, height = 0;
    SDL_GetRendererOutputSize(renderer, &width, &height);
    std::vector<uint32_t> pixels((size_t)width * height);
    if (SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_RGB888, pixels.data(), width * 4) == 0) writePng(path, pixels.data(), width, height);
    std::printf("platform: screenshot %s (%dx%d)\n", path.c_str(), width, height);
    std::fflush(stdout);
}

} // namespace

// SDL's OpenGL driver if it can be, so that there is no other kind of context when the HD renderer takes
// the window over (GlWindow.h).
void createRenderer(WindowState& state) {
    int gl = -1;
    for (int i = 0; i < SDL_GetNumRenderDrivers(); i++) {
        SDL_RendererInfo info;
        if (SDL_GetRenderDriverInfo(i, &info) == 0 && std::strcmp(info.name, "opengl") == 0) gl = i;
    }
    state.renderer = SDL_CreateRenderer(state.window, gl, SDL_RENDERER_ACCELERATED);
    if (state.renderer == nullptr && gl != -1) state.renderer = SDL_CreateRenderer(state.window, -1, SDL_RENDERER_ACCELERATED);
    if (state.renderer == nullptr) state.renderer = SDL_CreateRenderer(state.window, -1, SDL_RENDERER_SOFTWARE);
}

void destroyRenderer(WindowState& state) {
    destroy(state.overlay);
    destroy(state.repeated);
    destroy(state.texture);
    if (state.renderer != nullptr) SDL_DestroyRenderer(state.renderer);
    state.renderer = nullptr;
}

namespace {

// With the lock
void fitTexture(WindowState& state) {
    if (state.texture != nullptr && state.textureWidth == state.width && state.textureHeight == state.height) return;
    destroy(state.texture);
    state.texture = SDL_CreateTexture(state.renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, state.width, state.height);
    state.textureWidth = state.width;
    state.textureHeight = state.height;
    if (state.texture == nullptr || state.keepsPixels) return;
    const std::vector<uint32_t> black((size_t)state.width * state.height);
    SDL_UpdateTexture(state.texture, nullptr, black.data(), state.width * 4);
}

} // namespace

void updateTexture(WindowState& state, const Scaling::Box& area, const uint32_t* pixels, int perRow) {
    if (state.window == nullptr || state.isGl) return;
    if (state.renderer == nullptr) createRenderer(state);
    if (state.renderer == nullptr) return;
    std::lock_guard<std::mutex> lock(state.lock);
    fitTexture(state);
    const SDL_Rect to = rectOf(area);
    if (state.texture != nullptr) SDL_UpdateTexture(state.texture, &to, pixels, perRow * 4);
    state.isChanged = true;
}

void present(WindowState& state) {
    if (state.window == nullptr || state.isGl) return;
    if (state.renderer == nullptr) createRenderer(state);
    if (state.renderer == nullptr) return;
    {
        std::lock_guard<std::mutex> lock(state.lock);
        if (!state.isChanged) return;
        state.isChanged = false;
        fitTexture(state);
        if (state.texture != nullptr && state.keepsPixels) SDL_UpdateTexture(state.texture, nullptr, state.pixels.data(), state.width * 4);
    }
    SDL_RenderClear(state.renderer);
    if (state.texture != nullptr) drawPicture(state);
    drawOverlay(state);
    const std::string path = state.takeCapturePath();
    if (!path.empty()) capture(state.renderer, path);
    SDL_RenderPresent(state.renderer);
}

void toCanvas(WindowState& state, int& x, int& y) {
    Scaling::Box canvas, shown;
    if (isScaled(state, canvas, shown)) Scaling::toCanvas(canvas, shown, x, y);
}

} // namespace platform
