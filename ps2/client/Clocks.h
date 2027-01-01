// How long the parts of the client take. Each moment counts for the innermost part that runs, so together they are everything.
#ifndef RT4_PS2_CLIENT_CLOCKS_H
#define RT4_PS2_CLIENT_CLOCKS_H

#include <cstdint>

namespace clocks {

enum Part {
    STEP, PACKETS, PLAYERS, NPCS, SCRIPTS,                             // of the game's steps, 50 each second
    FRAME, HUD, MINIMAP, SCENE, MODELS, POSING, TRIANGLES, CHAIN, WAITING,  // of each picture
    PARTS
};
enum Phase { START, QUIET, CROWD, FIGHT, PHASES };

struct Times {
    uint64_t parts[PARTS];
    uint32_t steps, frames, worstStep, worstFrame, calls[PARTS];
};
extern Times all[PHASES];
extern Phase phase;

Part current();
uint32_t ticks();
uint32_t ticksPerMillisecond();
void restart();  // what was since the last moment counts for nothing

class Scope {
public:
    explicit Scope(Part part);
    ~Scope();

private:
    const Part before_;
    const uint32_t start_;
    const Part part_;
};

} // namespace clocks

#endif
