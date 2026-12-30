// For the files of src/platform that share the windows.
#ifndef RT4_PLATFORM_WINDOWSTATE_H
#define RT4_PLATFORM_WINDOWSTATE_H

#include <SDL.h>

#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <vector>

#include "platform/Scaling.h"

namespace platform {

struct WindowState {
    // Of the platform's thread
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;  // the pixels
    int textureWidth = 0, textureHeight = 0;
    SDL_Texture* overlay = nullptr;   // platform/Overlay.h's picture
    SDL_Texture* repeated = nullptr;  // Scaling: the picture with each pixel repeated
    int repeatedWidth = 0, repeatedHeight = 0;
    // The multisampling that its pixel format has, and what was last asked for: the driver may give less.
    int samples = 0;
    int requestedSamples = 0;

    // While there is a GlWindow the window's pixels are OpenGL's: the renderer and its textures are gone.
    std::atomic<bool> isGl{false};

    // Of any thread, with the lock
    std::mutex lock;
    std::vector<uint32_t> pixels;  // 0x00RRGGBB
    bool keepsPixels = true;       // else they are only in the texture
    int width = 0, height = 0;
    Scaling::Box picture = {0, 0, 0, 0}, shape = {0, 0, 0, 0};  // Window::setPicture's sizes, if there are any
    int outputWidth = 0, outputHeight = 0;
    int shownWidth = 0, shownHeight = 0;                        // the window's own
    bool isChanged = false;  // and not shown yet
    std::string title = "Jagex";
    bool hasCanvas = false;
    Scaling::Box canvas = {0, 0, 0, 0};
    std::string capturePath;  // the next picture that is shown is written there

    void resize(int newWidth, int newHeight);  // with the lock
    Scaling::Box pictureBox() const;  // where the picture is shown; with the lock
    std::string takeCapturePath();
};

// Runs fn on the platform's thread and waits until it is done.
void callOnPlatform(const std::function<void()>& fn);
void wake();  // the platform's thread

// ---- Window.cpp, on the platform's thread ----
void createWindow(WindowState& state);  // unless it has one
int recreateWindow(WindowState& state, int samples);  // gives the samples it got
std::vector<WindowState*> allWindows();
WindowState* stateOf(Uint32 windowId);  // null if it isn't ours
WindowState* frontWindow();  // the full-screen one if there is one, else the first; null if none is shown

// ---- WindowPicture.cpp, on the platform's thread ----
void createRenderer(WindowState& state);
void destroyRenderer(WindowState& state);
void present(WindowState& state);
void updateTexture(WindowState& state, const Scaling::Box& area, const uint32_t* pixels, int perRow);  // for one that keeps no pixels
void toCanvas(WindowState& state, int& x, int& y);  // the mouse's place in the window, as the game sees it

// ---- WindowInput.cpp, on the platform's thread ----
void handleEvent(const SDL_Event& e);
void forgetMouse();  // the canvas it was on is gone

// ---- TestControl.cpp ----
void runTestControl(Uint32 elapsed);  // milliseconds since the start

} // namespace platform

#endif
