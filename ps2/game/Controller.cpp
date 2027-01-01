// platform/Gamepad.h for the console's own controllers. A thread of its own reads them for each of the television's pictures, so
// that no press is missed while the client takes longer.
#include "Controller.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

#include <libpad.h>

#include "Ticks.h"
#include "platform/Gamepad.h"

namespace platform {

namespace {

const float FULL = 0.95f;  // of a stick's way
const char* const NAMES[Gamepad::BUTTONS] = {"Cross", "Circle", "Square", "Triangle", "Select", "Start", "L3", "R3", "L1", "R1", "Up", "Down", "Left", "Right", "L2", "R2"};
const uint16_t BITS[Gamepad::BUTTONS] = {PAD_CROSS, PAD_CIRCLE, PAD_SQUARE, PAD_TRIANGLE, PAD_SELECT, PAD_START, PAD_L3, PAD_R3, PAD_L1, PAD_R1, PAD_UP, PAD_DOWN, PAD_LEFT, PAD_RIGHT, PAD_L2, PAD_R2};

// Written by the thread, and read by the game. Each is one word or less.
struct Port {
    alignas(64) char memory[256];
    bool isOpen = false;
    int step = 0;  // of setting it up
    volatile uint32_t held = 0;
    volatile float axes[4] = {0, 0, 0, 0};  // left x, y, right x, y; up positive
    bool canRumble = false;
    int rumbled = -1;
};
Port s_ports[2];
volatile uint8_t s_presses[64];
volatile uint32_t s_pressed = 0;  // so many are written there
uint32_t s_taken = 0;
volatile bool s_isConnected = false;
volatile int s_rumble = 0;            // how strong, and for how many pictures more
volatile int s_rumblesFor = 0;
float s_dead = 0.2f;
volatile int s_does[Gamepad::BUTTONS] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};  // a button on the controller -> what for
int s_shown[Gamepad::BUTTONS] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};         // and back

float axisOf(uint8_t value) { return std::max(-1.0f, std::min(1.0f, ((float)value - 127.5f) / 127.5f)); }

// The sticks only work when the controller is told to send them.
void setUp(int number, Port& port) {
    if (padGetReqState(number, 0) == PAD_RSTAT_BUSY) return;
    switch (port.step) {
        case 0: {
            bool hasSticks = false;
            const int modes = padInfoMode(number, 0, PAD_MODETABLE, -1);
            for (int i = 0; i < modes; i++) hasSticks |= padInfoMode(number, 0, PAD_MODETABLE, i) == PAD_TYPE_DUALSHOCK;
            if (hasSticks) padSetMainMode(number, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);
            port.step = hasSticks ? 1 : 3;
            break;
        }
        case 1:
            port.canRumble = padInfoAct(number, 0, -1, 0) != 0;
            port.step = 2;
            break;
        case 2:
            if (port.canRumble) {
                const char motors[6] = {0, 1, (char)0xFF, (char)0xFF, (char)0xFF, (char)0xFF};
                padSetActAlign(number, 0, motors);
            }
            port.step = 3;
            break;
        default: break;
    }
}

void read(int number, Port& port) {
    const int state = padGetState(number, 0);
    if (state != PAD_STATE_STABLE && state != PAD_STATE_FINDCTP1) {
        if (state == PAD_STATE_DISCONN) {
            port.step = 0;
            port.held = 0;
            for (volatile float& axis : port.axes) axis = 0;
            port.rumbled = -1;
        }
        return;
    }
    if (port.step < 3) setUp(number, port);
    padButtonStatus now;
    std::memset(&now, 0, sizeof now);
    if (padRead(number, 0, &now) == 0) return;
    const uint32_t held = 0xFFFF ^ now.btns;
    for (int i = 0; i < Gamepad::BUTTONS; i++) {
        if ((held & BITS[i]) == 0 || (port.held & BITS[i]) != 0) continue;
        s_presses[s_pressed % sizeof s_presses] = (uint8_t)s_does[i];
        s_pressed = s_pressed + 1;
    }
    port.held = held;
    const bool hasSticks = now.mode >> 4 == PAD_TYPE_DUALSHOCK || now.mode >> 4 == PAD_TYPE_ANALOG;
    port.axes[0] = hasSticks ? axisOf(now.ljoy_h) : 0;
    port.axes[1] = hasSticks ? -axisOf(now.ljoy_v) : 0;
    port.axes[2] = hasSticks ? axisOf(now.rjoy_h) : 0;
    port.axes[3] = hasSticks ? -axisOf(now.rjoy_v) : 0;
    const int strength = s_rumblesFor > 0 ? s_rumble : 0;
    if (port.canRumble && port.step == 3 && strength != port.rumbled) {
        const char motors[6] = {(char)(strength > 128), (char)strength, 0, 0, 0, 0};
        if (padSetActDirect(number, 0, motors) != 0) port.rumbled = strength;
    }
}

