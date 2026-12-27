#include "ui/Mouse.h"

#include <mutex>

#include "core/MonotonicClock.h"

namespace rt4 {

namespace {

struct Click {
    int button, x, y;
    int64_t time;
};

} // namespace

struct Mouse::Hidden {
    std::mutex lock;
    int held = 0;
    Click click = {0, 0, 0, 0};
    int wheel = 0;
};

namespace {

typedef Mouse::Hidden Hidden;

} // namespace

Mouse::Mouse() : hidden(new Hidden()) {}
Mouse::~Mouse() = default;

void Mouse::loop() {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    idleLoops++;
    lastMouseX = currentMouseX;
    lastMouseY = currentMouseY;
    pressedButton = my.held;
    clickButton = my.click.button;
    clickX = my.click.x;
    clickY = my.click.y;
    clickTime = my.click.time;
    my.click.button = 0;
    wheelRotation = my.wheel;
    my.wheel = 0;
}

void Mouse::moveTo(int x, int y) {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    currentMouseX = x;
    currentMouseY = y;
}

void Mouse::click(int button) {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    my.click.button = button;
    my.click.x = currentMouseX;
    my.click.y = currentMouseY;
    my.click.time = MonotonicClock::currentTimeMillis();
}

void Mouse::hold(int button) {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    my.held = button;
}

void Mouse::letGo() { hold(0); }

void Mouse::turnWheel(int by) {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    my.wheel += by;
}

} // namespace rt4
