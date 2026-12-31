// See Gamepad.h.
#include "platform/Gamepad.h"

#include <SDL.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <mutex>
#include <vector>

namespace platform {

namespace {

const float FULL = 0.95f;                            // of a stick's way: worn ones rest off centre and don't reach 1
const float TRIGGER_ON = 0.5f, TRIGGER_OFF = 0.35f;  // apart, so that one held at the edge doesn't flutter

const char* const PLAYSTATION_NAMES[Gamepad::BUTTONS] = {"Cross", "Circle", "Square", "Triangle", "Select", "Start", "L3", "R3", "L1", "R1", "Up", "Down", "Left", "Right", "L2", "R2"};
bool g_isPlayStation = false;
const char* const NAMES[Gamepad::BUTTONS] = {"A", "B", "X", "Y", "View", "Menu", "LS", "RS", "LB", "RB", "Up", "Down", "Left", "Right", "LT", "RT"};

std::mutex g_lock;  // over what follows
bool g_held[Gamepad::BUTTONS];
std::deque<Gamepad::Button> g_pressed;
float g_axes[4];  // left x, y, right x, y; up positive
std::atomic<float> g_dead(0.2f);
int g_does[Gamepad::BUTTONS] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};   // a button on the controller -> what for
int g_shown[Gamepad::BUTTONS] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};  // and back
std::mutex g_openLock;  // over g_open, for rumble()

std::vector<SDL_GameController*> g_open;  // the platform thread's
bool g_connected = false;
bool g_inUse = false;
bool g_mouseSeen = false;  // since the controller was used; where, then
int g_mouseX = 0, g_mouseY = 0;
const int MOUSE_MOVED = 12;  // pixels: a mouse on a bumped desk isn't in use

void use() {  // with the lock
    g_inUse = true;
    g_mouseSeen = false;
}

void set(Gamepad::Button pressed, bool down) {
    std::lock_guard<std::mutex> l(g_lock);
    const Gamepad::Button button = (Gamepad::Button)g_does[pressed];
    if (g_held[button] == down) return;
    g_held[button] = down;
    if (down) {
        g_pressed.push_back(button);
        use();
    }
    if (g_pressed.size() > 64) g_pressed.pop_front();  // no one is asking
}

void release() {
    std::lock_guard<std::mutex> l(g_lock);
    std::fill(g_held, g_held + Gamepad::BUTTONS, false);
    std::fill(g_axes, g_axes + 4, 0.0f);
}

int buttonOf(int button) {
    switch (button) {
        case SDL_CONTROLLER_BUTTON_A: return Gamepad::A;
        case SDL_CONTROLLER_BUTTON_B: return Gamepad::B;
        case SDL_CONTROLLER_BUTTON_X: return Gamepad::X;
        case SDL_CONTROLLER_BUTTON_Y: return Gamepad::Y;
        case SDL_CONTROLLER_BUTTON_BACK: return Gamepad::VIEW;
        case SDL_CONTROLLER_BUTTON_START: return Gamepad::MENU;
        case SDL_CONTROLLER_BUTTON_LEFTSTICK: return Gamepad::LS;
        case SDL_CONTROLLER_BUTTON_RIGHTSTICK: return Gamepad::RS;
        case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: return Gamepad::LB;
        case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: return Gamepad::RB;
        case SDL_CONTROLLER_BUTTON_DPAD_UP: return Gamepad::UP;
        case SDL_CONTROLLER_BUTTON_DPAD_DOWN: return Gamepad::DOWN;
        case SDL_CONTROLLER_BUTTON_DPAD_LEFT: return Gamepad::LEFT;
        case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: return Gamepad::RIGHT;
        default: return -1;
    }
}

void trigger(Gamepad::Button button, float value) {
    static bool on[2];  // the platform thread's
    bool& now = on[button == Gamepad::RT];
    now = value >= (now ? TRIGGER_OFF : TRIGGER_ON);
    set(button, now);
}

void axis(int which, float value) {
    std::lock_guard<std::mutex> l(g_lock);
    g_axes[which] = value;
    if (std::fabs(value) > 0.5f) use();
}

void count() {
    std::lock_guard<std::mutex> l(g_lock);
    g_connected = !g_open.empty();
}

Gamepad::Stick stick(int first) {
    std::lock_guard<std::mutex> l(g_lock);
    return Gamepad::shape(g_axes[first], g_axes[first + 1]);
}

} // namespace

Gamepad::Stick Gamepad::shape(float x, float y) {
    const float length = std::sqrt(x * x + y * y), DEAD = g_dead;
    Stick s = {0.0f, 0.0f};
    if (length <= DEAD) return s;
    const float wanted = std::min((length - DEAD) / (FULL - DEAD), 1.0f);
    s.x = x / length * wanted;
    s.y = y / length * wanted;
    return s;
}

const char* Gamepad::nameOf(Button button) { return (g_isPlayStation ? PLAYSTATION_NAMES : NAMES)[shown(button)]; }

void Gamepad::nameLikePlayStation(bool like) { g_isPlayStation = like; }

bool Gamepad::isPlayStation() { return g_isPlayStation; }

Gamepad::Button Gamepad::shown(Button button) {
    std::lock_guard<std::mutex> l(g_lock);
    return (Button)g_shown[button];
}

