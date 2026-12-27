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

    State state = READY;
    bool jingle = false;  // what is played isn't the music of the place, which goes on afterwards

    void init(const Ref<MidiPcmStream>& stream, Js5& instruments, Js5& vorbisSounds, Js5& synthSounds);

    void fadeOut();
    void fadeTo(Js5& archive, int group, int volume);   // 0 to 255
    void cutTo(Js5& archive, int group, int volume);
    void stop();
    void setVolume(int volume);
    bool isPlaying();

    void update();        // every cycle
    bool startIfLoaded();  // every frame; returns true when a song has just started

private:
    void change(Borrowed<Js5> archive, int group, int volume, int fadeStep);
    void finishLoading();

    Ref<MidiPcmStream> stream;
    Borrowed<Js5> instrumentArchive, vorbisArchive, synthArchive;
    Owned<SoundBank> sounds;
    Borrowed<Js5> songArchive;  // of the next song; null: none
    int songGroup = 0;
    Owned<Song> song;
    int volume = 0;    // of the next song
    int fadeStep = 0;  // of the old one, each cycle
};

} // namespace rt4

#endif
