// SDL2 implementation of the platform layer and of the AWT subset in platform/jext.h.
#include "jvm/QuickExit.h"
#include "platform/Platform.h"

#include <SDL.h>
#include <zlib.h>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <thread>
#include <vector>
#include "jvm/jdk.h"
#include "platform/jext.h"
#include "platform/Gamepad.h"
#include "platform/Overlay.h"
#include "platform/Scaling.h"
#include "platform/Text.h"

namespace platform {

// One SDL window behind a java.awt.Window.
struct WindowState {
    jext::java_awt_Window* owner = nullptr;
    SDL_Window* window = nullptr;
    SDL_Renderer* renderer = nullptr;
    SDL_Texture* texture = nullptr;
    int texW = 0, texH = 0;
    SDL_Texture* overlay = nullptr;  // platform/Overlay.h's picture
    SDL_Texture* repeated = nullptr;  // Scaling: the picture with each pixel repeated
    int repeatedW = 0, repeatedH = 0;
    // The window's pixels (0x00RRGGBB), written by any thread under `lock`, shown by the platform thread.
    std::mutex lock;
    std::vector<uint32_t> pixels;
    int width = 0, height = 0;
    bool dirty = false;
    std::string title = "Jagex";
    bool resizable = true;
    // A realized GLDrawable owns the window's pixels: the presenter (renderer, texture) is shut down.
    std::atomic<bool> gl{false};
    // Multisample count of the window's pixel format (fixed when the SDL window is created), and
    // the count last asked for (the driver may give fewer).
    int samples = 0;
    int requestedSamples = 0;
    // -Drt4.screenshot: the next presentWindow or GLDrawable.swapBuffers writes this PNG.
    std::mutex captureLock;
    std::string capturePath;
};

namespace {

std::thread::id g_platformThread;
Uint32 g_wakeEvent = (Uint32)-1;
std::mutex g_postLock;
std::deque<std::function<void()> > g_posted;
std::atomic<bool> g_wakePending(false);

bool writePng(const char* path, const uint32_t* px, int w, int h);
std::mutex g_windowsLock;
std::vector<WindowState*> g_windows;
WindowState* g_fullScreen = nullptr;  // (platform thread) the window GraphicsDevice made full screen

void wake() {
    if (g_wakeEvent == (Uint32)-1) return;
    if (g_wakePending.exchange(true)) return;
    SDL_Event e;
    std::memset(&e, 0, sizeof(e));
    e.type = g_wakeEvent;
    SDL_PushEvent(&e);
}

// Runs fn on the platform thread and waits for it (used for SDL calls that must happen there).
void callOnPlatform(const std::function<void()>& fn) {
    if (onPlatformThread()) { fn(); return; }
    std::mutex m;
    std::condition_variable cv;
    bool done = false;
    post([&]() {
        fn();
        std::lock_guard<std::mutex> l(m);
        done = true;
        cv.notify_one();
    });
    std::unique_lock<std::mutex> l(m);
    cv.wait(l, [&] { return done; });
}

// The SD presenter. It prefers SDL's OpenGL driver, so that the window's only kind of context is GL
// when the HD renderer takes the window over (jogl.h).
void createRenderer(WindowState* ws) {
    int gl = -1;
    for (int i = 0, n = SDL_GetNumRenderDrivers(); i < n; ++i) {
        SDL_RendererInfo info;
        if (SDL_GetRenderDriverInfo(i, &info) == 0 && std::strcmp(info.name, "opengl") == 0) gl = i;
    }
    ws->renderer = SDL_CreateRenderer(ws->window, gl, SDL_RENDERER_ACCELERATED);
    if (!ws->renderer && gl >= 0) ws->renderer = SDL_CreateRenderer(ws->window, -1, SDL_RENDERER_ACCELERATED);
    if (!ws->renderer) ws->renderer = SDL_CreateRenderer(ws->window, -1, SDL_RENDERER_SOFTWARE);
}

void destroyRenderer(WindowState* ws) {
    if (ws->overlay) SDL_DestroyTexture(ws->overlay);
    if (ws->repeated) SDL_DestroyTexture(ws->repeated);
    if (ws->texture) SDL_DestroyTexture(ws->texture);
    if (ws->renderer) SDL_DestroyRenderer(ws->renderer);
    ws->texture = nullptr;
    ws->overlay = nullptr;
    ws->repeated = nullptr;
    ws->renderer = nullptr;
    ws->texW = ws->texH = 0;
    ws->repeatedW = ws->repeatedH = 0;
}

// The pixel format of a window is fixed when it is created (Windows), so every window is made a GL
// window up front with the attributes of JOGL's default GLCapabilities: RGBA8, double buffered, a
// depth buffer.
void setGlAttributes(int samples) {
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLEBUFFERS, samples > 0 ? 1 : 0);
    SDL_GL_SetAttribute(SDL_GL_MULTISAMPLESAMPLES, samples);
    SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
}

void ensureWindow(WindowState* ws) {
    if (ws->window) return;
    Uint32 flags = SDL_WINDOW_HIDDEN | SDL_WINDOW_OPENGL | (ws->resizable ? SDL_WINDOW_RESIZABLE : 0);
    int w = ws->width > 0 ? ws->width : 765, h = ws->height > 0 ? ws->height : 503;
    setGlAttributes(ws->samples);
    ws->window = SDL_CreateWindow(ws->title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags);
    if (!ws->window) {
        std::fprintf(stderr, "platform: no OpenGL window (%s); HD will be unavailable\n", SDL_GetError());
        flags &= ~(Uint32)SDL_WINDOW_OPENGL;
        ws->window = SDL_CreateWindow(ws->title.c_str(), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags);
    }
    if (!ws->window) {
        std::fprintf(stderr, "platform: SDL_CreateWindow failed: %s\n", SDL_GetError());
        return;
    }
    SDL_SetWindowData(ws->window, "rt4", ws);
    createRenderer(ws);
    std::lock_guard<std::mutex> l(ws->lock);
    ws->width = w;
    ws->height = h;
    ws->pixels.assign((size_t)w * h, 0);
    ws->dirty = true;
}

// Multisampling is part of the pixel format, so a different sample count needs a new SDL window
// (Java gets one the same way: the client replaces the canvas). Keeps title, place, size, flags.
// Steps the count down when the driver has no such format; returns the count the window got.
int recreateWindow(WindowState* ws, int samples) {
    ws->requestedSamples = samples;
    if (!ws->window) {
        ws->samples = samples;
        ensureWindow(ws);
        return ws->samples;
    }
    int x, y, w, h;
    SDL_GetWindowPosition(ws->window, &x, &y);
    SDL_GetWindowSize(ws->window, &w, &h);
    Uint32 keep = SDL_GetWindowFlags(ws->window) & (SDL_WINDOW_RESIZABLE | SDL_WINDOW_BORDERLESS | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_FULLSCREEN_DESKTOP | SDL_WINDOW_SHOWN | SDL_WINDOW_HIDDEN);
    SDL_Window* fresh = nullptr;
    int got = samples;
    for (;;) {
        setGlAttributes(got);
        fresh = SDL_CreateWindow(ws->title.c_str(), x, y, w, h, keep | SDL_WINDOW_OPENGL);
        if (fresh || got == 0) break;
        got = got > 2 ? got / 2 : 0;
    }
    if (!fresh) {
        std::fprintf(stderr, "platform: could not recreate the window: %s\n", SDL_GetError());
        return ws->samples;
    }
    if (got != samples) std::fprintf(stderr, "platform: no %d-sample pixel format; using %d\n", samples, got);
    destroyRenderer(ws);
    SDL_Window* old = ws->window;
    ws->window = fresh;
    ws->samples = got;
    SDL_SetWindowData(fresh, "rt4", ws);
    SDL_DestroyWindow(old);
    if (keep & SDL_WINDOW_SHOWN) SDL_RaiseWindow(fresh);
    return got;
}

// The port's own menu, over the software renderer's picture.
void presentOverlay(WindowState* ws) {
    Overlay::Picture p;
    if (!Overlay::current(p)) return;
    SDL_SetRenderDrawBlendMode(ws->renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(ws->renderer, 0, 0, 0, (Uint8)(Overlay::DIM >> 24));
    SDL_RenderFillRect(ws->renderer, nullptr);
    SDL_SetRenderDrawColor(ws->renderer, 0, 0, 0, 255);
    int w = 0, h = 0;
    if (ws->overlay && (SDL_QueryTexture(ws->overlay, nullptr, nullptr, &w, &h) != 0 || w != p.width || h != p.height)) {
        SDL_DestroyTexture(ws->overlay);
        ws->overlay = nullptr;
    }
    if (!ws->overlay) {
        ws->overlay = SDL_CreateTexture(ws->renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, p.width, p.height);
        if (!ws->overlay) return;
        SDL_SetTextureBlendMode(ws->overlay, SDL_BLENDMODE_BLEND);
    }
    SDL_UpdateTexture(ws->overlay, nullptr, p.pixels.data(), p.width * 4);
    const SDL_Rect to = {p.x, p.y, p.width, p.height};
    SDL_RenderCopy(ws->renderer, ws->overlay, nullptr, &to);
}

// The canvas of a window, and where it is shown. False if that is where it is.
bool scaled(WindowState* ws, Scaling::Box& canvas, Scaling::Box& shown) {
    const bool fill = ws->gl && Scaling::fillsWindow();
    if (!fill && (!Scaling::enabled() || ws->gl)) return false;
    std::vector<jvm::Ref<jext::java_awt_Component> > kids = ws->owner->children();
    if (kids.empty()) return false;
    canvas = Scaling::Box{kids[0]->getX(), kids[0]->getY(), kids[0]->getWidth(), kids[0]->getHeight()};
    int width, height;
    {
        std::lock_guard<std::mutex> l(ws->lock);
        width = ws->width;
        height = ws->height;
    }
    if (canvas.width <= 0 || canvas.height <= 0 || canvas.x < 0 || canvas.y < 0 || canvas.x + canvas.width > width || canvas.y + canvas.height > height) return false;
    shown = fill ? Scaling::Box{0, 0, width, height} : Scaling::fit(width, height, canvas);
    return shown.width != canvas.width || shown.height != canvas.height || shown.x != canvas.x || shown.y != canvas.y;
}

// The mouse's place in a window, as the game sees it.
void unscale(WindowState* ws, int& x, int& y) {
    Scaling::Box canvas, shown;
    if (scaled(ws, canvas, shown)) Scaling::toCanvas(canvas, shown, x, y);
}

void presentPicture(WindowState* ws) {
    Scaling::Box canvas, shown;
    if (!scaled(ws, canvas, shown)) {
        SDL_RenderCopy(ws->renderer, ws->texture, nullptr, nullptr);
        return;
    }
    const SDL_Rect from = {canvas.x, canvas.y, canvas.width, canvas.height}, to = {shown.x, shown.y, shown.width, shown.height};
    const int times = Scaling::repeat(canvas, shown), w = canvas.width * times, h = canvas.height * times;
    if (!ws->repeated || ws->repeatedW != w || ws->repeatedH != h) {
        if (ws->repeated) SDL_DestroyTexture(ws->repeated);
        ws->repeated = SDL_CreateTexture(ws->renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_TARGET, w, h);
        ws->repeatedW = w;
        ws->repeatedH = h;
    }
    if (ws->repeated && SDL_SetRenderTarget(ws->renderer, ws->repeated) == 0) {
        SDL_SetTextureScaleMode(ws->texture, SDL_ScaleModeNearest);
        SDL_RenderCopy(ws->renderer, ws->texture, &from, nullptr);
        SDL_SetRenderTarget(ws->renderer, nullptr);
        SDL_SetTextureScaleMode(ws->repeated, SDL_ScaleModeLinear);
        SDL_RenderCopy(ws->renderer, ws->repeated, nullptr, &to);
    } else {  // a renderer that can't: bilinear alone
        SDL_SetTextureScaleMode(ws->texture, SDL_ScaleModeLinear);
        SDL_RenderCopy(ws->renderer, ws->texture, &from, &to);
    }
}

void presentWindow(WindowState* ws) {
    if (!ws->window || ws->gl) return;
    if (!ws->renderer) createRenderer(ws);
    if (!ws->renderer) return;
    {
        std::lock_guard<std::mutex> l(ws->lock);
        if (!ws->dirty) return;
        ws->dirty = false;
        if (!ws->texture || ws->texW != ws->width || ws->texH != ws->height) {
            if (ws->texture) SDL_DestroyTexture(ws->texture);
            ws->texture = SDL_CreateTexture(ws->renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, ws->width, ws->height);
            ws->texW = ws->width;
            ws->texH = ws->height;
        }
        if (ws->texture) SDL_UpdateTexture(ws->texture, nullptr, ws->pixels.data(), ws->width * 4);
    }
    SDL_RenderClear(ws->renderer);
    if (ws->texture) presentPicture(ws);
    presentOverlay(ws);
    std::string capture;
    {
        std::lock_guard<std::mutex> l(ws->captureLock);
        capture.swap(ws->capturePath);
    }
    if (!capture.empty()) {
        int w = 0, h = 0;
        SDL_GetRendererOutputSize(ws->renderer, &w, &h);
        std::vector<uint32_t> px((size_t)w * h);
        if (SDL_RenderReadPixels(ws->renderer, nullptr, SDL_PIXELFORMAT_RGB888, px.data(), w * 4) == 0) writePng(capture.c_str(), px.data(), w, h);
        std::printf("platform: screenshot %s (%dx%d)\n", capture.c_str(), w, h);
        std::fflush(stdout);
    }
    SDL_RenderPresent(ws->renderer);
}

WindowState* stateOf(Uint32 windowId) {
    SDL_Window* w = SDL_GetWindowFromID(windowId);
    return w ? static_cast<WindowState*>(SDL_GetWindowData(w, "rt4")) : nullptr;
}

// ---- input translation ---------------------------------------------------------------------

using jext::java_awt_event_InputEvent;
using jext::java_awt_event_KeyEvent;
using jext::java_awt_event_MouseEvent;

jint vkOf(SDL_Keycode k) {
    if (k >= SDLK_a && k <= SDLK_z) return java_awt_event_KeyEvent::VK_A + (k - SDLK_a);
    if (k >= SDLK_0 && k <= SDLK_9) return java_awt_event_KeyEvent::VK_0 + (k - SDLK_0);
    if (k >= SDLK_F1 && k <= SDLK_F12) return java_awt_event_KeyEvent::VK_F1 + (k - SDLK_F1);
    if (k >= SDLK_KP_1 && k <= SDLK_KP_9) return java_awt_event_KeyEvent::VK_NUMPAD0 + 1 + (k - SDLK_KP_1);
    switch (k) {
        case SDLK_KP_0: return java_awt_event_KeyEvent::VK_NUMPAD0;
        case SDLK_BACKSPACE: return java_awt_event_KeyEvent::VK_BACK_SPACE;
        case SDLK_TAB: return java_awt_event_KeyEvent::VK_TAB;
        case SDLK_RETURN: case SDLK_KP_ENTER: return java_awt_event_KeyEvent::VK_ENTER;
        case SDLK_LSHIFT: case SDLK_RSHIFT: return java_awt_event_KeyEvent::VK_SHIFT;
        case SDLK_LCTRL: case SDLK_RCTRL: return java_awt_event_KeyEvent::VK_CONTROL;
        case SDLK_LALT: case SDLK_RALT: return java_awt_event_KeyEvent::VK_ALT;
        case SDLK_LGUI: case SDLK_RGUI: return java_awt_event_KeyEvent::VK_WINDOWS;
        case SDLK_APPLICATION: return java_awt_event_KeyEvent::VK_CONTEXT_MENU;
        case SDLK_PAUSE: return java_awt_event_KeyEvent::VK_PAUSE;
        case SDLK_CAPSLOCK: return java_awt_event_KeyEvent::VK_CAPS_LOCK;
        case SDLK_ESCAPE: return java_awt_event_KeyEvent::VK_ESCAPE;
        case SDLK_SPACE: return java_awt_event_KeyEvent::VK_SPACE;
        case SDLK_PAGEUP: return java_awt_event_KeyEvent::VK_PAGE_UP;
        case SDLK_PAGEDOWN: return java_awt_event_KeyEvent::VK_PAGE_DOWN;
        case SDLK_END: return java_awt_event_KeyEvent::VK_END;
        case SDLK_HOME: return java_awt_event_KeyEvent::VK_HOME;
        case SDLK_LEFT: return java_awt_event_KeyEvent::VK_LEFT;
        case SDLK_UP: return java_awt_event_KeyEvent::VK_UP;
        case SDLK_RIGHT: return java_awt_event_KeyEvent::VK_RIGHT;
        case SDLK_DOWN: return java_awt_event_KeyEvent::VK_DOWN;
        case SDLK_COMMA: return java_awt_event_KeyEvent::VK_COMMA;
        case SDLK_MINUS: return java_awt_event_KeyEvent::VK_MINUS;
        case SDLK_PERIOD: return java_awt_event_KeyEvent::VK_PERIOD;
        case SDLK_SLASH: return java_awt_event_KeyEvent::VK_SLASH;
        case SDLK_SEMICOLON: return java_awt_event_KeyEvent::VK_SEMICOLON;
        case SDLK_EQUALS: return java_awt_event_KeyEvent::VK_EQUALS;
        case SDLK_LEFTBRACKET: return java_awt_event_KeyEvent::VK_OPEN_BRACKET;
        case SDLK_BACKSLASH: return java_awt_event_KeyEvent::VK_BACK_SLASH;
        case SDLK_RIGHTBRACKET: return java_awt_event_KeyEvent::VK_CLOSE_BRACKET;
        case SDLK_QUOTE: return java_awt_event_KeyEvent::VK_QUOTE;
        case SDLK_BACKQUOTE: return java_awt_event_KeyEvent::VK_BACK_QUOTE;
        case SDLK_HASH: return java_awt_event_KeyEvent::VK_NUMBER_SIGN;
        case SDLK_KP_MULTIPLY: return java_awt_event_KeyEvent::VK_MULTIPLY;
        case SDLK_KP_PLUS: return java_awt_event_KeyEvent::VK_ADD;
        case SDLK_KP_MINUS: return java_awt_event_KeyEvent::VK_SUBTRACT;
        case SDLK_KP_PERIOD: return java_awt_event_KeyEvent::VK_DECIMAL;
        case SDLK_KP_DIVIDE: return java_awt_event_KeyEvent::VK_DIVIDE;
        case SDLK_DELETE: return java_awt_event_KeyEvent::VK_DELETE;
        case SDLK_NUMLOCKCLEAR: return java_awt_event_KeyEvent::VK_NUM_LOCK;
        case SDLK_SCROLLLOCK: return java_awt_event_KeyEvent::VK_SCROLL_LOCK;
        case SDLK_PRINTSCREEN: return java_awt_event_KeyEvent::VK_PRINTSCREEN;
        case SDLK_INSERT: return java_awt_event_KeyEvent::VK_INSERT;
    }
    return java_awt_event_KeyEvent::VK_UNDEFINED;
}

// Keys for which AWT also sends KEY_TYPED (SDL sends no text input for them).
jchar controlCharOf(SDL_Keycode k) {
    switch (k) {
        case SDLK_BACKSPACE: return 8;
        case SDLK_TAB: return 9;
        case SDLK_RETURN: case SDLK_KP_ENTER: return 10;
        case SDLK_ESCAPE: return 27;
        case SDLK_DELETE: return 127;
    }
    return 0;
}

Uint32 g_buttons = 0;  // SDL button mask held

jint keyModsEx() {
    SDL_Keymod m = SDL_GetModState();
    jint ex = 0;
    if (m & KMOD_SHIFT) ex |= java_awt_event_InputEvent::SHIFT_DOWN_MASK;
    if (m & KMOD_CTRL) ex |= java_awt_event_InputEvent::CTRL_DOWN_MASK;
    if (m & KMOD_ALT) ex |= java_awt_event_InputEvent::ALT_DOWN_MASK;
    if (m & KMOD_GUI) ex |= java_awt_event_InputEvent::META_DOWN_MASK;
    return ex;
}

jint keyMods() {
    SDL_Keymod m = SDL_GetModState();
    jint o = 0;
    if (m & KMOD_SHIFT) o |= java_awt_event_InputEvent::SHIFT_MASK;
    if (m & KMOD_CTRL) o |= java_awt_event_InputEvent::CTRL_MASK;
    if (m & KMOD_ALT) o |= java_awt_event_InputEvent::ALT_MASK;
    if (m & KMOD_GUI) o |= java_awt_event_InputEvent::META_MASK;
    return o;
}

jint buttonsEx(Uint32 mask) {
    jint ex = 0;
    if (mask & SDL_BUTTON_LMASK) ex |= java_awt_event_InputEvent::BUTTON1_DOWN_MASK;
    if (mask & SDL_BUTTON_MMASK) ex |= java_awt_event_InputEvent::BUTTON2_DOWN_MASK;
    if (mask & SDL_BUTTON_RMASK) ex |= java_awt_event_InputEvent::BUTTON3_DOWN_MASK;
    return ex;
}

// Old-style getModifiers() of a mouse event: the button that changed (or the held ones for drags).
jint buttonMods(int sdlButton) {
    switch (sdlButton) {
        case SDL_BUTTON_LEFT: return java_awt_event_InputEvent::BUTTON1_MASK;
        case SDL_BUTTON_MIDDLE: return java_awt_event_InputEvent::BUTTON2_MASK;
        case SDL_BUTTON_RIGHT: return java_awt_event_InputEvent::BUTTON3_MASK;
    }
    return 0;
}

jint javaButton(int sdlButton) {
    switch (sdlButton) {
        case SDL_BUTTON_LEFT: return java_awt_event_MouseEvent::BUTTON1;
        case SDL_BUTTON_MIDDLE: return java_awt_event_MouseEvent::BUTTON2;
        case SDL_BUTTON_RIGHT: return java_awt_event_MouseEvent::BUTTON3;
    }
    return java_awt_event_MouseEvent::NOBUTTON;
}

// The component under (x, y) in window coordinates (the deepest child containing it), with x/y
// made relative to it. The client only ever has a canvas in its frame.
jext::java_awt_Component* hit(jext::java_awt_Window* w, int& x, int& y) {
    jext::java_awt_Component* c = w;
    for (;;) {
        jext::java_awt_Container* ct = dynamic_cast<jext::java_awt_Container*>(c);
        if (!ct) return c;
        jext::java_awt_Component* next = nullptr;
        std::vector<jvm::Ref<jext::java_awt_Component> > kids = ct->children();
        for (size_t i = 0; i < kids.size(); ++i) {
            jext::java_awt_Component* k = kids[i].get();
            if (k->isVisible() && x >= k->getX() && y >= k->getY() && x < k->getX() + k->getWidth() && y < k->getY() + k->getHeight()) {
                next = k;
                break;
            }
        }
        if (!next) return c;
        x -= next->getX();
        y -= next->getY();
        c = next;
    }
}

// The focus owner of a window: its first child (the canvas), or the window.
jext::java_awt_Component* focusOwner(jext::java_awt_Window* w) {
    std::vector<jvm::Ref<jext::java_awt_Component> > kids = w->children();
    return kids.empty() ? static_cast<jext::java_awt_Component*>(w) : kids[0].get();
}

// Held by reference, as AWT keeps an event's source alive: the client replaces its canvas (and
// drops the old one) while the pointer is over it or a button is down.
struct MouseTrack {
    jvm::Ref<jext::java_awt_Component> over;  // component the pointer is in (for enter/exit)
    jvm::Ref<jext::java_awt_Component> pressedOn;  // drag/release target while buttons are held
    int pressX = 0, pressY = 0;
    bool moved = false;
};
MouseTrack g_mouse;

void mouseMotion(WindowState* ws, int wx, int wy) {
    int x = wx, y = wy;
    jext::java_awt_Component* c = hit(ws->owner, x, y);
    if (c != g_mouse.over.get()) {
        if (g_mouse.over) {
            g_mouse.over->dispatchMouse(jvm::jnew<java_awt_event_MouseEvent>(java_awt_event_MouseEvent::MOUSE_EXITED, keyMods(), keyModsEx() | buttonsEx(g_buttons), -1, -1, 0, false));
        }
        g_mouse.over = c;
        c->dispatchMouse(jvm::jnew<java_awt_event_MouseEvent>(java_awt_event_MouseEvent::MOUSE_ENTERED, keyMods(), keyModsEx() | buttonsEx(g_buttons), x, y, 0, false));
    }
    if (g_buttons != 0 && g_mouse.pressedOn) {
        // drags go to the component the press started on, in its coordinates
        jext::java_awt_Component* t = g_mouse.pressedOn.get();
        int dx = wx, dy = wy;
        for (jext::java_awt_Component* p = t; p && p != ws->owner; p = p->getParent().get()) { dx -= p->getX(); dy -= p->getY(); }
        g_mouse.moved = true;
        jint mods = keyMods();
        if (g_buttons & SDL_BUTTON_LMASK) mods |= java_awt_event_InputEvent::BUTTON1_MASK;
        if (g_buttons & SDL_BUTTON_MMASK) mods |= java_awt_event_InputEvent::BUTTON2_MASK;
        if (g_buttons & SDL_BUTTON_RMASK) mods |= java_awt_event_InputEvent::BUTTON3_MASK;
        t->dispatchMouse(jvm::jnew<java_awt_event_MouseEvent>(java_awt_event_MouseEvent::MOUSE_DRAGGED, mods, keyModsEx() | buttonsEx(g_buttons), dx, dy, 0, false));
    } else {
        c->dispatchMouse(jvm::jnew<java_awt_event_MouseEvent>(java_awt_event_MouseEvent::MOUSE_MOVED, keyMods(), keyModsEx(), x, y, 0, false));
    }
}

void handleEvent(const SDL_Event& e) {
    Gamepad::handle(e);
    if (Overlay::capture(e)) return;
    switch (e.type) {
        case SDL_WINDOWEVENT: {
            WindowState* ws = stateOf(e.window.windowID);
            if (!ws) return;
            switch (e.window.event) {
                case SDL_WINDOWEVENT_CLOSE:
                    ws->owner->dispatchWindow(jvm::jnew<jext::java_awt_event_WindowEvent>(jext::java_awt_event_WindowEvent::WINDOW_CLOSING));
                    break;
                case SDL_WINDOWEVENT_SIZE_CHANGED: {
                    int w = e.window.data1, h = e.window.data2;
                    {
                        std::lock_guard<std::mutex> l(ws->lock);
                        ws->width = w;
                        ws->height = h;
                        ws->pixels.assign((size_t)w * h, 0);
                        ws->dirty = true;
                    }
                    ws->owner->resized(w, h);
                    break;
                }
                case SDL_WINDOWEVENT_EXPOSED: {
                    {
                        std::lock_guard<std::mutex> l(ws->lock);
                        ws->dirty = true;
                    }
                    std::vector<jvm::Ref<jext::java_awt_Component> > kids = ws->owner->children();
                    for (size_t i = 0; i < kids.size(); ++i) kids[i]->paint(kids[i]->getGraphics());
                    break;
                }
                case SDL_WINDOWEVENT_FOCUS_GAINED:
                    focusOwner(ws->owner)->dispatchFocus(jvm::jnew<jext::java_awt_event_FocusEvent>(jext::java_awt_event_FocusEvent::FOCUS_GAINED));
                    break;
                case SDL_WINDOWEVENT_FOCUS_LOST:
                    focusOwner(ws->owner)->dispatchFocus(jvm::jnew<jext::java_awt_event_FocusEvent>(jext::java_awt_event_FocusEvent::FOCUS_LOST));
                    break;
                case SDL_WINDOWEVENT_LEAVE:
                    if (g_mouse.over) {
                        g_mouse.over->dispatchMouse(jvm::jnew<java_awt_event_MouseEvent>(java_awt_event_MouseEvent::MOUSE_EXITED, keyMods(), keyModsEx(), -1, -1, 0, false));
                        g_mouse.over = nullptr;
                    }
                    break;
            }
            break;
        }
        case SDL_KEYDOWN:
        case SDL_KEYUP: {
            WindowState* ws = stateOf(e.key.windowID);
            if (!ws) return;
            jext::java_awt_Component* c = focusOwner(ws->owner);
            jint vk = vkOf(e.key.keysym.sym);
            jchar cc = controlCharOf(e.key.keysym.sym);
            jint id = e.type == SDL_KEYDOWN ? java_awt_event_KeyEvent::KEY_PRESSED : java_awt_event_KeyEvent::KEY_RELEASED;
            jchar ch = cc != 0 ? cc : java_awt_event_KeyEvent::CHAR_UNDEFINED;
            if (vk != java_awt_event_KeyEvent::VK_UNDEFINED)
                c->dispatchKey(jvm::jnew<java_awt_event_KeyEvent>(id, keyMods(), keyModsEx(), vk, ch));
            if (e.type == SDL_KEYDOWN && cc != 0)
                c->dispatchKey(jvm::jnew<java_awt_event_KeyEvent>(java_awt_event_KeyEvent::KEY_TYPED, keyMods(), keyModsEx(), java_awt_event_KeyEvent::VK_UNDEFINED, cc));
            break;
        }
        case SDL_TEXTINPUT: {
            WindowState* ws = stateOf(e.text.windowID);
            if (!ws) return;
            jext::java_awt_Component* c = focusOwner(ws->owner);
            // UTF-8 -> UTF-16 code units, one KEY_TYPED each
            const unsigned char* s = reinterpret_cast<const unsigned char*>(e.text.text);
            while (*s) {
                uint32_t cp;
                int n;
                if (*s < 0x80) { cp = *s; n = 1; }
                else if ((*s & 0xE0) == 0xC0) { cp = *s & 0x1F; n = 2; }
                else if ((*s & 0xF0) == 0xE0) { cp = *s & 0x0F; n = 3; }
                else { cp = *s & 0x07; n = 4; }
                for (int i = 1; i < n; ++i) {
                    if ((s[i] & 0xC0) != 0x80) { n = i; break; }
                    cp = (cp << 6) | (s[i] & 0x3F);
                }
                s += n;
                if (cp >= 0x10000) {
                    cp -= 0x10000;
                    c->dispatchKey(jvm::jnew<java_awt_event_KeyEvent>(java_awt_event_KeyEvent::KEY_TYPED, keyMods(), keyModsEx(), 0, (jchar)(0xD800 + (cp >> 10))));
                    cp = 0xDC00 + (cp & 0x3FF);
                }
                c->dispatchKey(jvm::jnew<java_awt_event_KeyEvent>(java_awt_event_KeyEvent::KEY_TYPED, keyMods(), keyModsEx(), 0, (jchar)cp));
            }
            break;
        }
        case SDL_MOUSEMOTION: {
            WindowState* ws = stateOf(e.motion.windowID);
            if (!ws) return;
            g_buttons = e.motion.state;
            int x = e.motion.x, y = e.motion.y;
            unscale(ws, x, y);
            mouseMotion(ws, x, y);
            break;
        }
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEBUTTONUP: {
            WindowState* ws = stateOf(e.button.windowID);
            if (!ws) return;
            int x = e.button.x, y = e.button.y;
            unscale(ws, x, y);
            bool down = e.type == SDL_MOUSEBUTTONDOWN;
            Uint32 bit = SDL_BUTTON(e.button.button);
            jvm::Ref<jext::java_awt_Component> c;
            if (down) {
                c = hit(ws->owner, x, y);
                if (g_buttons == 0) {
                    g_mouse.pressedOn = c;
                    g_mouse.pressX = x;
                    g_mouse.pressY = y;
                    g_mouse.moved = false;
                }
                g_buttons |= bit;
            } else {
                c = g_mouse.pressedOn ? g_mouse.pressedOn : jvm::Ref<jext::java_awt_Component>(hit(ws->owner, x, y));
                for (jext::java_awt_Component* p = c.get(); p && p != ws->owner; p = p->getParent().get()) { x -= p->getX(); y -= p->getY(); }
                g_buttons &= ~bit;
            }
            // AWT: modifiersEx holds the buttons down *after* the event, getModifiers the button that changed
            jint mods = keyMods() | buttonMods(e.button.button);
            jint ex = keyModsEx() | buttonsEx(g_buttons);
            jint jb = javaButton(e.button.button);
            // Windows: the popup trigger is the right button's release
            bool popup = !down && e.button.button == SDL_BUTTON_RIGHT;
            c->dispatchMouse(jvm::jnew<java_awt_event_MouseEvent>(down ? java_awt_event_MouseEvent::MOUSE_PRESSED : java_awt_event_MouseEvent::MOUSE_RELEASED, mods, ex, x, y, jb, popup));
            if (!down) {
                if (!g_mouse.moved || (x == g_mouse.pressX && y == g_mouse.pressY))
                    c->dispatchMouse(jvm::jnew<java_awt_event_MouseEvent>(java_awt_event_MouseEvent::MOUSE_CLICKED, mods, ex, x, y, jb, false));
                if (g_buttons == 0) g_mouse.pressedOn = nullptr;
            }
            break;
        }
        case SDL_MOUSEWHEEL: {
            WindowState* ws = stateOf(e.wheel.windowID);
            if (!ws) return;
            int x, y;
            SDL_GetMouseState(&x, &y);
            unscale(ws, x, y);
            jext::java_awt_Component* c = hit(ws->owner, x, y);
            int rot = e.wheel.y;
            if (e.wheel.direction == SDL_MOUSEWHEEL_FLIPPED) rot = -rot;
            if (rot != 0)
                c->dispatchMouse(jvm::jnew<jext::java_awt_event_MouseWheelEvent>(keyMods(), keyModsEx() | buttonsEx(g_buttons), x, y, -rot));
            break;
        }
    }
}


// ---- test hooks: -Drt4.screenshot=<file.png> -Drt4.screenshotAfter=<ms> -Drt4.exitAfter=<ms> ----

void put32(std::vector<uint8_t>& v, uint32_t x) {
    v.push_back((uint8_t)(x >> 24)); v.push_back((uint8_t)(x >> 16)); v.push_back((uint8_t)(x >> 8)); v.push_back((uint8_t)x);
}

void pngChunk(std::FILE* f, const char* type, const std::vector<uint8_t>& data) {
    std::vector<uint8_t> c;
    put32(c, (uint32_t)data.size());
    c.insert(c.end(), type, type + 4);
    c.insert(c.end(), data.begin(), data.end());
    uint32_t crc = (uint32_t)crc32(0, c.data() + 4, (uInt)(c.size() - 4));
    put32(c, crc);
    std::fwrite(c.data(), 1, c.size(), f);
}

// An RGB PNG with stored (uncompressed) deflate blocks: no deflater needed.
bool writePng(const char* path, const uint32_t* px, int w, int h) {
    std::FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    static const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
    std::fwrite(sig, 1, 8, f);
    std::vector<uint8_t> ihdr;
    put32(ihdr, (uint32_t)w); put32(ihdr, (uint32_t)h);
    ihdr.push_back(8); ihdr.push_back(2); ihdr.push_back(0); ihdr.push_back(0); ihdr.push_back(0);
    pngChunk(f, "IHDR", ihdr);
    std::vector<uint8_t> raw;
    raw.reserve((size_t)h * (w * 3 + 1));
    for (int y = 0; y < h; ++y) {
        raw.push_back(0);
        for (int x = 0; x < w; ++x) {
            uint32_t p = px[(size_t)y * w + x];
            raw.push_back((uint8_t)(p >> 16)); raw.push_back((uint8_t)(p >> 8)); raw.push_back((uint8_t)p);
        }
    }
    std::vector<uint8_t> z;
    z.push_back(0x78); z.push_back(0x01);
    for (size_t off = 0; off < raw.size() || off == 0;) {
        size_t n = std::min<size_t>(65535, raw.size() - off);
        bool last = off + n >= raw.size();
        z.push_back(last ? 1 : 0);
        z.push_back((uint8_t)n); z.push_back((uint8_t)(n >> 8));
        z.push_back((uint8_t)~n); z.push_back((uint8_t)(~n >> 8));
        z.insert(z.end(), raw.begin() + off, raw.begin() + off + n);
        off += n;
        if (last) break;
    }
    put32(z, (uint32_t)adler32(1, raw.data(), (uInt)raw.size()));
    pngChunk(f, "IDAT", z);
    pngChunk(f, "IEND", std::vector<uint8_t>());
    std::fclose(f);
    return true;
}

// The window the test hooks use: the full-screen one if there is one, else the first. Call with
// g_windowsLock held.
WindowState* testWindow() {
    if (g_fullScreen && g_fullScreen->window) return g_fullScreen;
    return g_windows.empty() ? nullptr : g_windows[0];
}

// -Drt4.click=x,y@ms[;x,y@ms...]: left clicks at window coordinates, ms after the event loop starts.
struct TestClick { int x, y; Uint32 at; bool done; };

void testClicks(Uint32 elapsed) {
    static bool parsed = false;
    static std::vector<TestClick> clicks;
    if (!parsed) {
        parsed = true;
        std::string spec;
        if (jvm::getProperty("rt4.click", spec)) {
            size_t pos = 0;
            while (pos < spec.size()) {
                size_t end = spec.find(';', pos);
                if (end == std::string::npos) end = spec.size();
                TestClick c = {0, 0, 0, false};
                if (std::sscanf(spec.substr(pos, end - pos).c_str(), "%d,%d@%u", &c.x, &c.y, &c.at) == 3) clicks.push_back(c);
                pos = end + 1;
            }
        }
    }
    for (size_t i = 0; i < clicks.size(); ++i) {
        TestClick& c = clicks[i];
        if (c.done || elapsed < c.at) continue;
        c.done = true;
        Uint32 id = 0;
        {
            std::lock_guard<std::mutex> l(g_windowsLock);
            WindowState* ws = testWindow();
            if (ws && ws->window) id = SDL_GetWindowID(ws->window);
        }
        if (!id) continue;
        SDL_Event e;
        std::memset(&e, 0, sizeof(e));
        e.type = SDL_MOUSEMOTION;
        e.motion.windowID = id;
        e.motion.x = c.x;
        e.motion.y = c.y;
        handleEvent(e);
        for (int down = 1; down >= 0; --down) {
            std::memset(&e, 0, sizeof(e));
            e.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
            e.button.windowID = id;
            e.button.button = SDL_BUTTON_LEFT;
            e.button.state = down ? SDL_PRESSED : SDL_RELEASED;
            e.button.clicks = 1;
            e.button.x = c.x;
            e.button.y = c.y;
            handleEvent(e);
        }
        std::printf("platform: click %d,%d\n", c.x, c.y);
        std::fflush(stdout);
    }
}

// Writes the test window's pixels to a PNG (from the next swapBuffers when GL owns them).
void testScreenshot(const std::string& path) {
    std::lock_guard<std::mutex> l(g_windowsLock);
    WindowState* ws = testWindow();
    if (!ws) return;
    // written as the window is next shown, by either renderer
    {
        std::lock_guard<std::mutex> cl(ws->captureLock);
        ws->capturePath = path;
    }
    std::lock_guard<std::mutex> wl(ws->lock);
    ws->dirty = true;
}

// -Drt4.control=<file>: plays the commands appended to a file while the client runs, one a line, in
// order. Each is given time to reach the game (a click needs the mouse there a cycle before).
//   move x y | click x y [right] | drag x1 y1 x2 y2 | key <SDL key name> [ms] | text <words>
//   pad <button> [ms] | hold <button> | release <button> | stick left|right <x> <y> <ms> (-1 to 1, up positive)
//   wait <ms> | shot <file.png> | quit
struct TestStep { Uint32 delay; std::function<void(Uint32 window)> run; };

void queueCommand(const std::string& line, std::deque<TestStep>& steps) {
    std::string::size_type space = line.find(' ');
    std::string name = line.substr(0, space), rest = space == std::string::npos ? std::string() : line.substr(space + 1);
    static Uint32 buttons = 0;  // held by the commands
    auto motion = [&steps](int x, int y) {
        steps.push_back(TestStep{0, [x, y](Uint32 id) {
            SDL_Event e;
            std::memset(&e, 0, sizeof(e));
            e.type = SDL_MOUSEMOTION;
            e.motion.windowID = id;
            e.motion.state = buttons;
            e.motion.x = x;
            e.motion.y = y;
            handleEvent(e);
        }});
    };
    auto button = [&steps](int x, int y, Uint8 which, bool down) {
        steps.push_back(TestStep{100, [x, y, which, down](Uint32 id) {
            SDL_Event e;
            std::memset(&e, 0, sizeof(e));
            e.type = down ? SDL_MOUSEBUTTONDOWN : SDL_MOUSEBUTTONUP;
            e.button.windowID = id;
            e.button.button = which;
            e.button.state = down ? SDL_PRESSED : SDL_RELEASED;
            e.button.clicks = 1;
            e.button.x = x;
            e.button.y = y;
            buttons = down ? buttons | SDL_BUTTON(which) : buttons & ~(Uint32)SDL_BUTTON(which);
            handleEvent(e);
        }});
    };
    auto key = [&steps](SDL_Keycode code, bool down, Uint32 delay) {
        steps.push_back(TestStep{delay, [code, down](Uint32 id) {
            SDL_Event e;
            std::memset(&e, 0, sizeof(e));
            e.type = down ? SDL_KEYDOWN : SDL_KEYUP;
            e.key.windowID = id;
            e.key.keysym.sym = code;
            handleEvent(e);
        }});
    };
    int x = 0, y = 0, x2 = 0, y2 = 0;
    if (name == "move" && std::sscanf(rest.c_str(), "%d %d", &x, &y) == 2) {
        motion(x, y);
    } else if (name == "click" && std::sscanf(rest.c_str(), "%d %d", &x, &y) == 2) {
        Uint8 which = rest.find("right") != std::string::npos ? SDL_BUTTON_RIGHT : SDL_BUTTON_LEFT;
        motion(x, y);
        button(x, y, which, true);
        button(x, y, which, false);
    } else if (name == "drag" && std::sscanf(rest.c_str(), "%d %d %d %d", &x, &y, &x2, &y2) == 4) {
        motion(x, y);
        button(x, y, SDL_BUTTON_LEFT, true);
        steps.push_back(TestStep{200, [](Uint32) {}});
        for (int i = 1; i <= 10; ++i) {
            motion(x + (x2 - x) * i / 10, y + (y2 - y) * i / 10);
            steps.push_back(TestStep{40, [](Uint32) {}});
        }
        button(x2, y2, SDL_BUTTON_LEFT, false);
    } else if (name == "key") {
        int ms = 60;
        std::string::size_type last = rest.rfind(' ');
        if (last != std::string::npos && std::sscanf(rest.c_str() + last, "%d", &ms) == 1) rest.resize(last);
        SDL_Keycode code = SDL_GetKeyFromName(rest.c_str());
        if (code == SDLK_UNKNOWN) std::printf("platform: unknown key %s\n", rest.c_str());
        key(code, true, 20);
        key(code, false, (Uint32)ms);
    } else if (name == "text") {
        for (char c : rest) {
            steps.push_back(TestStep{40, [c](Uint32 id) {
                SDL_Event e;
                std::memset(&e, 0, sizeof(e));
                e.type = SDL_TEXTINPUT;
                e.text.windowID = id;
                e.text.text[0] = c;
                handleEvent(e);
            }});
        }
    } else if (name == "pad") {
        int ms = 80;
        const std::string::size_type last = rest.rfind(' ');
        if (last != std::string::npos && std::sscanf(rest.c_str() + last, "%d", &ms) == 1) rest.resize(last);
        steps.push_back(TestStep{20, [rest](Uint32) {
            if (!Gamepad::press(rest, true)) std::printf("platform: unknown button %s\n", rest.c_str());
        }});
        steps.push_back(TestStep{(Uint32)ms, [rest](Uint32) { Gamepad::press(rest, false); }});
    } else if (name == "hold" || name == "release") {
        const bool down = name == "hold";
        steps.push_back(TestStep{20, [rest, down](Uint32) {
            if (!Gamepad::press(rest, down)) std::printf("platform: unknown button %s\n", rest.c_str());
        }});
    } else if (name == "stick") {
        char side[8] = "";
        float sx = 0, sy = 0;
        int ms = 0;
        if (std::sscanf(rest.c_str(), "%7s %f %f %d", side, &sx, &sy, &ms) != 4) std::printf("platform: bad command: %s\n", line.c_str());
        const std::string stick = side;
        steps.push_back(TestStep{20, [stick, sx, sy](Uint32) { Gamepad::move(stick, sx, sy); }});
        steps.push_back(TestStep{(Uint32)ms, [stick](Uint32) { Gamepad::move(stick, 0, 0); }});
    } else if (name == "wait") {
        steps.push_back(TestStep{(Uint32)std::atoi(rest.c_str()), [](Uint32) {}});
    } else if (name == "shot") {
        steps.push_back(TestStep{60, [rest](Uint32) { testScreenshot(rest); }});
    } else if (name == "quit") {
        steps.push_back(TestStep{0, [](Uint32) { platform::exit(0); }});
    } else {
        std::printf("platform: bad command: %s\n", line.c_str());
        std::fflush(stdout);
    }
}

void testControl(Uint32 elapsed) {
    static std::string file;
    static bool enabled = jvm::getProperty("rt4.control", file);
    if (!enabled) return;
    static long offset = 0;
    static Uint32 last = 0;  // when the previous step ran
    static std::deque<TestStep> steps;
    if (std::FILE* f = std::fopen(file.c_str(), "rb")) {
        std::string text;
        char buf[1024];
        size_t n;
        std::fseek(f, offset, SEEK_SET);
        while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) text.append(buf, n);
        std::fclose(f);
        // whole lines only: the writer may be in the middle of the last one
        for (std::string::size_type end; (end = text.find('\n')) != std::string::npos; text.erase(0, end + 1)) {
            offset += (long)end + 1;
            std::string line = text.substr(0, end);
            if (!line.empty() && line[line.size() - 1] == '\r') line.resize(line.size() - 1);
            if (steps.empty()) last = elapsed;
            if (!line.empty()) queueCommand(line, steps);
        }
    }
    while (!steps.empty() && elapsed - last >= steps.front().delay) {
        Uint32 id = 0;
        {
            std::lock_guard<std::mutex> l(g_windowsLock);
            WindowState* ws = testWindow();
            if (ws && ws->window) id = SDL_GetWindowID(ws->window);
        }
        if (!id) return;
        TestStep step = steps.front();
        steps.pop_front();
        last = elapsed;
        step.run(id);
    }
}

void testHooks(Uint32 elapsed) {
    testClicks(elapsed);
    testControl(elapsed);
    static bool shot = false;
    std::string path, after, exitAfter;
    if (!shot && jvm::getProperty("rt4.screenshot", path)) {
        Uint32 at = jvm::getProperty("rt4.screenshotAfter", after) ? (Uint32)std::atoi(after.c_str()) : 5000;
        if (elapsed >= at) {
            shot = true;
            testScreenshot(path);
        }
    }
    if (jvm::getProperty("rt4.exitAfter", exitAfter) && elapsed >= (Uint32)std::atoi(exitAfter.c_str())) platform::exit(0);
}

void runPosted() {
    for (;;) {
        std::function<void()> fn;
        {
            std::lock_guard<std::mutex> l(g_postLock);
            if (g_posted.empty()) return;
            fn = g_posted.front();
            g_posted.pop_front();
        }
        fn();
    }
}

} // namespace

