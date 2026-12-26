#ifndef RT4_MOUSE_H
#define RT4_MOUSE_H

#include <atomic>
#include <cstdint>

namespace rt4 {

// Places are on the canvas, and -1, -1 when the mouse isn't there. Buttons: 0 for none, 1 left, 2 right.
class Mouse {
public:
    // For the game, which takes what has come in once each cycle, with loop
    static void loop();
    static int lastMouseX, lastMouseY;
    static int pressedButton;  // that is held
    static int clickButton, clickX, clickY;  // the click since the last cycle
    static int64_t clickTime;
    static int64_t prevClickTime;  // for the server
    static int wheelRotation;  // in this cycle, down positive
    static std::atomic<int> idleLoops;  // since it was used

    // For the window and the controller
    static std::atomic<int> currentMouseX, currentMouseY;
    static void moveTo(int x, int y);
    static void click(int button);  // where it is
    static void hold(int button);
    static void letGo();
    static void turnWheel(int by);
};

} // namespace rt4

#endif
