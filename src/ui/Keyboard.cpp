#include "ui/Keyboard.h"

#include <algorithm>
#include <deque>
#include <mutex>
#include <vector>

namespace rt4 {

namespace {

struct Typed { int code, c; };
struct Change {
    int key;
    bool isPressed;
};
const size_t MOST = 127;  // that wait

} // namespace

struct Keyboard::Hidden {
    std::mutex lock;
    std::vector<Change> changes;
    bool isReleased = false;  // all of them; the next changes count again after loop
    std::deque<Typed> coming, typed;  // for the next cycle, and in this one
};

namespace {

typedef Keyboard::Hidden Hidden;

void change(Hidden& my, int key, bool isPressed) {
    if (key < 0 || my.isReleased) return;
    my.changes.push_back(Change{key, isPressed});
    my.isReleased = my.changes.size() > MOST;
}

void add(Hidden& my, int code, int c) {
    if (my.coming.size() + my.typed.size() < MOST) my.coming.push_back(Typed{code, c});
}

} // namespace

Keyboard::Keyboard() : hidden(new Hidden()) {}
Keyboard::~Keyboard() = default;

void Keyboard::loop() {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    idleLoops++;
    if (my.isReleased) std::fill(pressedKeys.begin(), pressedKeys.end(), false);
    else for (const Change& one : my.changes) pressedKeys.at(one.key) = one.isPressed;
    my.changes.clear();
    my.isReleased = false;
    my.typed.swap(my.coming);
    my.coming.clear();
}

bool Keyboard::nextKey() {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    if (my.typed.empty()) return false;
    keyCode = my.typed.front().code;
    keyChar = my.typed.front().c;
    my.typed.pop_front();
    return true;
}

void Keyboard::press(int key) {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    idleLoops = 0;
    change(my, key, true);
    if (key >= 0) add(my, key, -1);
}

void Keyboard::release(int key) {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    idleLoops = 0;
    change(my, key, false);
}

void Keyboard::releaseAll() {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    my.isReleased = true;
}

void Keyboard::typeLetter(int c) {
    Hidden& my = *hidden;
    if (c == 0x20AC) c = 128;  // the euro sign, where Windows-1252 has it
    std::lock_guard<std::mutex> lock(my.lock);
    if (c > 0 && c < 256) add(my, -1, c);
}

void Keyboard::type(int code, int c) {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    idleLoops = 0;
    add(my, code, c);
}

} // namespace rt4
