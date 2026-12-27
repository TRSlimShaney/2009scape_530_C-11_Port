#ifndef RT4_SOUNDPLAYER_H
#define RT4_SOUNDPLAYER_H

#include <memory>

#include "core/Object.h"

namespace rt4 {

class Client;
class SeqType;

// The sound effects that are about to be played.
class SoundPlayer {
    Client& client_;

public:
    explicit SoundPlayer(Client& client);
    ~SoundPlayer();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only SoundPlayer.cpp knows

    void play(int loops, int id, int delay);
    // A sound that gets quieter with the distance to a tile, up to so many tiles
    void playAt(int tileX, int tileY, int range, int loops, int id, int delay);
    // The sound that an animation has for a frame
    void playSeqSound(int yFine, const Ref<SeqType>& seqType, int xFine, bool self, int frame);
    void clear();

    void update();  // every cycle
};

} // namespace rt4

#endif
