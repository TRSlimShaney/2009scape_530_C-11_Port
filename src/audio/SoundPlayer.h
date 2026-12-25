#ifndef RT4_SOUNDPLAYER_H
#define RT4_SOUNDPLAYER_H

#include "core/Object.h"

namespace rt4 {

class SeqType;

// The sound effects that are about to be played.
class SoundPlayer {
public:
    static void play(int loops, int id, int delay);
    // A sound that gets quieter with the distance to a tile, up to so many tiles
    static void playAt(int tileX, int tileY, int range, int loops, int id, int delay);
    // The sound that an animation has for a frame
    static void playSeqSound(int yFine, const Ref<SeqType>& seqType, int xFine, bool self, int frame);
    static void clear();

    static void update();  // every cycle
};

} // namespace rt4

#endif