bool init() {
    g_platformThread = std::this_thread::get_id();
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_WINDOWS_DISABLE_THREAD_NAMING, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        std::fprintf(stderr, "platform: SDL_Init failed: %s\n", SDL_GetError());
        return false;
    }
    Gamepad::init();
    g_wakeEvent = SDL_RegisterEvents(1);
    SDL_StartTextInput();
    return true;
}

bool onPlatformThread() { return std::this_thread::get_id() == g_platformThread; }

void post(const std::function<void()>& fn) {
    if (onPlatformThread()) { fn(); return; }
    {
        std::lock_guard<std::mutex> l(g_postLock);
        g_posted.push_back(fn);
    }
    g_wakePending.store(false);
    wake();
}

namespace { std::atomic<int> g_exitCode(-1); }

int runEventLoop() {
    Uint32 start = SDL_GetTicks();
    while (g_exitCode.load() < 0) {
        testHooks(SDL_GetTicks() - start);
        SDL_Event e;
        if (SDL_WaitEventTimeout(&e, 16)) {
            do {
                if (e.type == g_wakeEvent) g_wakePending.store(false);
                else if (e.type == SDL_QUIT) { /* windows close individually through WINDOW_CLOSING */ }
                else handleEvent(e);
            } while (SDL_PollEvent(&e));
        }
        runPosted();
        std::vector<WindowState*> ws;
        {
            std::lock_guard<std::mutex> l(g_windowsLock);
            ws = g_windows;
        }
        for (size_t i = 0; i < ws.size(); ++i) presentWindow(ws[i]);
    }
    return g_exitCode.load();
}

