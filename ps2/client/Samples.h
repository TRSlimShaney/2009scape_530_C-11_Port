// What the processor is busy with: a timer looks about a thousand times a second at which function runs. Only on the
// PlayStation 2, where build.sh gives the names of the functions.
#ifndef RT4_PS2_CLIENT_SAMPLES_H
#define RT4_PS2_CLIENT_SAMPLES_H

#include <cstdint>

#include "Clocks.h"

namespace samples {

struct Function {
    uint32_t at;  // where it begins; in order
    const char* name;
};

enum Group { SCENE, MODELS, HUD, MINIMAP, CHAIN, SLOW, STEPS, GROUPS };  // SLOW: whatever ran in a picture that took very long

void start();              // the timer, and the television's pictures
const char* source();      // how the functions are found, which start() tries out
uint32_t televised();      // the television's pictures since start
void take(uint32_t at);    // one sample: this address runs
extern void (*whenTimer)();  // is called each time, out of the interrupt
void begin();              // of a picture
void end(bool isCounted, bool isSlow);  // of it: its samples are counted then
int total(Group group);
int lost();
struct Share {
    const char* name;
    int count;
};
Share most(Group group, int place);  // the function with the most samples, or the one at that place after it; asks with rising places

} // namespace samples

#endif
