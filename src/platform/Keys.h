#ifndef RT4_PLATFORM_KEYS_H
#define RT4_PLATFORM_KEYS_H

#include <SDL.h>

namespace platform {

// The number that the game and its scripts know a key by; -1 for one they don't know.
int gameKey(SDL_Keycode key);

} // namespace platform

#endif
