#include "platform/Keys.h"

namespace platform {

int gameKey(SDL_Keycode key) {
    if (key >= SDLK_a && key <= SDLK_z) {
        static const int LETTERS[] = {48, 68, 66, 50, 34, 51, 52, 53, 39, 54, 55, 56, 70, 69, 40, 41, 32, 35, 49, 36, 38, 67, 33, 65, 37, 64};
        return LETTERS[key - SDLK_a];
    }
    if (key >= SDLK_1 && key <= SDLK_9) return 16 + (key - SDLK_1);
    if (key >= SDLK_F1 && key <= SDLK_F12) return 1 + (key - SDLK_F1);
    switch (key) {
    case SDLK_ESCAPE: return 13;
    case SDLK_0: return 25;
    case SDLK_MINUS: return 26;
    case SDLK_EQUALS: return 27;
    case SDLK_BACKQUOTE: return 28;
    case SDLK_LEFTBRACKET: return 42;
    case SDLK_RIGHTBRACKET: return 43;
    case SDLK_SEMICOLON: return 57;
    case SDLK_QUOTE: return 58;
    case SDLK_HASH: return 59;
    case SDLK_COMMA: return 71;
    case SDLK_PERIOD: return 72;
    case SDLK_SLASH: return 73;
    case SDLK_BACKSLASH: return 74;
    case SDLK_TAB: return 80;
    case SDLK_LSHIFT: case SDLK_RSHIFT: return 81;
    case SDLK_LCTRL: case SDLK_RCTRL: return 82;
    case SDLK_SPACE: return 83;
    case SDLK_RETURN: case SDLK_KP_ENTER: return 84;
    case SDLK_BACKSPACE: return 85;
    case SDLK_LALT: case SDLK_RALT: return 86;
    case SDLK_KP_PLUS: return 87;
    case SDLK_KP_MINUS: return 88;
    case SDLK_KP_MULTIPLY: return 89;
    case SDLK_KP_DIVIDE: return 90;
    case SDLK_LEFT: return 96;
    case SDLK_RIGHT: return 97;
    case SDLK_UP: return 98;
    case SDLK_DOWN: return 99;
    case SDLK_INSERT: return 100;
    case SDLK_DELETE: return 101;
    case SDLK_HOME: return 102;
    case SDLK_END: return 103;
    case SDLK_PAGEUP: return 104;
    case SDLK_PAGEDOWN: return 105;
    default: return -1;
    }
}

} // namespace platform