void Gamepad::assign(const int shown[BUTTONS]) {
    int does[BUTTONS];
    std::fill(does, does + BUTTONS, -1);
    for (int i = 0; i < BUTTONS; i++) {
        const int s = shown[i];
        if (s < 0 || s >= BUTTONS || does[s] != -1 || (!movable((Button)i) && s != i)) return;
        does[s] = i;
    }
    std::lock_guard<std::mutex> l(g_lock);
    if (std::equal(shown, shown + BUTTONS, g_shown)) return;
    std::copy(shown, shown + BUTTONS, g_shown);
    std::copy(does, does + BUTTONS, g_does);
    std::fill(g_held, g_held + BUTTONS, false);  // let go of as something else
}

void Gamepad::deadZone(float part) { g_dead = part; }

void Gamepad::rumble(float strength, int ms) {
    const Uint16 power = (Uint16)(std::max(0.0f, std::min(strength, 1.0f)) * 65535.0f);
    std::lock_guard<std::mutex> l(g_openLock);
    for (SDL_GameController* c : g_open) SDL_GameControllerRumble(c, power, power, (Uint32)ms);
}

bool Gamepad::connected() {
    std::lock_guard<std::mutex> l(g_lock);
    return g_connected;
}

bool Gamepad::inUse() {
    std::lock_guard<std::mutex> l(g_lock);
    return g_inUse;
}

bool Gamepad::held(Button button) {
    std::lock_guard<std::mutex> l(g_lock);
    return g_held[button];
}

bool Gamepad::next(Button& button) {
    std::lock_guard<std::mutex> l(g_lock);
    if (g_pressed.empty()) return false;
    button = g_pressed.front();
    g_pressed.pop_front();
    return true;
}

Gamepad::Stick Gamepad::leftStick() { return stick(0); }

Gamepad::Stick Gamepad::rightStick() { return stick(2); }

void Gamepad::init() {
    // the ones already there are reported as added
    if (SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER) != 0) std::fprintf(stderr, "platform: no game controllers: %s\n", SDL_GetError());
}

void Gamepad::handle(const SDL_Event& e) {
    switch (e.type) {
        case SDL_CONTROLLERDEVICEADDED:
            if (SDL_GameController* c = SDL_GameControllerOpen(e.cdevice.which)) {
                if (std::find(g_open.begin(), g_open.end(), c) != g_open.end()) {  // SDL counts the opens
                    SDL_GameControllerClose(c);
                    return;
                }
                {
                    std::lock_guard<std::mutex> l(g_openLock);
                    g_open.push_back(c);
                }
                count();
                const char* name = SDL_GameControllerName(c);
                std::printf("platform: controller connected: %s\n", name ? name : "unknown");
                std::fflush(stdout);
            }
            return;
        case SDL_CONTROLLERDEVICEREMOVED:
            for (size_t i = 0; i < g_open.size(); i++) {
                if (SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(g_open[i])) != e.cdevice.which) continue;
                {
                    std::lock_guard<std::mutex> l(g_openLock);
                    SDL_GameControllerClose(g_open[i]);
                    g_open.erase(g_open.begin() + i);
                }
                count();
                release();  // what it held
                std::printf("platform: controller disconnected\n");
                std::fflush(stdout);
                return;
            }
            return;
        case SDL_CONTROLLERBUTTONDOWN:
        case SDL_CONTROLLERBUTTONUP: {
            const int button = buttonOf(e.cbutton.button);
            if (button != -1) set((Button)button, e.type == SDL_CONTROLLERBUTTONDOWN);
            return;
        }
        case SDL_CONTROLLERAXISMOTION: {
            const float value = std::max(-1.0f, e.caxis.value / 32767.0f);
            switch (e.caxis.axis) {
                case SDL_CONTROLLER_AXIS_LEFTX: axis(0, value); return;
                case SDL_CONTROLLER_AXIS_LEFTY: axis(1, -value); return;
                case SDL_CONTROLLER_AXIS_RIGHTX: axis(2, value); return;
                case SDL_CONTROLLER_AXIS_RIGHTY: axis(3, -value); return;
                case SDL_CONTROLLER_AXIS_TRIGGERLEFT: trigger(LT, value); return;
                case SDL_CONTROLLER_AXIS_TRIGGERRIGHT: trigger(RT, value); return;
                default: return;
            }
        }
        case SDL_KEYDOWN:
        case SDL_MOUSEBUTTONDOWN:
        case SDL_MOUSEWHEEL: {
            std::lock_guard<std::mutex> l(g_lock);
            g_inUse = false;
            return;
        }
        case SDL_MOUSEMOTION: {
            std::lock_guard<std::mutex> l(g_lock);
            if (!g_mouseSeen) {
                g_mouseSeen = true;
                g_mouseX = e.motion.x;
                g_mouseY = e.motion.y;
            }
            if (std::abs(e.motion.x - g_mouseX) + std::abs(e.motion.y - g_mouseY) >= MOUSE_MOVED) g_inUse = false;
            return;
        }
        case SDL_WINDOWEVENT:
            if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) release();  // it won't hear of the releases
            return;
        default:
            return;
    }
}

bool Gamepad::press(const std::string& name, bool down) {
    for (int i = 0; i < BUTTONS; i++) {
        if (SDL_strcasecmp(name.c_str(), NAMES[i]) != 0) continue;
        set((Button)i, down);
        return true;
    }
    return false;
}

bool Gamepad::move(const std::string& name, float x, float y) {
    if (name != "left" && name != "right") return false;
    const int first = name == "left" ? 0 : 2;
    axis(first, x);
    axis(first + 1, y);
    return true;
}

} // namespace platform