void exit(int code) {
    jvm::runBeforeQuickExit();
    std::fflush(stdout);
    std::fflush(stderr);
    startAgainIfAsked();
    std::_Exit(code);
}

jint displayRefreshRate() {
    SDL_DisplayMode m;
    if (SDL_GetCurrentDisplayMode(0, &m) == 0 && m.refresh_rate > 0) return m.refresh_rate;
    return 0;
}

void displayArea(int& width, int& height) {
    SDL_Rect r;
    const bool ok = SDL_GetDisplayUsableBounds(0, &r) == 0;
    width = ok ? r.w : 0;
    height = ok ? r.h : 0;
}

void overlayChanged() {
    {
        std::lock_guard<std::mutex> l(g_windowsLock);
        for (WindowState* ws : g_windows) {
            std::lock_guard<std::mutex> wl(ws->lock);
            ws->dirty = true;
        }
    }
    wake();
}

// ---- audio lines ---------------------------------------------------------------------------

namespace {
struct AudioLine {
    SDL_AudioDeviceID dev;
    int capacityBytes;
};
std::once_flag g_audioInit;
bool g_audioOk = false;
}

intptr_t audioOpen(int sampleRate, int channels, int bufferFrames) {
    std::call_once(g_audioInit, []() { g_audioOk = SDL_InitSubSystem(SDL_INIT_AUDIO) == 0; });
    if (!g_audioOk) return 0;
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = sampleRate;
    want.format = AUDIO_S16LSB;
    want.channels = (Uint8)channels;
    want.samples = 512;
    want.callback = nullptr;  // queued audio
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (dev == 0) return 0;
    SDL_PauseAudioDevice(dev, 0);
    AudioLine* line = new AudioLine();
    line->dev = dev;
    line->capacityBytes = bufferFrames * channels * 2;
    return reinterpret_cast<intptr_t>(line);
}

