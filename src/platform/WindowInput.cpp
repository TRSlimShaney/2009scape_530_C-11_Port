// Turns SDL's events into what the window's listener is told.
#include "platform/Gamepad.h"
#include "platform/Keys.h"
#include "platform/Overlay.h"
#include "platform/Window.h"
#include "platform/WindowState.h"

namespace platform {

namespace {

WindowListener* s_listener = nullptr;

Uint32 s_buttons = 0;  // held, as SDL_BUTTON_LMASK...
bool s_isOverCanvas = false;
// Where the first of the held buttons was pressed: the rest of the movement belongs there.
enum { NOWHERE, ON_CANVAS, ELSEWHERE } s_pressed = NOWHERE;

// From a place in the window to one on its canvas; whether it is on it.
bool findOnCanvas(WindowState& state, int& x, int& y) {
    toCanvas(state, x, y);
    std::lock_guard<std::mutex> lock(state.lock);
    x -= state.canvas.x;
    y -= state.canvas.y;
    return x >= 0 && y >= 0 && x < state.canvas.width && y < state.canvas.height;
}

void moveMouse(WindowState& state, const SDL_MouseMotionEvent& e) {
    s_buttons = e.state;
    int x = e.x, y = e.y;
    const bool isOver = findOnCanvas(state, x, y);
    if (s_isOverCanvas && !isOver) s_listener->mouseLeft();
    const bool isDragged = s_buttons != 0 && s_pressed != NOWHERE;
    // The middle button is not the game's, nor what is dragged with it
    const bool isForGame = isDragged ? s_pressed == ON_CANVAS && !(s_buttons & SDL_BUTTON_MMASK) : isOver;
    if (isForGame || (isOver && !s_isOverCanvas)) s_listener->mouseMoved(x, y);
    s_isOverCanvas = isOver;
}

void pressMouse(WindowState& state, const SDL_MouseButtonEvent& e) {
    int x = e.x, y = e.y;
    const bool isOver = findOnCanvas(state, x, y);
    if (s_buttons == 0) s_pressed = isOver ? ON_CANVAS : ELSEWHERE;
    s_buttons |= SDL_BUTTON(e.button);
    if (isOver && !(s_buttons & SDL_BUTTON_MMASK)) s_listener->mousePressed(x, y, (s_buttons & SDL_BUTTON_RMASK) != 0);
}

void releaseMouse(WindowState& state, const SDL_MouseButtonEvent& e) {
    int x = e.x, y = e.y;
    if (s_pressed == ON_CANVAS || (s_pressed == NOWHERE && findOnCanvas(state, x, y))) s_listener->mouseReleased();
    s_buttons &= ~(Uint32)SDL_BUTTON(e.button);
    if (s_buttons == 0) s_pressed = NOWHERE;
}

void turnWheel(WindowState& state, const SDL_MouseWheelEvent& e) {
    int x, y;
    SDL_GetMouseState(&x, &y);
    const int up = e.direction == SDL_MOUSEWHEEL_FLIPPED ? -e.y : e.y;
    if (up != 0 && findOnCanvas(state, x, y)) s_listener->wheelTurned(-up);
}

// Keys that are typed too, though SDL gives no text for them
int typedBy(SDL_Keycode key) {
    switch (key) {
    case SDLK_BACKSPACE: return 8;
    case SDLK_TAB: return 9;
    case SDLK_RETURN: case SDLK_KP_ENTER: return 10;
    case SDLK_ESCAPE: return 27;
    case SDLK_DELETE: return 127;
    default: return 0;
    }
}

void typeText(const char* utf8) {
    for (const unsigned char* s = reinterpret_cast<const unsigned char*>(utf8); *s != 0;) {
        int more = *s < 0x80 ? 0 : *s < 0xE0 ? 1 : *s < 0xF0 ? 2 : 3;
        uint32_t c = more == 0 ? *s : *s & (0x3F >> more);
        for (s++; more > 0 && (*s & 0xC0) == 0x80; s++, more--) c = c << 6 | (*s & 0x3F);
        if (c >= 0x10000) {
            s_listener->typed((int)(0xD800 + ((c - 0x10000) >> 10)));
            c = 0xDC00 + ((c - 0x10000) & 0x3FF);
        }
        s_listener->typed((int)c);
    }
}

void changeWindow(WindowState& state, const SDL_WindowEvent& e) {
    switch (e.event) {
    case SDL_WINDOWEVENT_SIZE_CHANGED: {
        std::lock_guard<std::mutex> lock(state.lock);
        state.resize(e.data1, e.data2);
        break;
    }
    case SDL_WINDOWEVENT_EXPOSED: {
        std::lock_guard<std::mutex> lock(state.lock);
        state.isChanged = true;
        break;
    }
    default: break;
    }
}

void tellOfWindow(const SDL_WindowEvent& e) {
    switch (e.event) {
    case SDL_WINDOWEVENT_EXPOSED: s_listener->uncovered(); break;
    case SDL_WINDOWEVENT_FOCUS_GAINED: s_listener->focusChanged(true); break;
    case SDL_WINDOWEVENT_FOCUS_LOST: s_listener->focusChanged(false); break;
    case SDL_WINDOWEVENT_LEAVE:
        if (s_isOverCanvas) s_listener->mouseLeft();
        s_isOverCanvas = false;
        break;
    default: break;
    }
}

Uint32 windowOf(const SDL_Event& e) {
    switch (e.type) {
    case SDL_WINDOWEVENT: return e.window.windowID;
    case SDL_KEYDOWN: case SDL_KEYUP: return e.key.windowID;
    case SDL_TEXTINPUT: return e.text.windowID;
    case SDL_MOUSEMOTION: return e.motion.windowID;
    case SDL_MOUSEBUTTONDOWN: case SDL_MOUSEBUTTONUP: return e.button.windowID;
    case SDL_MOUSEWHEEL: return e.wheel.windowID;
    default: return 0;
    }
}

} // namespace

void setWindowListener(WindowListener* listener) {
    callOnPlatform([listener] { s_listener = listener; });
}

void forgetMouse() {
    s_isOverCanvas = false;
    if (s_pressed == ON_CANVAS) s_pressed = ELSEWHERE;
}

void handleEvent(const SDL_Event& e) {
    Gamepad::handle(e);
    if (Overlay::capture(e)) return;
    const Uint32 id = windowOf(e);
    WindowState* const state = id == 0 ? nullptr : stateOf(id);
    if (state == nullptr) return;
    if (e.type == SDL_WINDOWEVENT) changeWindow(*state, e.window);
    if (s_listener == nullptr) return;
    if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_CLOSE) return s_listener->closing();
    {
        std::lock_guard<std::mutex> lock(state->lock);
        if (!state->hasCanvas) return;
    }
    switch (e.type) {
    case SDL_WINDOWEVENT: tellOfWindow(e.window); break;
    case SDL_KEYDOWN:
        s_listener->keyPressed(gameKey(e.key.keysym.sym));
        if (typedBy(e.key.keysym.sym) != 0) s_listener->typed(typedBy(e.key.keysym.sym));
        break;
    case SDL_KEYUP: s_listener->keyReleased(gameKey(e.key.keysym.sym)); break;
    case SDL_TEXTINPUT: typeText(e.text.text); break;
    case SDL_MOUSEMOTION: moveMouse(*state, e.motion); break;
    case SDL_MOUSEBUTTONDOWN: pressMouse(*state, e.button); break;
    case SDL_MOUSEBUTTONUP: releaseMouse(*state, e.button); break;
    case SDL_MOUSEWHEEL: turnWheel(*state, e.wheel); break;
    default: break;
    }
}

} // namespace platform
