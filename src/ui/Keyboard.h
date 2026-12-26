#ifndef RT4_KEYBOARD_H
#define RT4_KEYBOARD_H

#include <atomic>

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Keyboard {
public:
    // The game's numbers of some keys (platform/Keys.h has them all)
    enum Key { KEY_SHIFT = 81, KEY_CTRL = 82, KEY_ENTER = 84, KEY_BACK_SPACE = 85, KEY_ALT = 86, KEY_LEFT = 96, KEY_RIGHT = 97, KEY_UP = 98, KEY_DOWN = 99 };

    // For the game, which takes what has come in once each cycle, with loop
    static void loop();
    static UniqueArray<bool> pressedKeys;  // by number
    static bool nextKey();  // to the next that was typed this cycle; false if there is no more
    static int keyCode;  // its number, or -1 for a letter
    static int keyChar;  // the letter, or -1
    static std::atomic<int> idleLoops;  // since a key was used

    // For the window
    static void press(int key);  // -1 for one the game doesn't know
    static void release(int key);
    static void releaseAll();
    static void typeLetter(int c);  // in UTF-16
    static void type(int code, int c);  // as they come out of nextKey
};

} // namespace rt4

#endif
