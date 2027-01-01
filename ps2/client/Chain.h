// What the client sends to the graphics chip, all in one chain for the DMA controller: the scene by way of vector unit 1, and the
// interfaces past it. While one is drawn the next one is made, in the other half of the memory.
#ifndef RT4_PS2_CLIENT_CHAIN_H
#define RT4_PS2_CLIENT_CHAIN_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "ps2/Frame.h"

namespace rt4 {
class Client;
}

namespace chain {

enum { WIDTH = 512, HEIGHT = 448 };
// In the chip's memory, in pages of 2048 words
enum { PICTURE = 112, ATLAS = 2 * PICTURE, MAP = ATLAS + PICTURE, DEPTHS = MAP + 16, TEXTURES = DEPTHS + PICTURE, PAGES = 512 };
enum : size_t { ROOM = 900 << 10 };  // of each half

void reserve();  // the memory for it, before the rest is full of holes
void start(rt4::Client& client, const char* programs);  // the file with vu1.vsm's programs, on a PC
ps2::Programs programs();
ps2::Room& room();                 // what is made now goes there
int number();                      // how many were sent
uint32_t addressOf(const void* memory);

void direct(const uint64_t* words, int count);  // "count" times 128 bits for the chip, when it has all before
void send();                                    // what there is, and goes on with a new one
void finish(int page);                          // the same; the picture there is complete with it
void* take(size_t bytes);                       // memory that the controller can read, or null
void freeLater(void* memory);                   // when everything so far is drawn
void poll();                                    // shows a picture that is complete; also out of an interrupt

struct Counts {
    uint32_t sent = 0, split = 0;  // split: sent without being complete, as there was no more room
    size_t bytes = 0, most = 0;    // of the chains
};
extern Counts counts;

extern bool drawsAll;               // on a PC: or the models are only on every 16th picture, as they take so long there
int pixel(int page, int x, int y);  // on a PC: 0xRRGGBB

} // namespace chain

#endif
