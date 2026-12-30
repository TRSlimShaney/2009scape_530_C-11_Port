#ifndef RT4_MIDIPCMSTREAM_H
#define RT4_MIDIPCMSTREAM_H

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <vector>

#include "audio/MidiDecoder.h"
#include "audio/MidiInstrument.h"
#include "audio/MixerPcmStream.h"
#include "audio/PcmStream.h"
#include "audio/SoundPcmStream.h"
#include "core/Array.h"
#include "core/UniqueArray.h"

namespace platform {
class MidiOutput;
}

namespace rt4 {

class Js5;
class Song;
class SoundBank;

// Plays songs: reads the events of a MIDI file, and plays the notes with the instruments of the
// game. Apart from the notes, everything is public that the game calls while the audio thread plays.
class MidiPcmStream : public PcmStream {
public:
    MidiPcmStream();
    ~MidiPcmStream();

    // Loads what the song's instruments need. Returns false as long as something is missing.
    bool loadInstruments(Song& song, Js5& archive, SoundBank& sounds);
    void clearInstruments();
    void playSong(Song& song);
    void stop();
    bool isPlaying();
    int getVolume();
    void setVolume(int volume);  // 0 to 256
    // Not in the original: a device that the notes go to from now on, or null for the game's instruments. Those
    // play too if it can't be opened.
    void setOutput(std::unique_ptr<platform::MidiOutput> output);
    bool hasOutput();  // that works

    void listParts(std::vector<PcmStream*>& parts) override { parts.push_back(&notes_); }
    void read(ArrayView<int> buffer, int offset, int frames) override { play(buffer, offset, frames); }
    void skip(int frames) override { play({}, 0, frames); }

private:
    static const int PERCUSSION = 9;  // the channel of the drums

    // Numbers of 14 bits come in two events with 7 bits each.
    struct Channel {
        int defaultProgram = 0;
        int program = 0;  // the instrument
        int bank = 0;
        int volume = 0;
        int expression = 0;
        int pan = 0;
        int modulation = 0;
        int pitchBend = 0;
        int pitchBendRange = 0;  // in 128ths of a semitone
        int portamentoTime = 0;
        int parameter = 0;     // the one that the next data entry sets; 16384 and up: a registered one
        int sampleOffset = 0;  // where in its sound a note starts
        int retriggerSpeed = 0;
        int retriggerRate = 0;  // in 2^20ths of a second, times a second
        bool sustained = false;    // the pedal: notes go on when their key goes up
        bool portamento = false;   // a new note slides on from the one before it
        bool retriggered = false;  // notes start over and over again
    };

    // Lives from the moment its key goes down until its sound has died away.
    struct Note : public Object {
        Ref<MidiInstrument> instrument;
        const MidiInstrument::Key* sample = nullptr;
        Ref<SoundPcmStream> stream;  // null: silent, but the key may still be down
        int channel = 0;
        int key = 0;
        int gain = 0;
        int basePitch = 0;   // in 256ths of a semitone
        int slideFrom = 0;   // the pitch it slides from, compared to the base
        int slideLeft = 0;   // 4096 at the start of the slide
        int releaseTime = -1;  // 128 for each update since the key went up, at a rate of 0; negative: it is down
        int releasePoint = 0;  // where on the curves it is
        int attackTime = 0, attackPoint = 0;
        int decayTime = 0;
        int vibratoPhase = 0;
        int updates = 0;
        int framesToUpdate = 0;
        int retriggerPhase = 0;
        bool gone = false;

        bool isHeld() const { return releaseTime < 0; }
        void silence() {
            stream = nullptr;
            instrument = nullptr;
            sample = nullptr;
        }
    };

    // The notes, as a part of the song: their volumes are compared with each other to choose the
    // ones that are heard.
    class Notes : public PcmStream {
    public:
        explicit Notes(MidiPcmStream& song) : song_(song) {}
        void listParts(std::vector<PcmStream*>& parts) override;
        void read(ArrayView<int> buffer, int offset, int frames) override { play(buffer, offset, frames); }
        void skip(int frames) override { play({}, 0, frames); }
        void play(ArrayView<int> buffer, int offset, int frames);

        std::vector<Ref<Note>> list;
        MixerPcmStream fading;  // sounds of notes that are gone

    private:
        MidiPcmStream& song_;
    };

    void play(ArrayView<int> buffer, int offset, int frames);
    void advanceSequencer();
    int64_t outputTime();  // when the device has to play what happens now
    void startOutputClock();
    void sendToOutput(int event);
    void sendChannel(int channel);
    void handleEvent(int event);
    void setController(int channel, int controller, int value);
    void setProgram(int channel, int program);
    void setRetriggerSpeed(Channel& channel, int speed);
    void resetControllers(int channel);
    void stopAllNotes();

    void noteOn(int channel, int key, int velocity);
    void noteOff(int channel, int key);
    void releaseNotes(int channel);
    void silenceNotes(int channel);
    void releaseSlidNotes(int channel);
    void stopRetriggering(int channel);

    int pitchOf(const Note& note) const;
    int volumeOf(const Note& note) const;
    int panOf(const Note& note) const;
    void startSound(Note& note, int rate, int volume, int pan);
    void playNote(Note& note, ArrayView<int> buffer, int offset, int frames, int endOffset);
    bool updateNote(Note& note, ArrayView<int> buffer, int offset, int frames);
    void endNote(Note& note);

    std::array<Channel, 16> channels_;
    Ref<Note> heldNotes_[16][128];
    Ref<Note> groupNotes_[16][128];  // the last note in each exclusive group
    std::map<int, Ref<MidiInstrument>> instruments_;
    Notes notes_;
    int volume_ = 256;

    std::unique_ptr<platform::MidiOutput> output_;
    int64_t framesPlayed_ = 0;
    int64_t outputStart_ = 0, outputStartFrame_ = 0;  // the frame that is played at that time
    int64_t lastOutputTime_ = 0;

    MidiDecoder decoder_;
    int track_ = 0;  // of the next event
    int tick_ = 0;   // and its time
    int64_t eventTime_ = 0;
    int64_t time_ = 0;
};

} // namespace rt4

#endif
