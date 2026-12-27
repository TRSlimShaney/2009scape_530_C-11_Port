#include "ui/Mouse.h"

#include <mutex>

#include "core/MonotonicClock.h"

namespace rt4 {


namespace {

std::mutex s_lock;
int s_held = 0;
struct {
    int button, x, y;
    int64_t time;
} s_click = {0, 0, 0, 0};
int s_wheel = 0;

} // namespace

void Mouse::loop() {
    std::lock_guard<std::mutex> lock(s_lock);
    idleLoops++;
    lastMouseX = currentMouseX;
    lastMouseY = currentMouseY;
    pressedButton = s_held;
    clickButton = s_click.button;
    clickX = s_click.x;
    clickY = s_click.y;
    clickTime = s_click.time;
    s_click.button = 0;
    wheelRotation = s_wheel;
    s_wheel = 0;
}

void Mouse::moveTo(int x, int y) {
    std::lock_guard<std::mutex> lock(s_lock);
    currentMouseX = x;
    currentMouseY = y;
}

void Mouse::click(int button) {
    std::lock_guard<std::mutex> lock(s_lock);
    s_click.button = button;
    s_click.x = currentMouseX;
    s_click.y = currentMouseY;
    s_click.time = MonotonicClock::currentTimeMillis();
}

void Mouse::hold(int button) {
    std::lock_guard<std::mutex> lock(s_lock);
    s_held = button;
}

void Mouse::letGo() { hold(0); }

void Mouse::turnWheel(int by) {
    std::lock_guard<std::mutex> lock(s_lock);
    s_wheel += by;
}

} // namespace rt4
