#ifndef RT4_MOUSE_H
#define RT4_MOUSE_H

#include <memory>
#include <atomic>
#include <cstdint>

namespace rt4 {

// Places are on the canvas, and -1, -1 when the mouse isn't there. Buttons: 0 for none, 1 left, 2 right.
class Mouse {
public:
    Mouse();
    ~Mouse();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Mouse.cpp knows

    // For the game, which takes what has come in once each cycle, with loop
    void loop();
    int lastMouseX = 0, lastMouseY = 0;
    int pressedButton = 0;  // that is held
    int clickButton = 0, clickX = 0, clickY = 0;  // the click since the last cycle
    int64_t clickTime = 0;
    int64_t prevClickTime = 0;  // for the server
    int wheelRotation = 0;  // in this cycle, down positive
    std::atomic<int> idleLoops{0};  // since it was used

    // For the window and the controller
    std::atomic<int> currentMouseX{-1}, currentMouseY{-1};
    void moveTo(int x, int y);
    void click(int button);  // where it is
    void hold(int button);
    void letGo();
    void turnWheel(int by);
};

} // namespace rt4

#endif
