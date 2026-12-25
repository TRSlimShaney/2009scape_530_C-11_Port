#ifndef RT4_MIDIPLAYER_H
#define RT4_MIDIPLAYER_H

#include "core/Object.h"

namespace rt4 {

class Js5;
class MidiPcmStream;
class Song;
class SoundBank;

// Goes from one song to the next: fades out the old one, loads the new one, then starts it.
class MidiPlayer {
public:
    enum State { READY, FADING, LOADING };

    static State state;
    static bool jingle;  // what is played isn't the music of the place, which goes on afterwards

    static void init(const Ref<MidiPcmStream>& stream, const Ref<Js5>& instruments, const Ref<Js5>& vorbisSounds, const Ref<Js5>& synthSounds);

    static void fadeOut();
    static void fadeTo(const Ref<Js5>& archive, int group, int volume);   // 0 to 255
    static void cutTo(const Ref<Js5>& archive, int group, int volume);
    static void stop();
    static void setVolume(int volume);
    static bool isPlaying();

    static void update();        // every cycle
    static bool startIfLoaded();  // every frame; returns true when a song has just started

private:
    static void change(const Ref<Js5>& archive, int group, int volume, int fadeStep);
    static void finishLoading();

    static Ref<MidiPcmStream> stream;
    static Ref<Js5> instrumentArchive, vorbisArchive, synthArchive;
    static Ref<SoundBank> sounds;
    static Ref<Js5> songArchive;  // of the next song; null: none
    static int songGroup;
    static Ref<Song> song;
    static int volume;    // of the next song
    static int fadeStep;  // of the old one, each cycle
};

} // namespace rt4

#endif
