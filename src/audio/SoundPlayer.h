#ifndef RT4_SOUNDPLAYER_H
#define RT4_SOUNDPLAYER_H

#include "jvm/jvm.h"

namespace rt4 {

class SeqType;
class SynthSound;

class SoundPlayer {
public:
    static Array<int> ids;
    static Array<int> loops;
    static Array<int> delays;
    static Array<Ref<SynthSound>> sounds;
    static Array<int> positions;
    static int size;

    static void playSeqSound(int yFine, Ref<SeqType> seqType, int xFine, bool self, int index);
    static void play(int loops, int id, int delay);
    static void loop();
    static void sendTrackEndPacket();
};

} // namespace rt4

#endif
