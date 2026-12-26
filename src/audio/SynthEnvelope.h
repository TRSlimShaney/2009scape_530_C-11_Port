#ifndef RT4_SYNTHENVELOPE_H
#define RT4_SYNTHENVELOPE_H

#include <vector>

#include "core/Arithmetic.h"

namespace rt4 {

class Buffer;

// A level from 0 to 65535 that changes over the length of a sound, in a straight line from each
// point to the next. The envelope also tells which kind of wave to play, and between which
// frequencies (or for a gate, times) the level chooses.
class SynthEnvelope {
public:
    int form = 0;
    int low = 0, high = 0;

    void decode(Buffer& data);
    void decodePoints(Buffer& data);

    void reset();
    int next(int sampleCount);  // the level for the next sample of so many

private:
    struct Point {
        int time, level;
    };
    std::vector<Point> points_ = {{0, 0}, {65535, 65535}};
    size_t point_ = 0;   // the one it goes to
    int sample_ = 0;
    int pointSample_ = 0;
    Wrapping level_;  // here and in the slope times 32768
    int slope_ = 0;
};

} // namespace rt4

#endif
