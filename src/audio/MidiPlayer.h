#ifndef RT4_MIDIPLAYER_H
#define RT4_MIDIPLAYER_H

#include <string>
#include "core/Object.h"
#include "core/Owned.h"

namespace rt4 {

class Client;
class Js5;
class MidiPcmStream;
class Song;
class SoundBank;
struct VorbisSetup;

// Goes from one song to the next: fades out the old one, loads the new one, then starts it.
class MidiPlayer {
    Client& client_;


public:
    explicit MidiPlayer(Client& client);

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

    // Not in the original: the computer's MIDI device that plays the music, by name; empty for the game's own
    // instruments. Kept in midi.txt beside the preferences.
    const std::string& device() const { return device_; }
    void chooseDevice(const std::string& name);
    bool deviceWorks();

    void update();        // every cycle
    bool startIfLoaded();  // every frame; returns true when a song has just started

private:
    void change(Borrowed<Js5> archive, int group, int volume, int fadeStep);
    void finishLoading();
    void openDevice();

    std::string device_;

    Ref<MidiPcmStream> stream;
    Borrowed<Js5> instrumentArchive, vorbisArchive, synthArchive;
    Owned<VorbisSetup> vorbisSetup;  // of all sounds; stays once it has been loaded
    Owned<SoundBank> sounds;
    Borrowed<Js5> songArchive;  // of the next song; null: none
    int songGroup = 0;
    Owned<Song> song;
    int volume = 0;    // of the next song
    int fadeStep = 0;  // of the old one, each cycle
};

} // namespace rt4

#endif