void audioWrite(intptr_t h, const void* pcm, int bytes) {
    AudioLine* line = reinterpret_cast<AudioLine*>(h);
    if (!line) return;
    // SourceDataLine.write blocks until the data fits in the line's buffer
    while ((int)SDL_GetQueuedAudioSize(line->dev) + bytes > line->capacityBytes && line->capacityBytes >= bytes)
        SDL_Delay(1);
    SDL_QueueAudio(line->dev, pcm, (Uint32)bytes);
}

int audioQueuedBytes(intptr_t h) {
    AudioLine* line = reinterpret_cast<AudioLine*>(h);
    if (!line) return 0;
    int q = (int)SDL_GetQueuedAudioSize(line->dev);
    return q > line->capacityBytes ? line->capacityBytes : q;
}

void audioFlush(intptr_t h) {
    AudioLine* line = reinterpret_cast<AudioLine*>(h);
    if (line) SDL_ClearQueuedAudio(line->dev);
}

void audioClose(intptr_t h) {
    AudioLine* line = reinterpret_cast<AudioLine*>(h);
    if (!line) return;
    SDL_CloseAudioDevice(line->dev);
    delete line;
}

bool getProperty(const std::string& key, std::string& out) { return jvm::getProperty(key, out); }
void setProperty(const std::string& key, const std::string& value) { jvm::setProperty(key, value); }
bool getEnv(const std::string& key, std::string& out) { return jvm::getEnv(key, out); }

