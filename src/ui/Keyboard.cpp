#include "ui/Keyboard.h"

#include <algorithm>
#include <deque>
#include <mutex>
#include <vector>

namespace rt4 {

UniqueArray<bool> Keyboard::pressedKeys(112);
int Keyboard::keyCode = 0;
int Keyboard::keyChar = 0;
std::atomic<int> Keyboard::idleLoops(0);

namespace {

struct Typed { int code, c; };
struct Change {
    int key;
    bool isPressed;
};
const size_t MOST = 127;  // that wait

std::mutex s_lock;
std::vector<Change> s_changes;
bool s_isReleased = false;  // all of them; the next changes count again after loop
std::deque<Typed> s_coming, s_typed;  // for the next cycle, and in this one

void change(int key, bool isPressed) {
    if (key < 0 || s_isReleased) return;
    s_changes.push_back(Change{key, isPressed});
    s_isReleased = s_changes.size() > MOST;
}

void add(int code, int c) {
    if (s_coming.size() + s_typed.size() < MOST) s_coming.push_back(Typed{code, c});
}

} // namespace

void Keyboard::loop() {
    std::lock_guard<std::mutex> lock(s_lock);
    idleLoops++;
    if (s_isReleased) std::fill(pressedKeys.begin(), pressedKeys.end(), false);
    else for (const Change& one : s_changes) pressedKeys.at(one.key) = one.isPressed;
    s_changes.clear();
    s_isReleased = false;
    s_typed.swap(s_coming);
    s_coming.clear();
}

bool Keyboard::nextKey() {
    std::lock_guard<std::mutex> lock(s_lock);
    if (s_typed.empty()) return false;
    keyCode = s_typed.front().code;
    keyChar = s_typed.front().c;
    s_typed.pop_front();
    return true;
}

void Keyboard::press(int key) {
    std::lock_guard<std::mutex> lock(s_lock);
    idleLoops = 0;
    change(key, true);
    if (key >= 0) add(key, -1);
}

void Keyboard::release(int key) {
    std::lock_guard<std::mutex> lock(s_lock);
    idleLoops = 0;
    change(key, false);
}

void Keyboard::releaseAll() {
    std::lock_guard<std::mutex> lock(s_lock);
    s_isReleased = true;
}

void Keyboard::typeLetter(int c) {
    if (c == 0x20AC) c = 128;  // the euro sign, where Windows-1252 has it
    std::lock_guard<std::mutex> lock(s_lock);
    if (c > 0 && c < 256) add(-1, c);
}

void Keyboard::type(int code, int c) {
    std::lock_guard<std::mutex> lock(s_lock);
    idleLoops = 0;
    add(code, c);
}

} // namespace rt4
