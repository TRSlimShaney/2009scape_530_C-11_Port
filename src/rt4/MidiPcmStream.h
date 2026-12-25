#ifndef RT4_MIDIPCMSTREAM_H
#define RT4_MIDIPCMSTREAM_H

#include "jvm/jvm.h"
#include "rt4/PcmStream.h"

namespace rt4 {

class HashTable;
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
    jvm::Ref<Song> nextSong;
    int crossfadeTick{};
    bool crossfadeReset{};
    jvm::JArray<int> channelPan;
    jvm::JArray<int> defaultProgram;
    jvm::JArray<int> channelModulation;
    jvm::JArray<int> channelPitchBend;
    int TEMPO_SCALE = 1000000;
    jvm::JArray<jvm::JArray<jvm::Ref<MidiNote> > > exclusiveGroupNotes;
    jvm::JArray<int> channelProgram;
    jvm::JArray<int> channelRpnNrpn;
    jvm::JArray<int> channelDetuneRatio;
    jvm::JArray<int> channelVolume;
    jvm::JArray<int> channelExpression;
    jvm::JArray<int> channelFlags;
    jvm::JArray<int> channelVolumeScalar;
    jvm::JArray<int> channelDetuneValue;
    jvm::JArray<int> channelBankSelect;
    jvm::JArray<int> channelSampleOffset;
    jvm::JArray<jvm::JArray<jvm::Ref<MidiNote> > > activeNotes;
    int volume = 256;
    jvm::JArray<int> channelPitchBendRange;
    jvm::JArray<int> channelPortamentoTime;
    jvm::Ref<MidiDecoder> midiDecoder;
    jvm::Ref<MidiNoteStream> noteStream;  // initializer not ported
    jvm::Ref<HashTable> instrumentCache;

    MidiPcmStream();
    virtual ~MidiPcmStream();

    bool isSongReady(jvm::Ref<Song> song, jvm::Ref<Js5> js5, jvm::Ref<SoundBank> soundBank);  // synchronized
    void releaseInstruments();  // synchronized
    void resetPercussionChannel();
    bool isValid();  // synchronized
    void loadSong(bool looping, jvm::Ref<Song> song, bool reset);  // synchronized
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
    void playSong(bool looping, jvm::Ref<Song> song);  // synchronized
    virtual void read(jvm::JArray<int> buffer, int offset, int length) override;  // ([III)V; synchronized
    bool advanceNoteEnvelope(int samplesToRead, int bufferOffset, jvm::Ref<MidiNote> note, jvm::JArray<int> buffer);
    virtual jvm::Ref<PcmStream> firstSubStream() override;  // synchronized
    void noteOff(int key, int velocity, int channel);
    void advanceSequencer();
    void setPolyphonicAftertouch(int pressure, int key, int channel);
    int calculatePan(jvm::Ref<MidiNote> note);
    virtual void skip(int length) override;  // synchronized
    void releaseCustomHoldPedal(int channel);
    int calculatePitch(jvm::Ref<MidiNote> note);
    int getVolume();
    void stopAllNotes(bool forceSoundOff);
    void applyLoopStartOffset(jvm::Ref<MidiNote> note, bool isPingPong);
    void releaseOrphanedPortamentoNotes(int channel);
    bool isNoteFinished(jvm::Ref<MidiNote> note);
    void reset();  // synchronized
    void setVolume(int vol);  // (II)V; synchronized
    void stopPlayback(bool reset);  // (ZB)V; synchronized
    int calculateVolume(jvm::Ref<MidiNote> note);
    virtual jvm::Ref<PcmStream> nextSubStream() override;  // synchronized
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