// ---- full screen (java.awt.GraphicsDevice) --------------------------------------------------

namespace {

DisplayModeInfo toInfo(const SDL_DisplayMode& m) {
    return DisplayModeInfo{m.w, m.h, (int)SDL_BYTESPERPIXEL(m.format) * 8, m.refresh_rate};
}

// After a full-screen change: the window's size, as AWT reports it to the client
void syncSize(WindowState* ws) {
    int w = 0, h = 0;
    SDL_GetWindowSize(ws->window, &w, &h);
    if (w <= 0) return;
    {
        std::lock_guard<std::mutex> l(ws->lock);
        if (ws->width != w || ws->height != h || ws->pixels.empty()) {
            ws->width = w;
            ws->height = h;
            ws->pixels.assign((size_t)w * h, 0);
            ws->dirty = true;
        }
    }
    if (ws->owner) ws->owner->resized(w, h);
}
} // namespace

bool hasDisplay() {
    bool ok = false;
    callOnPlatform([&ok]() { ok = SDL_GetNumVideoDisplays() > 0; });
    return ok;
}

std::vector<DisplayModeInfo> displayModes() {
    std::vector<DisplayModeInfo> modes;
    callOnPlatform([&modes]() {
        int n = SDL_GetNumDisplayModes(0);
        for (int i = 0; i < n; i++) {
            SDL_DisplayMode m;
            if (SDL_GetDisplayMode(0, i, &m) == 0) modes.push_back(toInfo(m));
        }
    });
    return modes;
}

bool currentDisplayMode(DisplayModeInfo& out) {
    bool ok = false;
    callOnPlatform([&ok, &out]() {
        SDL_DisplayMode m;
        if (SDL_GetCurrentDisplayMode(0, &m) == 0) {
            out = toInfo(m);
            ok = true;
        }
    });
    return ok;
}

void setFullScreenWindow(jext::java_awt_Window* window) {
    WindowState* ws = window ? window->state() : nullptr;
    callOnPlatform([ws]() {
        if (g_fullScreen && g_fullScreen != ws && g_fullScreen->window) {
            SDL_SetWindowFullscreen(g_fullScreen->window, 0);
            syncSize(g_fullScreen);
        }
        g_fullScreen = ws;
        if (!ws) return;
        ensureWindow(ws);
        if (!ws->window) return;
        SDL_SetWindowFullscreen(ws->window, SDL_WINDOW_FULLSCREEN);
        SDL_ShowWindow(ws->window);
        SDL_RaiseWindow(ws->window);
        syncSize(ws);
    });
}

void setDisplayMode(const DisplayModeInfo& mode) {
    const char* error = nullptr;  // (thrown here: the platform thread must not throw)
    callOnPlatform([mode, &error]() {
        WindowState* ws = g_fullScreen;
        if (!ws || !ws->window) {
            error = "no full-screen window";
            return;
        }
        SDL_DisplayMode want{};
        want.w = mode.width;
        want.h = mode.height;
        want.refresh_rate = mode.refreshRate;
        SDL_DisplayMode got;
        if (!SDL_GetClosestDisplayMode(0, &want, &got)) {
            error = "Invalid display mode";
            return;
        }
        SDL_SetWindowDisplayMode(ws->window, &got);
        // (a window already full screen takes the new mode when it goes full screen again)
        SDL_SetWindowFullscreen(ws->window, 0);
        SDL_SetWindowFullscreen(ws->window, SDL_WINDOW_FULLSCREEN);
        syncSize(ws);
    });
    if (error) throw jvm::IllegalArgumentException(error);
}

void mouseMoveGlobal(int x, int y) {
    post([x, y]() { SDL_WarpMouseGlobal(x, y); });
}

} // namespace platform

// ---- jext implementations ----------------------------------------------------------------------

