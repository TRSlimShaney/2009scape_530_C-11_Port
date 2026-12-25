// See PadControls.h.
#include "rt4/PadControls.h"

#include <algorithm>
#include <cmath>
#include "platform/Gamepad.h"
#include "platform/Overlay.h"
#include "rt4/Camera.h"
#include "rt4/Mouse.h"
#include "rt4/Protocol.h"
#include "rt4/client.h"

namespace rt4 {

namespace {

using platform::Gamepad;
using platform::Overlay;

// The camera's units a second with the stick all the way: 2048 to a turn. The arrow keys turn it by 576
// and tilt it by 324. They move the camera, to the right for the right one; the stick moves the view, as
// controllers do.
const double TURN = 900.0, TILT = 450.0;
const double REPEAT_AFTER = 0.4, REPEAT_EVERY = 0.12;  // seconds, for a direction held in the menu

int s_direction = -1;  // the Overlay::Key held
double s_repeatIn = 0.0;

const struct { Gamepad::Button button; Overlay::Key key; } DPAD[] = {
    {Gamepad::UP, Overlay::UP}, {Gamepad::DOWN, Overlay::DOWN}, {Gamepad::LEFT, Overlay::LEFT}, {Gamepad::RIGHT, Overlay::RIGHT}};

// The direction held on the D-pad or the left stick, as the menu's key; -1 for none. Of two on the D-pad,
// the one it already was.
int direction() {
    int held = -1;
    for (const auto& d : DPAD)
        if (Gamepad::held(d.button) && (held == -1 || d.key == s_direction)) held = d.key;
    if (held != -1) return held;
    const Gamepad::Stick s = Gamepad::leftStick();
    if (std::max(std::fabs(s.x), std::fabs(s.y)) < 0.5f) return -1;
    if (std::fabs(s.y) >= std::fabs(s.x)) return s.y > 0 ? Overlay::UP : Overlay::DOWN;
    return s.x > 0 ? Overlay::RIGHT : Overlay::LEFT;
}

void menuDirections(double seconds) {
    const int now = direction();
    if (now != s_direction) {
        s_direction = now;
        s_repeatIn = REPEAT_AFTER;
        if (now != -1) Overlay::press((Overlay::Key)now);
    } else if (now != -1 && (s_repeatIn -= seconds) <= 0) {
        s_repeatIn += REPEAT_EVERY;
        Overlay::press((Overlay::Key)now);
    }
}

void menuButton(Gamepad::Button button) {
    if (button == Gamepad::A) Overlay::press(Overlay::ENTER);
    if (button == Gamepad::B) Overlay::press(Overlay::BACK);
    // by the press, not by what is held at each frame: two quick ones can both fall between frames
    for (const auto& d : DPAD) {
        if (button != d.button) continue;
        Overlay::press(d.key);
        s_direction = d.key;
        s_repeatIn = REPEAT_AFTER;
    }
}

// Slow for a small push, for aiming, and as fast as it goes at the end.
double curve(float v) { return v * std::fabs(v); }

void camera(double seconds) {
    const Gamepad::Stick s = Gamepad::rightStick();
    if (s.x == 0.0f && s.y == 0.0f) return;
    Camera::yawTarget -= curve(s.x) * TURN * seconds;
    Camera::pitchTarget -= curve(s.y) * TILT * seconds;  // up looks up, which is from lower down
    Camera::clampCameraAngle();
    Protocol::cameraPositionChanged = true;
}

} // namespace

void PadControls::frame(double seconds) {
    seconds = std::min(seconds, 0.1);  // after a long wait
    // at play, and with the camera the player's own rather than a scene's
    const bool playing = client::gameState == 30, ownCamera = playing && Camera::cameraType == 1;
    bool used = false;
    Gamepad::Button button;
    while (Gamepad::next(button)) {
        used = true;
        if (button == Gamepad::MENU) Overlay::toggle();
        else if (Overlay::isOpen()) menuButton(button);
        else if (button == Gamepad::RS && ownCamera) {
            Camera::yawTarget = 0.0;  // north
            Protocol::cameraPositionChanged = true;
        }
    }
    if (Overlay::isOpen()) {
        menuDirections(seconds);
    } else {
        // one still held as the menu opens isn't meant for it
        s_direction = direction();
        s_repeatIn = REPEAT_AFTER;
        if (ownCamera) camera(seconds);
    }
    const Gamepad::Stick left = Gamepad::leftStick(), right = Gamepad::rightStick();
    used = used || left.x != 0.0f || left.y != 0.0f || right.x != 0.0f || right.y != 0.0f;
    if (used && Mouse::instance != nullptr) Mouse::setIdleLoops(0);  // or the server logs the player out
}

} // namespace rt4
