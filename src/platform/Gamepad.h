// Game controllers, by SDL2. Not in the original. Any that are connected work, at any time, as one: the state is
// what was last pressed or moved on any of them. While the window doesn't have the focus SDL reports nothing.
//
// What the buttons do is rt4/PadControls.h's.
#ifndef RT4_PLATFORM_GAMEPAD_H
#define RT4_PLATFORM_GAMEPAD_H

#include <string>

union SDL_Event;

namespace platform {

class Gamepad {
public:
    // By their Xbox names. LT and RT are the triggers, pulled halfway; LS and RS the sticks, clicked.
    enum Button { A, B, X, Y, VIEW, MENU, LS, RS, LB, RB, UP, DOWN, LEFT, RIGHT, LT, RT, BUTTONS };
    struct Stick { float x, y; };  // right and up positive; no longer than 1, and 0 inside the dead zone

    static bool connected();
    // Buttons can stand in for each other: everywhere else a Button is what it does, by the name of the one that
    // does it to begin with, and shown() is the one on the controller for that. Menu and the D-pad stay.
    static bool movable(Button button) { return button != MENU && (button < UP || button > RIGHT); }
    static void assign(const int shown[BUTTONS]);  // each movable one once, or nothing changes
    static Button shown(Button button);
    static const char* nameOf(Button button);  // as on the controller
    static void nameLikePlayStation(bool like);  // before the client starts: Cross, L1 and so on in place of the Xbox's
    static bool isPlayStation();
    static void deadZone(float part);  // of a stick's way
    static void rumble(float strength, int ms);  // of any connected that can
    // Whether a controller was used last, rather than the keyboard or the mouse: for which to name in hints.
    static bool inUse();
    static bool held(Button button);
    // The next press since the last call, for the game's thread. False when there is none.
    static bool next(Button& button);
    static Stick leftStick();
    static Stick rightStick();

    // For Platform.cpp, on its thread.
    static void init();
    static void handle(const SDL_Event& e);
    // As if it was pressed or moved: the test commands. False for no such name ("A", "LT"; "left", "right").
    static bool press(const std::string& name, bool down);
    static bool move(const std::string& name, float x, float y);

    static Stick shape(float x, float y);  // a stick's raw place without the dead zone
};

} // namespace platform

#endif
