#ifndef RT4_MIDIPLAYER_H
#define RT4_MIDIPLAYER_H

#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class MidiPcmStream;
class Song;
class SoundBank;

class MidiPlayer : public jvm::JObject {
public:
    static bool jingle;
    static Ref<SoundBank> soundBank;
    static int state;
    static Ref<Js5> vorbisArchive;
    static int volume;
    static int songGroupId;
    static int volumeFadeRate;
    static bool songLoop;
    static Ref<Js5> instrumentsArchive;
    static Ref<Js5> synthArchive;
    static Ref<Song> song;
    static Ref<Js5> songArchive;
    static Ref<MidiPcmStream> stream;
    static int songFileId;

    MidiPlayer();
    virtual ~MidiPlayer();

    static bool tryStartLoadedSong();
    static void playFadeOut();
    static void playFadeOut(int group, Ref<Js5> archive, int vol);
    static bool init(Ref<MidiPcmStream> pcmStream, Ref<Js5> instruments, Ref<Js5> vorbis, Ref<Js5> synth);
    static void loop();
    static bool isPlaying();
    static void playImmediate(Ref<Js5> archive, int group, int vol);
    static void stop();
    static void setVolume(int vol);
};

} // namespace rt4

#endif