namespace jext {

// C++11: out-of-line definitions of the constants (they are ODR-used when passed by reference)
constexpr jint java_awt_Font::PLAIN;
constexpr jint java_awt_Font::BOLD;
constexpr jint java_awt_Font::ITALIC;
constexpr jint java_awt_event_FocusEvent::FOCUS_GAINED;
constexpr jint java_awt_event_FocusEvent::FOCUS_LOST;
constexpr jint java_awt_event_WindowEvent::WINDOW_CLOSING;
constexpr jint java_awt_event_InputEvent::SHIFT_MASK;
constexpr jint java_awt_event_InputEvent::CTRL_MASK;
constexpr jint java_awt_event_InputEvent::META_MASK;
constexpr jint java_awt_event_InputEvent::ALT_MASK;
constexpr jint java_awt_event_InputEvent::BUTTON1_MASK;
constexpr jint java_awt_event_InputEvent::BUTTON2_MASK;
constexpr jint java_awt_event_InputEvent::BUTTON3_MASK;
constexpr jint java_awt_event_InputEvent::SHIFT_DOWN_MASK;
constexpr jint java_awt_event_InputEvent::CTRL_DOWN_MASK;
constexpr jint java_awt_event_InputEvent::META_DOWN_MASK;
constexpr jint java_awt_event_InputEvent::ALT_DOWN_MASK;
constexpr jint java_awt_event_InputEvent::BUTTON1_DOWN_MASK;
constexpr jint java_awt_event_InputEvent::BUTTON2_DOWN_MASK;
constexpr jint java_awt_event_InputEvent::BUTTON3_DOWN_MASK;
constexpr jint java_awt_event_KeyEvent::KEY_TYPED;
constexpr jint java_awt_event_KeyEvent::KEY_PRESSED;
constexpr jint java_awt_event_KeyEvent::KEY_RELEASED;
constexpr jchar java_awt_event_KeyEvent::CHAR_UNDEFINED;
constexpr jint java_awt_event_KeyEvent::VK_UNDEFINED;
constexpr jint java_awt_event_KeyEvent::VK_BACK_SPACE;
constexpr jint java_awt_event_KeyEvent::VK_TAB;
constexpr jint java_awt_event_KeyEvent::VK_ENTER;
constexpr jint java_awt_event_KeyEvent::VK_SHIFT;
constexpr jint java_awt_event_KeyEvent::VK_CONTROL;
constexpr jint java_awt_event_KeyEvent::VK_ALT;
constexpr jint java_awt_event_KeyEvent::VK_PAUSE;
constexpr jint java_awt_event_KeyEvent::VK_CAPS_LOCK;
constexpr jint java_awt_event_KeyEvent::VK_ESCAPE;
constexpr jint java_awt_event_KeyEvent::VK_SPACE;
constexpr jint java_awt_event_KeyEvent::VK_PAGE_UP;
constexpr jint java_awt_event_KeyEvent::VK_PAGE_DOWN;
constexpr jint java_awt_event_KeyEvent::VK_END;
constexpr jint java_awt_event_KeyEvent::VK_HOME;
constexpr jint java_awt_event_KeyEvent::VK_LEFT;
constexpr jint java_awt_event_KeyEvent::VK_UP;
constexpr jint java_awt_event_KeyEvent::VK_RIGHT;
constexpr jint java_awt_event_KeyEvent::VK_DOWN;
constexpr jint java_awt_event_KeyEvent::VK_COMMA;
constexpr jint java_awt_event_KeyEvent::VK_MINUS;
constexpr jint java_awt_event_KeyEvent::VK_PERIOD;
constexpr jint java_awt_event_KeyEvent::VK_SLASH;
constexpr jint java_awt_event_KeyEvent::VK_0;
constexpr jint java_awt_event_KeyEvent::VK_SEMICOLON;
constexpr jint java_awt_event_KeyEvent::VK_EQUALS;
constexpr jint java_awt_event_KeyEvent::VK_A;
constexpr jint java_awt_event_KeyEvent::VK_OPEN_BRACKET;
constexpr jint java_awt_event_KeyEvent::VK_BACK_SLASH;
constexpr jint java_awt_event_KeyEvent::VK_CLOSE_BRACKET;
constexpr jint java_awt_event_KeyEvent::VK_NUMPAD0;
constexpr jint java_awt_event_KeyEvent::VK_MULTIPLY;
constexpr jint java_awt_event_KeyEvent::VK_ADD;
constexpr jint java_awt_event_KeyEvent::VK_SEPARATOR;
constexpr jint java_awt_event_KeyEvent::VK_SUBTRACT;
constexpr jint java_awt_event_KeyEvent::VK_DECIMAL;
constexpr jint java_awt_event_KeyEvent::VK_DIVIDE;
constexpr jint java_awt_event_KeyEvent::VK_F1;
constexpr jint java_awt_event_KeyEvent::VK_DELETE;
constexpr jint java_awt_event_KeyEvent::VK_NUM_LOCK;
constexpr jint java_awt_event_KeyEvent::VK_SCROLL_LOCK;
constexpr jint java_awt_event_KeyEvent::VK_PRINTSCREEN;
constexpr jint java_awt_event_KeyEvent::VK_INSERT;
constexpr jint java_awt_event_KeyEvent::VK_META;
constexpr jint java_awt_event_KeyEvent::VK_BACK_QUOTE;
constexpr jint java_awt_event_KeyEvent::VK_QUOTE;
constexpr jint java_awt_event_KeyEvent::VK_NUMBER_SIGN;
constexpr jint java_awt_event_KeyEvent::VK_WINDOWS;
constexpr jint java_awt_event_KeyEvent::VK_CONTEXT_MENU;
constexpr jint java_awt_event_MouseEvent::MOUSE_CLICKED;
constexpr jint java_awt_event_MouseEvent::MOUSE_PRESSED;
constexpr jint java_awt_event_MouseEvent::MOUSE_RELEASED;
constexpr jint java_awt_event_MouseEvent::MOUSE_MOVED;
constexpr jint java_awt_event_MouseEvent::MOUSE_ENTERED;
constexpr jint java_awt_event_MouseEvent::MOUSE_EXITED;
constexpr jint java_awt_event_MouseEvent::MOUSE_DRAGGED;
constexpr jint java_awt_event_MouseEvent::MOUSE_WHEEL;
constexpr jint java_awt_event_MouseEvent::NOBUTTON;
constexpr jint java_awt_event_MouseEvent::BUTTON1;
constexpr jint java_awt_event_MouseEvent::BUTTON2;
constexpr jint java_awt_event_MouseEvent::BUTTON3;

// java.lang.Thread

struct java_lang_Thread::Impl {
    std::mutex m;
    std::condition_variable cv;
};

java_lang_Thread::~java_lang_Thread() { delete impl_; }

void java_lang_Thread::start() {
    if (started_) throw jvm::IllegalStateException("IllegalThreadStateException");
    started_ = true;
    impl_ = new Impl();
    alive_ = true;
    jvmRetainRef();  // the running thread holds a reference to its Thread
    std::thread t([this]() {
        try {
            if (target_) target_->run();
        } catch (const jvm::Throwable& e) {
            std::fprintf(stderr, "Exception in thread: %s\n", e.what());
        } catch (const std::exception& e) {
            std::fprintf(stderr, "Exception in thread: %s\n", e.what());
        }
        {
            std::lock_guard<std::mutex> l(impl_->m);
            alive_ = false;
        }
        impl_->cv.notify_all();
        jvmReleaseRef();
    });
    t.detach();
}

void java_lang_Thread::join() {
    if (!impl_) return;
    std::unique_lock<std::mutex> l(impl_->m);
    impl_->cv.wait(l, [this] { return !alive_.load(); });
}

void java_lang_Thread::yield_() { std::this_thread::yield(); }

#if defined(_WIN32)
extern "C" __declspec(dllimport) unsigned __stdcall timeBeginPeriod(unsigned);  // winmm
#endif

void java_lang_Thread::sleep(jlong millis) {
#if defined(_WIN32)
    // Windows may wake sleepers only every 15.6 ms unless asked for better, too coarse for pacing frames.
    static const bool fine = timeBeginPeriod(1) == 0;
    (void)fine;
#endif
    if (millis > 0) std::this_thread::sleep_for(std::chrono::milliseconds(millis));
}

// java.awt.Component

void java_awt_Component::repaint() {
    jvm::Ref<java_awt_Component> self(this);
    platform::post([self]() { self->update(self->getGraphics()); });
}

jvm::Ref<java_awt_Container> java_awt_Component::getParent() const { return jvm::Ref<java_awt_Container>(parent_); }

java_awt_Window* java_awt_Component::windowOf() {
    for (java_awt_Component* c = this; c; c = c->parent_) {
        java_awt_Window* w = dynamic_cast<java_awt_Window*>(c);
        if (w) return w;
    }
    return nullptr;
}

void java_awt_Component::dispatchKey(const jvm::Ref<java_awt_event_KeyEvent>& e) {
    std::vector<jvm::Ref<java_awt_event_KeyListener> > ls = snapshot(keyListeners_);
    for (size_t i = 0; i < ls.size(); ++i) {
        switch (e->getID()) {
            case java_awt_event_KeyEvent::KEY_PRESSED: ls[i]->keyPressed(e); break;
            case java_awt_event_KeyEvent::KEY_RELEASED: ls[i]->keyReleased(e); break;
            case java_awt_event_KeyEvent::KEY_TYPED: ls[i]->keyTyped(e); break;
        }
    }
}

void java_awt_Component::dispatchMouse(const jvm::Ref<java_awt_event_MouseEvent>& e) {
    jint id = e->getID();
    if (id == java_awt_event_MouseEvent::MOUSE_WHEEL) {
        jvm::Ref<java_awt_event_MouseWheelEvent> we = jvm::jcast<java_awt_event_MouseWheelEvent>(e);
        std::vector<jvm::Ref<java_awt_event_MouseWheelListener> > ls = snapshot(wheelListeners_);
        for (size_t i = 0; i < ls.size(); ++i) ls[i]->mouseWheelMoved(we);
        return;
    }
    if (id == java_awt_event_MouseEvent::MOUSE_MOVED || id == java_awt_event_MouseEvent::MOUSE_DRAGGED) {
        std::vector<jvm::Ref<java_awt_event_MouseMotionListener> > ls = snapshot(motionListeners_);
        for (size_t i = 0; i < ls.size(); ++i) {
            if (id == java_awt_event_MouseEvent::MOUSE_MOVED) ls[i]->mouseMoved(e);
            else ls[i]->mouseDragged(e);
        }
        return;
    }
    std::vector<jvm::Ref<java_awt_event_MouseListener> > ls = snapshot(mouseListeners_);
    for (size_t i = 0; i < ls.size(); ++i) {
        switch (id) {
            case java_awt_event_MouseEvent::MOUSE_PRESSED: ls[i]->mousePressed(e); break;
            case java_awt_event_MouseEvent::MOUSE_RELEASED: ls[i]->mouseReleased(e); break;
            case java_awt_event_MouseEvent::MOUSE_CLICKED: ls[i]->mouseClicked(e); break;
            case java_awt_event_MouseEvent::MOUSE_ENTERED: ls[i]->mouseEntered(e); break;
            case java_awt_event_MouseEvent::MOUSE_EXITED: ls[i]->mouseExited(e); break;
        }
    }
}

void java_awt_Component::dispatchFocus(const jvm::Ref<java_awt_event_FocusEvent>& e) {
    std::vector<jvm::Ref<java_awt_event_FocusListener> > ls = snapshot(focusListeners_);
    for (size_t i = 0; i < ls.size(); ++i) {
        if (e->getID() == java_awt_event_FocusEvent::FOCUS_GAINED) ls[i]->focusGained(e);
        else ls[i]->focusLost(e);
    }
}

// java.awt.Container

void java_awt_Container::add(jvm::Ref<java_awt_Component> c) {
    if (!c) return;
    {
        std::lock_guard<std::recursive_mutex> l(lock_);
        children_.push_back(c);
    }
    c->parent_ = this;
    c->parentRef_ = jvm::Ref<jvm::JObject>(static_cast<jvm::JObject*>(this));
}

void java_awt_Container::remove(jvm::Ref<java_awt_Component> c) {
    if (!c) return;
    {
        std::lock_guard<std::recursive_mutex> l(lock_);
        for (size_t i = 0; i < children_.size(); ++i)
            if (children_[i] == c) { children_.erase(children_.begin() + i); break; }
    }
    if (c->parent_ == this) {
        c->parent_ = nullptr;
        c->parentRef_ = nullptr;
    }
}

// java.awt.Window / Frame

java_awt_Window::java_awt_Window() : state_(new platform::WindowState()) {
    state_->owner = this;
    visible_ = false;
    std::lock_guard<std::mutex> l(platform::g_windowsLock);
    platform::g_windows.push_back(state_);
}

java_awt_Window::~java_awt_Window() {
    platform::WindowState* ws = state_;
    {
        std::lock_guard<std::mutex> l(platform::g_windowsLock);
        platform::g_windows.erase(std::remove(platform::g_windows.begin(), platform::g_windows.end(), ws), platform::g_windows.end());
    }
    platform::post([ws]() {
        platform::destroyRenderer(ws);
        if (ws->window) SDL_DestroyWindow(ws->window);
        delete ws;
    });
}

void java_awt_Window::setSize(jint width, jint height) {
    java_awt_Component::setSize(width, height);
    platform::WindowState* ws = state_;
    platform::callOnPlatform([ws, width, height]() {
        if (ws->window) SDL_SetWindowSize(ws->window, width, height);
        std::lock_guard<std::mutex> l(ws->lock);
        if (ws->width != width || ws->height != height || ws->pixels.empty()) {
            ws->width = width;
            ws->height = height;
            ws->pixels.assign((size_t)width * height, 0);
            ws->dirty = true;
        }
    });
}

void java_awt_Window::setVisible(jboolean visible) {
    java_awt_Component::setVisible(visible);
    platform::WindowState* ws = state_;
    platform::callOnPlatform([ws, visible]() {
        if (visible) {
            platform::ensureWindow(ws);
            if (ws->window) SDL_ShowWindow(ws->window);
        } else if (ws->window) {
            SDL_HideWindow(ws->window);
        }
    });
    if (visible) {
        int w = 0, h = 0;
        platform::callOnPlatform([ws, &w, &h]() { if (ws->window) SDL_GetWindowSize(ws->window, &w, &h); });
        if (w > 0) resized(w, h);
    }
}

void java_awt_Window::toFront() {
    platform::WindowState* ws = state_;
    platform::post([ws]() { if (ws->window) SDL_RaiseWindow(ws->window); });
}

void java_awt_Window::setLocationRelativeTo(std::nullptr_t) {
    platform::WindowState* ws = state_;
    platform::post([ws]() { if (ws->window) SDL_SetWindowPosition(ws->window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED); });
}

void java_awt_Window::dispose() { setVisible(false); }

void java_awt_Window::dispatchWindow(const jvm::Ref<java_awt_event_WindowEvent>& e) {
    std::vector<jvm::Ref<java_awt_event_WindowListener> > ls = snapshot(windowListeners_);
    for (size_t i = 0; i < ls.size(); ++i) {
        if (e->getID() == java_awt_event_WindowEvent::WINDOW_CLOSING) ls[i]->windowClosing(e);
    }
}

void java_awt_Frame::setTitle(const jvm::String& title) {
    platform::WindowState* ws = state_;
    {
        std::lock_guard<std::mutex> l(ws->lock);
        if (ws->title == title) return;
        ws->title = title;
    }
    platform::post([ws, title]() { if (ws->window) SDL_SetWindowTitle(ws->window, title.c_str()); });
}

void java_awt_Frame::setResizable(jboolean resizable) {
    platform::WindowState* ws = state_;
    ws->resizable = resizable;
    platform::post([ws, resizable]() { if (ws->window) SDL_SetWindowResizable(ws->window, resizable ? SDL_TRUE : SDL_FALSE); });
}

void java_awt_Frame::setUndecorated(jboolean undecorated) {
    platform::WindowState* ws = state_;
    platform::post([ws, undecorated]() { if (ws->window) SDL_SetWindowBordered(ws->window, undecorated ? SDL_FALSE : SDL_TRUE); });
}

void java_awt_Frame::setIconImage(const jint* rgb, jint width, jint height) {
    platform::WindowState* ws = state_;
    std::vector<jint> pixels(rgb, rgb + (size_t)width * height);
    platform::post([ws, pixels, width, height]() mutable {
        if (!ws->window) return;
        SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormatFrom(pixels.data(), width, height, 32, width * 4, SDL_PIXELFORMAT_RGB888);
        if (!surface) return;
        SDL_SetWindowIcon(ws->window, surface);  // SDL keeps its own copy
        SDL_FreeSurface(surface);
    });
}

// Component.setCursor. SDL keeps the cursor it is given, so the custom one is freed only once
// another has replaced it (on the platform thread).
namespace {
SDL_Cursor* g_customCursor = nullptr;

void replaceCursor(SDL_Cursor* cursor) {
    SDL_SetCursor(cursor ? cursor : SDL_GetDefaultCursor());
    if (g_customCursor) SDL_FreeCursor(g_customCursor);
    g_customCursor = cursor;
}
} // namespace

void java_awt_Component::setCursor(const jvm::JArray<jint>& argb, jint width, jint height, jint hotX, jint hotY) {
    if (width <= 0 || height <= 0) throw jvm::IllegalArgumentException("Width (" + jvm::str(width) + ") and height (" + jvm::str(height) + ") cannot be <= 0");
    std::vector<uint32_t> pixels((size_t)width * height);
    for (size_t i = 0; i < pixels.size(); i++) pixels[i] = (uint32_t)argb[(jint)i];
    // (AWT moves a hot spot outside the image to its edge)
    int hx = std::max(0, std::min((int)hotX, (int)width - 1)), hy = std::max(0, std::min((int)hotY, (int)height - 1));
    platform::post([pixels, width, height, hx, hy]() mutable {
        SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormatFrom(pixels.data(), width, height, 32, width * 4, SDL_PIXELFORMAT_ARGB8888);
        if (!surface) return;
        SDL_Cursor* cursor = SDL_CreateColorCursor(surface, hx, hy);
        SDL_FreeSurface(surface);
        if (cursor) replaceCursor(cursor);
    });
}

void java_awt_Component::setCursor(std::nullptr_t) {
    platform::post([]() { replaceCursor(nullptr); });
}

// java.awt.Graphics

namespace {
// Window-space origin of a component.
bool originOf(java_awt_Component* c, java_awt_Window*& w, int& ox, int& oy) {
    ox = oy = 0;
    for (java_awt_Component* p = c; p; p = p->getParent().get()) {
        w = dynamic_cast<java_awt_Window*>(p);
        if (w) return true;
        ox += p->getX();
        oy += p->getY();
    }
    return false;
}
}

void java_awt_Graphics::clipRect(jint x, jint y, jint width, jint height) {
    if (clipW < 0) { setClip(x, y, width, height); return; }
    jint x0 = std::max(clipX, x), y0 = std::max(clipY, y);
    jint x1 = std::min(clipX + clipW, x + width), y1 = std::min(clipY + clipH, y + height);
    setClip(x0, y0, std::max(0, x1 - x0), std::max(0, y1 - y0));
}

void java_awt_Graphics::drawPixels(const jint* pixels, jint width, jint height, jint x, jint y) {
    java_awt_Window* w = nullptr;
    int ox, oy;
    if (!target_ || !originOf(target_, w, ox, oy)) return;
    platform::WindowState* ws = w->state();
    // clip in target coordinates: the target's bounds and the graphics clip
    jint cx0 = 0, cy0 = 0, cx1 = target_ == w ? 1 << 30 : target_->getWidth(), cy1 = target_ == w ? 1 << 30 : target_->getHeight();
    if (clipW >= 0) {
        cx0 = std::max(cx0, clipX); cy0 = std::max(cy0, clipY);
        cx1 = std::min(cx1, clipX + clipW); cy1 = std::min(cy1, clipY + clipH);
    }
    std::lock_guard<std::mutex> l(ws->lock);
    int x0 = std::max(x, cx0), y0 = std::max(y, cy0);
    int x1 = std::min(x + width, cx1), y1 = std::min(y + height, cy1);
    // to window space, clipped to the window
    x0 = std::max(x0 + ox, 0) - ox; y0 = std::max(y0 + oy, 0) - oy;
    x1 = std::min(x1 + ox, ws->width) - ox; y1 = std::min(y1 + oy, ws->height) - oy;
    if (x0 >= x1 || y0 >= y1) return;
    for (int row = y0; row < y1; ++row) {
        const jint* src = pixels + (size_t)(row - y) * width + (x0 - x);
        uint32_t* dst = ws->pixels.data() + (size_t)(row + oy) * ws->width + (x0 + ox);
        std::memcpy(dst, src, (size_t)(x1 - x0) * 4);
    }
    ws->dirty = true;
    platform::wake();
}

// A clipped rectangle fill in the target's coordinates (component bounds, graphics clip, window).
void java_awt_Graphics::fill(jint x, jint y, jint width, jint height, jint rgb) {
    java_awt_Window* w = nullptr;
    int ox, oy;
    if (!target_ || !originOf(target_, w, ox, oy) || width <= 0 || height <= 0) return;
    platform::WindowState* ws = w->state();
    jint cx0 = 0, cy0 = 0, cx1 = target_ == w ? 1 << 30 : target_->getWidth(), cy1 = target_ == w ? 1 << 30 : target_->getHeight();
    if (clipW >= 0) {
        cx0 = std::max(cx0, clipX); cy0 = std::max(cy0, clipY);
        cx1 = std::min(cx1, clipX + clipW); cy1 = std::min(cy1, clipY + clipH);
    }
    std::lock_guard<std::mutex> l(ws->lock);
    int x0 = std::max(std::max(x, cx0) + ox, 0), y0 = std::max(std::max(y, cy0) + oy, 0);
    int x1 = std::min(std::min(x + width, cx1) + ox, ws->width), y1 = std::min(std::min(y + height, cy1) + oy, ws->height);
    if (x0 >= x1 || y0 >= y1) return;
    for (int row = y0; row < y1; ++row)
        std::fill(ws->pixels.begin() + (size_t)row * ws->width + x0, ws->pixels.begin() + (size_t)row * ws->width + x1, (uint32_t)rgb & 0xFFFFFFu);
    ws->dirty = true;
    platform::wake();
}

void java_awt_Graphics::fillRect(jint x, jint y, jint width, jint height) { fill(x, y, width, height, color_); }

void java_awt_Graphics::drawRect(jint x, jint y, jint width, jint height) {
    if (width < 0 || height < 0) return;
    fill(x, y, width + 1, 1, color_);
    fill(x, y + height, width + 1, 1, color_);
    fill(x, y + 1, 1, height - 1, color_);
    fill(x + width, y + 1, 1, height - 1, color_);
}

void java_awt_Graphics::drawString(const jvm::String& str, jint x, jint y) {
    if (!font_) return;
    std::vector<uint8_t> mask;
    int mw, mh, base;
    if (!platform::renderText(font_->name, font_->style, font_->size, str, mask, mw, mh, base)) return;
    // AWT draws text without antialiasing by default: a pixel is set where coverage is >= 50%
    for (int my = 0; my < mh; ++my) {
        int run = -1;
        for (int mx = 0; mx <= mw; ++mx) {
            bool on = mx < mw && mask[(size_t)my * mw + mx] >= 128;
            if (on && run < 0) run = mx;
            if (!on && run >= 0) {
                fill(x + run, y - base + my, mx - run, 1, color_);
                run = -1;
            }
        }
    }
}

// java.awt.Color / FontMetrics

jvm::Ref<java_awt_Color> java_awt_Color::black() { static jvm::Ref<java_awt_Color> c = jvm::jnew<java_awt_Color>(0, 0, 0); return c; }
jvm::Ref<java_awt_Color> java_awt_Color::white() { static jvm::Ref<java_awt_Color> c = jvm::jnew<java_awt_Color>(255, 255, 255); return c; }

jint java_awt_FontMetrics::stringWidth(const jvm::String& s) const { return platform::textWidth(font_->name, font_->style, font_->size, s); }
jint java_awt_FontMetrics::charWidth(jint c) const {
    std::string s;
    if (c < 0x80) s += (char)c;
    else if (c < 0x800) { s += (char)(0xC0 | (c >> 6)); s += (char)(0x80 | (c & 0x3F)); }
    else { s += (char)(0xE0 | (c >> 12)); s += (char)(0x80 | ((c >> 6) & 0x3F)); s += (char)(0x80 | (c & 0x3F)); }
    return platform::textWidth(font_->name, font_->style, font_->size, s);
}
jint java_awt_FontMetrics::getAscent() const { return platform::textAscent(font_->name, font_->style, font_->size); }
jint java_awt_FontMetrics::getDescent() const { return platform::textDescent(font_->name, font_->style, font_->size); }
jint java_awt_FontMetrics::getLeading() const { return platform::textLeading(font_->name, font_->style, font_->size); }

// com.jogamp.opengl.GLDrawable / GLContext (platform/jogl.h)

#if defined(_WIN32) && !defined(_WIN64)
#define JGL_SDL_APIENTRY __stdcall
#else
#define JGL_SDL_APIENTRY
#endif

jvm::Ref<com_jogamp_opengl_GLDrawable> com_jogamp_opengl_GLDrawable::create(const jvm::Ref<java_awt_Canvas>& canvas, jint numSamples) {
    java_awt_Window* w = nullptr;
    int ox, oy;
    if (!canvas || !originOf(canvas.get(), w, ox, oy)) throw jvm::RuntimeException("GLException: the canvas is not in a window");
    jvm::Ref<com_jogamp_opengl_GLDrawable> d = jvm::jnew<com_jogamp_opengl_GLDrawable>();
    d->canvas_ = canvas;
    d->ws_ = w->state();
    d->samples_ = numSamples;
    return d;
}

com_jogamp_opengl_GLDrawable::~com_jogamp_opengl_GLDrawable() {
    if (realized_) setRealized(false);
}

void com_jogamp_opengl_GLDrawable::setRealized(jboolean realized) {
    if (realized == realized_) return;
    platform::WindowState* ws = ws_;
    if (realized) {
        bool ok = false;
        jint samples = samples_;
        platform::callOnPlatform([ws, samples, &ok]() {
            platform::ensureWindow(ws);
            if (ws->window && samples >= 0 && ws->requestedSamples != samples) platform::recreateWindow(ws, samples);
            if (!ws->window || !(SDL_GetWindowFlags(ws->window) & SDL_WINDOW_OPENGL)) return;
            platform::destroyRenderer(ws);
            ws->gl = true;
            ok = true;
        });
        if (!ok) throw jvm::RuntimeException("GLException: the window has no OpenGL pixel format");
    } else {
        platform::callOnPlatform([ws]() {
            ws->gl = false;
            std::lock_guard<std::mutex> l(ws->lock);
            ws->dirty = true;
        });
    }
    realized_ = realized;
}

jvm::Ref<com_jogamp_opengl_GLContext> com_jogamp_opengl_GLDrawable::createContext(std::nullptr_t) {
    return jvm::jnew<com_jogamp_opengl_GLContext>(jvm::Ref<com_jogamp_opengl_GLDrawable>(this));
}

void com_jogamp_opengl_GLDrawable::swapBuffers() {
    if (!realized_ || !ws_->window) throw jvm::RuntimeException("GLException: drawable not realized");
    if (platform::Overlay::isOpen()) {
        int w = 0, h = 0;
        SDL_GL_GetDrawableSize(ws_->window, &w, &h);
        platform::Overlay::drawGl(w, h);
    }
    std::string capture;
    {
        std::lock_guard<std::mutex> cl(ws_->captureLock);
        capture.swap(ws_->capturePath);
    }
    if (!capture.empty()) {
        // the whole window's back buffer, bottom-up, as 0x00RRGGBB rows top-down
        int w = 0, h = 0;
        SDL_GL_GetDrawableSize(ws_->window, &w, &h);
        typedef void (JGL_SDL_APIENTRY* ReadPixels)(int32_t, int32_t, int32_t, int32_t, uint32_t, uint32_t, void*);
        typedef void (JGL_SDL_APIENTRY* ReadBuffer)(uint32_t);
        typedef void (JGL_SDL_APIENTRY* PixelStorei)(uint32_t, int32_t);
        ReadPixels readPixels = (ReadPixels)SDL_GL_GetProcAddress("glReadPixels");
        ReadBuffer readBuffer = (ReadBuffer)SDL_GL_GetProcAddress("glReadBuffer");
        PixelStorei pixelStorei = (PixelStorei)SDL_GL_GetProcAddress("glPixelStorei");
        if (readPixels && readBuffer && pixelStorei && w > 0 && h > 0) {
            std::vector<uint32_t> px((size_t)w * h), rows((size_t)w * h);
            readBuffer(0x0405);       // GL_BACK
            pixelStorei(0x0D05, 4);   // GL_PACK_ALIGNMENT
            readPixels(0, 0, w, h, 0x80E1, 0x8367, px.data());  // GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; ++x) rows[(size_t)y * w + x] = px[(size_t)(h - 1 - y) * w + x] & 0xFFFFFF;
            }
            platform::writePng(capture.c_str(), rows.data(), w, h);
            std::printf("platform: screenshot %s (%dx%d, GL)\n", capture.c_str(), w, h);
            std::fflush(stdout);
        }
    }
    SDL_GL_SwapWindow(ws_->window);
}

