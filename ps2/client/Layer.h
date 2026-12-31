#ifndef RT4_PS2_CLIENT_LAYER_H
#define RT4_PS2_CLIENT_LAYER_H

#include <cstdint>

#include "platform/Window.h"

namespace layer {
extern int64_t now;                                    // the clock, which only main.cpp and waiting move
extern void (*whenIdle)();                             // around each of the client's frames
extern void (*whenShown)(const int* pixels, int width, int height);
extern platform::WindowListener* listener;             // takes the input
[[noreturn]] void finish(int code);                    // main.cpp's
}

#endif
