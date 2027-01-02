#ifndef RT4_KEYBOARD_H
#define RT4_KEYBOARD_H

#include <memory>
#include <atomic>

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Keyboard {
public:
    Keyboard();
    ~Keyboard();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Keyboard.cpp knows

    // The game's numbers of some keys (platform/Keys.h has them all)
    enum Key { KEY_SHIFT = 81, KEY_CTRL = 82, KEY_ENTER = 84, KEY_BACK_SPACE = 85, KEY_ALT = 86, KEY_W = 33, KEY_A = 48, KEY_S = 49, KEY_D = 50, KEY_LEFT = 96, KEY_RIGHT = 97, KEY_UP = 98, KEY_DOWN = 99 };

    // For the game, which takes what has come in once each cycle, with loop
    void loop();
    UniqueArray<bool> pressedKeys = UniqueArray<bool>(112);  // by number
    bool nextKey();  // to the next that was typed this cycle; false if there is no more
    int keyCode = 0;  // its number, or -1 for a letter
    int keyChar = 0;  // the letter, or -1
    std::atomic<bool> lettersTurn{false};  // W, A, S and D are arrow keys, and aren't typed (CameraKeys)
    std::atomic<int> idleLoops{0};  // since a key was used

    // For the window
    void press(int key);  // -1 for one the game doesn't know
    void release(int key);
    void releaseAll();
    void typeLetter(int c);  // in UTF-16
    void type(int code, int c);  // as they come out of nextKey
};

} // namespace rt4

#endif
