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
const struct { int key; char letter; int arrow; } LETTERS[] = {{Keyboard::KEY_W, 'w', Keyboard::KEY_UP}, {Keyboard::KEY_A, 'a', Keyboard::KEY_LEFT}, {Keyboard::KEY_S, 's', Keyboard::KEY_DOWN}, {Keyboard::KEY_D, 'd', Keyboard::KEY_RIGHT}};

} // namespace

struct Keyboard::Hidden {
    std::mutex lock;
    std::vector<Change> changes;
    bool isReleased = false;  // all of them; the next changes count again after loop
    std::deque<Typed> coming, typed;  // for the next cycle, and in this one
    bool isArrow[4] = {};  // which of LETTERS are held as an arrow key: until they are released, whatever happens meanwhile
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
    for (int i = 0; i < 4; i++) {
        if (key != LETTERS[i].key || !(lettersTurn || my.isArrow[i])) continue;
        my.isArrow[i] = true;
        key = LETTERS[i].arrow;
        break;
    }
    change(my, key, true);
    if (key >= 0) add(my, key, -1);
}

void Keyboard::release(int key) {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    idleLoops = 0;
    for (int i = 0; i < 4; i++) {
        if (key != LETTERS[i].key || !my.isArrow[i]) continue;
        my.isArrow[i] = false;
        key = LETTERS[i].arrow;
        break;
    }
    change(my, key, false);
}

void Keyboard::releaseAll() {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    my.isReleased = true;
    std::fill(my.isArrow, my.isArrow + 4, false);
}

void Keyboard::typeLetter(int c) {
    Hidden& my = *hidden;
    if (c == 0x20AC) c = 128;  // the euro sign, where Windows-1252 has it
    std::lock_guard<std::mutex> lock(my.lock);
    for (int i = 0; i < 4; i++) if (my.isArrow[i] && (c == LETTERS[i].letter || c == LETTERS[i].letter - 'a' + 'A')) return;
    if (c > 0 && c < 256) add(my, -1, c);
}

void Keyboard::type(int code, int c) {
    Hidden& my = *hidden;
    std::lock_guard<std::mutex> lock(my.lock);
    idleLoops = 0;
    add(my, code, c);
}

} // namespace rt4
