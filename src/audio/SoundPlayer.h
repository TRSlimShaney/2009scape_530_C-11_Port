#ifndef RT4_SOUNDPLAYER_H
#define RT4_SOUNDPLAYER_H

#include <memory>

#include "audio/PcmSound.h"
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

    // A sound effect, or null as long as it isn't there. ticks: if not null, gets how long it is silent at first, which is then
    // left out. Not in the original: on a console those that are waiting or being played are shared, as many people often make
    // the same sound at once.
    Ref<PcmSound> get(int id, int* ticks);

    void update();  // every cycle
};

} // namespace rt4

#endif
