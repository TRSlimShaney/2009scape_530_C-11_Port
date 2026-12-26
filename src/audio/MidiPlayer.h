#ifndef RT4_MIDIPLAYER_H
#define RT4_MIDIPLAYER_H

#include "core/Object.h"
#include "core/Owned.h"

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

    static void init(const Ref<MidiPcmStream>& stream, Js5& instruments, Js5& vorbisSounds, Js5& synthSounds);

    static void fadeOut();
    static void fadeTo(Js5& archive, int group, int volume);   // 0 to 255
    static void cutTo(Js5& archive, int group, int volume);
    static void stop();
    static void setVolume(int volume);
    static bool isPlaying();

    static void update();        // every cycle
    static bool startIfLoaded();  // every frame; returns true when a song has just started

private:
    static void change(Borrowed<Js5> archive, int group, int volume, int fadeStep);
    static void finishLoading();

    static Ref<MidiPcmStream> stream;
    static Borrowed<Js5> instrumentArchive, vorbisArchive, synthArchive;
    static Owned<SoundBank> sounds;
    static Borrowed<Js5> songArchive;  // of the next song; null: none
    static int songGroup;
    static Owned<Song> song;
    static int volume;    // of the next song
    static int fadeStep;  // of the old one, each cycle
};

} // namespace rt4

#endif