void run() {
    for (;;) {
        ticks::wait(ticks::EVERY_PICTURE);
        bool isConnected = false;
        for (int i = 0; i < 2; i++) {
            if (!s_ports[i].isOpen) continue;
            read(i, s_ports[i]);
            isConnected |= s_ports[i].step == 3;
        }
        if (s_rumblesFor > 0) s_rumblesFor = s_rumblesFor - 1;
        s_isConnected = isConnected;
    }
}

Gamepad::Stick stick(int first) {
    float x = 0, y = 0;
    for (const Port& port : s_ports) {
        if (std::fabs(port.axes[first]) + std::fabs(port.axes[first + 1]) <= std::fabs(x) + std::fabs(y)) continue;
        x = port.axes[first];
        y = port.axes[first + 1];
    }
    return Gamepad::shape(x, y);
}

} // namespace

bool Gamepad::connected() { return s_isConnected; }
bool Gamepad::inUse() { return true; }  // there is nothing else
const char* Gamepad::nameOf(Button button) { return NAMES[shown(button)]; }
void Gamepad::nameLikePlayStation(bool) {}
bool Gamepad::isPlayStation() { return true; }
Gamepad::Button Gamepad::shown(Button button) { return (Button)s_shown[button]; }
void Gamepad::deadZone(float part) { s_dead = part; }

void Gamepad::assign(const int shown[BUTTONS]) {
    int does[BUTTONS];
    std::fill(does, does + BUTTONS, -1);
    for (int i = 0; i < BUTTONS; i++) {
        const int s = shown[i];
        if (s < 0 || s >= BUTTONS || does[s] != -1 || (!movable((Button)i) && s != i)) return;
        does[s] = i;
    }
    for (int i = 0; i < BUTTONS; i++) {
        s_shown[i] = shown[i];
        s_does[i] = does[i];
    }
}

void Gamepad::rumble(float strength, int ms) {
    s_rumble = (int)(std::max(0.0f, std::min(strength, 1.0f)) * 255);
    s_rumblesFor = ms * 60 / 1000 + 1;
}

bool Gamepad::held(Button button) {
    const uint16_t bit = BITS[s_shown[button]];
    return ((s_ports[0].held | s_ports[1].held) & bit) != 0;
}

bool Gamepad::next(Button& button) {
    const uint32_t pressed = s_pressed;
    if (pressed - s_taken > sizeof s_presses) s_taken = pressed - (uint32_t)sizeof s_presses;  // nobody asked for long
    if (s_taken == pressed) return false;
    button = (Button)s_presses[s_taken++ % sizeof s_presses];
    return true;
}

Gamepad::Stick Gamepad::shape(float x, float y) {
    const float length = std::sqrt(x * x + y * y);
    Stick s = {0.0f, 0.0f};
    if (length <= s_dead) return s;
    const float wanted = std::min((length - s_dead) / (FULL - s_dead), 1.0f);
    s.x = x / length * wanted;
    s.y = y / length * wanted;
    return s;
}

Gamepad::Stick Gamepad::leftStick() { return stick(0); }
Gamepad::Stick Gamepad::rightStick() { return stick(2); }

} // namespace platform

namespace controller {

void start() {
    for (int i = 0; i < 2; i++) platform::s_ports[i].isOpen = padPortOpen(i, 0, platform::s_ports[i].memory) != 0;  // padInit is done with the module
    ticks::startThread(platform::run, 16 * 1024, ticks::CONTROLLER_PRIORITY);
}

} // namespace controller
