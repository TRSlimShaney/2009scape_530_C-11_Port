#ifndef RT4_MIDIPCMSTREAM_H
#define RT4_MIDIPCMSTREAM_H

#include "jvm/jvm.h"
#include "audio/PcmStream.h"

namespace rt4 {

class MidiInstrument;
template <typename T> class HashTable;
class Js5;
class MidiDecoder;
class MidiNote;
class MidiNoteStream;
class Song;
class SoundBank;

class MidiPcmStream : public PcmStream {
public:
    bool loop{};
    int64_t currentTimeMicros{};
    int currentTick{};
    int currentTrack{};
    int64_t elapsedTimeMicros{};
    Ref<Song> nextSong;
    int crossfadeTick{};
    bool crossfadeReset{};
    JArray<int> channelPan;
    JArray<int> defaultProgram;
    JArray<int> channelModulation;
    JArray<int> channelPitchBend;
    int TEMPO_SCALE = 1000000;
    JArray<JArray<Ref<MidiNote>>> exclusiveGroupNotes;
    JArray<int> channelProgram;
    JArray<int> channelRpnNrpn;
    JArray<int> channelDetuneRatio;
    JArray<int> channelVolume;
    JArray<int> channelExpression;
    JArray<int> channelFlags;
    JArray<int> channelVolumeScalar;
    JArray<int> channelDetuneValue;
    JArray<int> channelBankSelect;
    JArray<int> channelSampleOffset;
    JArray<JArray<Ref<MidiNote>>> activeNotes;
    int volume = 256;
    JArray<int> channelPitchBendRange;
    JArray<int> channelPortamentoTime;
    Ref<MidiDecoder> midiDecoder;
    Ref<MidiNoteStream> noteStream;  // initializer not ported
    Ref<HashTable<MidiInstrument>> instrumentCache;

    MidiPcmStream();
    virtual ~MidiPcmStream();

    bool isSongReady(Ref<Song> song, Ref<Js5> js5, Ref<SoundBank> soundBank);  // synchronized
    void releaseInstruments();  // synchronized
    void resetPercussionChannel();
    bool isValid();  // synchronized
    void loadSong(bool looping, Ref<Song> song, bool reset);  // synchronized
    void setPitchBend(int channel, int value);
    virtual int getActiveChannelCount() override;  // synchronized
    void setChannelPressure(int channel, int pressure);
    void init();  // (BII)V; synchronized
    void resetAllControllers(int channel);
    void allSoundOff(int channel);
    void setDetune(int channel, int value);
    void initChannelVolumeScalars();  // (III)V; synchronized
    void programChange(int program, int channel);
    void clearInstruments();  // synchronized
    void noteOn(int velocity, int channel, int key);
    void dispatchMidiEvent(int event);
    void allNotesOff(int channel);
    void playSong(bool looping, Ref<Song> song);  // synchronized
    virtual void read(JArray<int> buffer, int offset, int length) override;  // ([III)V; synchronized
    bool advanceNoteEnvelope(int samplesToRead, int bufferOffset, Ref<MidiNote> note, JArray<int> buffer);
    virtual Ref<PcmStream> firstSubStream() override;  // synchronized
    void noteOff(int key, int velocity, int channel);
    void advanceSequencer();
    void setPolyphonicAftertouch(int pressure, int key, int channel);
    int calculatePan(Ref<MidiNote> note);
    virtual void skip(int length) override;  // synchronized
    void releaseCustomHoldPedal(int channel);
    int calculatePitch(Ref<MidiNote> note);
    int getVolume();
    void stopAllNotes(bool forceSoundOff);
    void applyLoopStartOffset(Ref<MidiNote> note, bool isPingPong);
    void releaseOrphanedPortamentoNotes(int channel);
    bool isNoteFinished(Ref<MidiNote> note);
    void reset();  // synchronized
    void setVolume(int vol);  // (II)V; synchronized
    void stopPlayback(bool reset);  // (ZB)V; synchronized
    int calculateVolume(Ref<MidiNote> note);
    virtual Ref<PcmStream> nextSubStream() override;  // synchronized
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