// GL's window coordinates start at the bottom left; the canvas sits at its AWT location in the window.
void com_jogamp_opengl_GLDrawable::canvasOrigin(int32_t& x, int32_t& y) const {
    java_awt_Window* w = nullptr;
    int ox = 0, oy = 0;
    x = y = 0;
    if (platform::Scaling::fillsWindow()) return;
    if (!originOf(canvas_.get(), w, ox, oy)) return;
    int winH;
    {
        std::lock_guard<std::mutex> l(ws_->lock);
        winH = ws_->height;
    }
    x = ox;
    y = winH - (oy + canvas_->getHeight());
}

namespace {
thread_local com_jogamp_opengl_GLContext* t_currentContext = nullptr;
}

constexpr jint com_jogamp_opengl_GLContext::CONTEXT_NOT_CURRENT;
constexpr jint com_jogamp_opengl_GLContext::CONTEXT_CURRENT;
constexpr jint com_jogamp_opengl_GLContext::CONTEXT_CURRENT_NEW;

com_jogamp_opengl_GLContext::com_jogamp_opengl_GLContext(const jvm::Ref<com_jogamp_opengl_GLDrawable>& drawable)
    : drawable_(drawable), native_(nullptr) {}

com_jogamp_opengl_GLContext::~com_jogamp_opengl_GLContext() {
    destroy();
}

