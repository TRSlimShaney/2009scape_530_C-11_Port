// The graphics chip for the client's ChipPainter: the real one, or on a PC what stands for it. The picture is on the television
// as soon as it is complete.
#ifndef RT4_PS2_CLIENT_SCREEN_H
#define RT4_PS2_CLIENT_SCREEN_H

#include <cstdint>

namespace rt4 {
class ChipPainter;
class Client;
}

namespace screen {

enum { WIDTH = 512, HEIGHT = 448 };

rt4::ChipPainter& start(rt4::Client& client);
void turnOn();                // the television shows it from now on
extern bool hasScene;         // the software renderer drew it: it has to be copied. Otherwise it is black.
extern uint32_t words, most;  // sent in all pictures, and in the one with the most: of 128 bits
bool save(const char* path);  // on a PC

} // namespace screen

#endif
