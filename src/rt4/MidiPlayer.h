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
    static jvm::Ref<SoundBank> soundBank;
    static int state;
    static jvm::Ref<Js5> vorbisArchive;
    static int volume;
    static int songGroupId;
    static int volumeFadeRate;
    static bool songLoop;
    static jvm::Ref<Js5> instrumentsArchive;
    static jvm::Ref<Js5> synthArchive;
    static jvm::Ref<Song> song;
    static jvm::Ref<Js5> songArchive;
    static jvm::Ref<MidiPcmStream> stream;
    static int songFileId;

    MidiPlayer();
    virtual ~MidiPlayer();

    static bool tryStartLoadedSong();
    static void playFadeOut();
    static void playFadeOut(int group, jvm::Ref<Js5> archive, int vol);
    static bool init(jvm::Ref<MidiPcmStream> pcmStream, jvm::Ref<Js5> instruments, jvm::Ref<Js5> vorbis, jvm::Ref<Js5> synth);
    static void loop();
    static bool isPlaying();
    static void playImmediate(jvm::Ref<Js5> archive, int group, int vol);
    static void stop();
    static void setVolume(int vol);
};

} // namespace rt4

#endif