jint com_jogamp_opengl_GLContext::makeCurrent() {
    platform::WindowState* ws = drawable_->state();
    if (!drawable_->isRealized() || !ws->window) return CONTEXT_NOT_CURRENT;
    jint result = CONTEXT_CURRENT;
    if (!native_) {
        // Created on the platform thread (SDL's GL attributes are global state), then released there
        // so the calling thread can take it.
        SDL_GLContext ctx = nullptr;
        platform::callOnPlatform([ws, &ctx]() {
            // A compatibility context: SDL then asks for a legacy context, which drivers give at
            // their highest compatibility-profile version (what JOGL's GL3bc/GL2 profile gets).
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, 0);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
            SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, 0);
            SDL_GL_SetAttribute(SDL_GL_SHARE_WITH_CURRENT_CONTEXT, 0);
            for (;;) {
                ctx = SDL_GL_CreateContext(ws->window);
                if (!ctx) {
                    std::fprintf(stderr, "platform: SDL_GL_CreateContext failed: %s\n", SDL_GetError());
                    return;
                }
                if (ws->samples == 0) break;
                // A window can be created with a sample count the driver has no pixel format for;
                // the format is then not multisampled at all. Step down as JOGL's chooser would.
                int buffers = 0, got = 0;
                SDL_GL_GetAttribute(SDL_GL_MULTISAMPLEBUFFERS, &buffers);
                SDL_GL_GetAttribute(SDL_GL_MULTISAMPLESAMPLES, &got);
                if (buffers && got > 0) {
                    std::printf("platform: GL context with %d samples\n", got);
                    std::fflush(stdout);
                    break;
                }
                SDL_GL_MakeCurrent(ws->window, nullptr);
                SDL_GL_DeleteContext(ctx);
                ctx = nullptr;
                int requested = ws->requestedSamples;
                int fewer = ws->samples > 2 ? ws->samples / 2 : 0;
                std::fprintf(stderr, "platform: no %d-sample pixel format; trying %d\n", ws->samples, fewer);
                platform::recreateWindow(ws, fewer);
                ws->requestedSamples = requested;  // what the client asked for, so it is not retried
            }
            SDL_GL_MakeCurrent(ws->window, nullptr);
        });
        if (!ctx) return CONTEXT_NOT_CURRENT;
        native_ = ctx;
        result = CONTEXT_CURRENT_NEW;
    }
    if (SDL_GL_MakeCurrent(ws->window, static_cast<SDL_GLContext>(native_)) != 0) {
        std::fprintf(stderr, "platform: SDL_GL_MakeCurrent failed: %s\n", SDL_GetError());
        return CONTEXT_NOT_CURRENT;
    }
    t_currentContext = this;
    if (!gl_) {
        gl_ = jvm::jnew<com_jogamp_opengl_GL2>();
        gl_->load();
        com_jogamp_opengl_GLDrawable* d = drawable_.get();
        gl_->origin = [d](int32_t& x, int32_t& y) { d->canvasOrigin(x, y); };
    }
    return result;
}

void com_jogamp_opengl_GLContext::release() {
    if (t_currentContext != this) throw jvm::RuntimeException("GLException: context not current on this thread");
    SDL_GL_MakeCurrent(drawable_->state()->window, nullptr);
    t_currentContext = nullptr;
}

void com_jogamp_opengl_GLContext::destroy() {
    if (!native_) return;
    if (t_currentContext == this) release();
    SDL_GL_DeleteContext(static_cast<SDL_GLContext>(native_));
    native_ = nullptr;
    if (gl_) gl_->origin = nullptr;
}

com_jogamp_opengl_GLContext* com_jogamp_opengl_GLContext::getCurrent() { return t_currentContext; }

jvm::Ref<com_jogamp_opengl_GL2> com_jogamp_opengl_GLContext::getCurrentGL() {
    return t_currentContext ? t_currentContext->gl_ : jvm::Ref<com_jogamp_opengl_GL2>();
}

} // namespace jext
