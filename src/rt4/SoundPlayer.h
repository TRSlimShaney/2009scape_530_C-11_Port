#ifndef RT4_SOUNDPLAYER_H
#define RT4_SOUNDPLAYER_H

#include "jvm/jvm.h"

namespace rt4 {

class SeqType;
class SynthSound;

class SoundPlayer : public jvm::JObject {
public:
    static JArray<int> ids;
    static JArray<int> loops;
    static JArray<int> delays;
    static JArray<Ref<SynthSound>> sounds;
    static JArray<int> positions;
    static int size;

    SoundPlayer();
    virtual ~SoundPlayer();

    static void playSeqSound(int yFine, Ref<SeqType> seqType, int xFine, bool self, int index);
    static void play(int loops, int id, int delay);
    static void loop();
    static void sendTrackEndPacket();

    static void clinit();
};

} // namespace rt4

#endif
