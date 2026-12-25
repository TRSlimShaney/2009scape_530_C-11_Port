#include "rt4/MidiPcmStream.h"

#include <cmath>

#include "rt4/AudioChannel.h"
#include "rt4/ByteArrayNode.h"
#include "rt4/GlobalConfig.h"
#include "rt4/HashTable.h"
#include "rt4/Js5.h"
#include "rt4/LinkedList.h"
#include "rt4/MidiDecoder.h"
#include "rt4/MidiInstrument.h"
#include "rt4/MidiNote.h"
#include "rt4/MidiNoteStream.h"
#include "rt4/MidiTrackState.h"
#include "rt4/MixerPcmStream.h"
#include "rt4/Node.h"
#include "rt4/PcmSound.h"
#include "rt4/PcmStream.h"
#include "rt4/Song.h"
#include "rt4/SoundBank.h"
#include "rt4/SoundPcmStream.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

MidiPcmStream::MidiPcmStream() {
    jvm::CtorGuard ctorGuard_(this);  // `this` escapes during construction
    channelPan = jvm::JArray<int>(16);
    defaultProgram = jvm::JArray<int>(16);
    channelModulation = jvm::JArray<int>(16);
    channelPitchBend = jvm::JArray<int>(16);
    exclusiveGroupNotes = jvm::newArray2D<jvm::Ref<MidiNote> >(16, 128);
    channelProgram = jvm::JArray<int>(16);
    channelRpnNrpn = jvm::JArray<int>(16);
    channelDetuneRatio = jvm::JArray<int>(16);
    channelVolume = jvm::JArray<int>(16);
    channelExpression = jvm::JArray<int>(16);
    channelFlags = jvm::JArray<int>(16);
    channelVolumeScalar = jvm::JArray<int>(16);
    channelDetuneValue = jvm::JArray<int>(16);
    channelBankSelect = jvm::JArray<int>(16);
    channelSampleOffset = jvm::JArray<int>(16);
    activeNotes = jvm::newArray2D<jvm::Ref<MidiNote> >(16, 128);
    channelPitchBendRange = jvm::JArray<int>(16);
    channelPortamentoTime = jvm::JArray<int>(16);
    midiDecoder = jvm::jnew<MidiDecoder>();
    noteStream = jvm::jnew<MidiNoteStream>(jvm::Ref<MidiPcmStream>(this));
    instrumentCache = jvm::jnew<HashTable>(128);
    initChannelVolumeScalars();
    stopAllNotes(true);
}

MidiPcmStream::~MidiPcmStream() {
}

bool MidiPcmStream::isSongReady(jvm::Ref<Song> song, jvm::Ref<Js5> js5, jvm::Ref<SoundBank> soundBank) {
    JSYNCHRONIZED(monitor);
    song->createPrograms();
    bool ready = true;
    jvm::JArray<int> sampleRates = jvm::JArray<int>{GlobalConfig::AUDIO_SAMPLE_RATE};
    for (jvm::Ref<ByteArrayNode> programNode = jvm::jcast<ByteArrayNode>(song->programs->head()); programNode != nullptr; programNode = jvm::jcast<ByteArrayNode>(song->programs->next())) {
        int programId = (int)programNode->key;
        jvm::Ref<MidiInstrument> instrument = jvm::jcast<MidiInstrument>(instrumentCache->get((int64_t)programId));
        if (instrument == nullptr) {
            instrument = MidiInstrument::loadInstrument(js5, programId);
            if (instrument == nullptr) {
                ready = false;
                continue;
            }
            instrumentCache->put(instrument, (int64_t)programId);
        }
        if (!instrument->resolveSounds(sampleRates, soundBank, programNode->value)) {
            ready = false;
        }
    }
    if (ready) {
        song->releasePrograms();
    }
    return ready;
}

void MidiPcmStream::releaseInstruments() {
    JSYNCHRONIZED(monitor);
    for (jvm::Ref<MidiInstrument> instrument = jvm::jcast<MidiInstrument>(instrumentCache->head()); instrument != nullptr; instrument = jvm::jcast<MidiInstrument>(instrumentCache->next())) {
        instrument->freeSoundTable();
    }
}

void MidiPcmStream::resetPercussionChannel() {
    defaultProgram[9] = 128;
    channelBankSelect[9] = 128;
    programChange(128, 9);
}

bool MidiPcmStream::isValid() {
    JSYNCHRONIZED(monitor);
    return midiDecoder->isValid();
}

void MidiPcmStream::loadSong(bool looping, jvm::Ref<Song> song, bool reset) {
    JSYNCHRONIZED(monitor);
    stopPlayback(reset);
    midiDecoder->init(song->midiBytes);
    loop = looping;
    elapsedTimeMicros = INT64_C(0);
    int trackCount = midiDecoder->getTrackCount();
    for (int i = 0; i < trackCount; i++) {
        midiDecoder->loadTrackPosition(i);
        midiDecoder->addDeltaTime(i);
        midiDecoder->saveTrackPosition(i);
    }
    currentTrack = midiDecoder->getNextTrack();
    currentTick = midiDecoder->times[currentTrack];
    currentTimeMicros = midiDecoder->getTimeMillis(currentTick);
}

void MidiPcmStream::setPitchBend(int channel, int value) {
    channelPitchBend[channel] = value;
}

int MidiPcmStream::getActiveChannelCount() {
    JSYNCHRONIZED(monitor);
    return 0;
}

void MidiPcmStream::setChannelPressure(int channel, int pressure) {
}

void MidiPcmStream::init() {
    JSYNCHRONIZED(monitor);
    resetPercussionChannel();
}

void MidiPcmStream::resetAllControllers(int channel) {
    if (channel < 0) {
        for (int i = 0; i < 16; i++) {
            resetAllControllers(i);
        }
        return;
    }
    channelVolume[channel] = 12800;
    channelPan[channel] = 8192;
    channelExpression[channel] = 16383;
    channelPitchBend[channel] = 8192;
    channelModulation[channel] = 0;
    channelPortamentoTime[channel] = 8192;
    releaseOrphanedPortamentoNotes(channel);
    releaseCustomHoldPedal(channel);
    channelFlags[channel] = 0;
    channelRpnNrpn[channel] = 32767;
    channelPitchBendRange[channel] = 256;
    channelSampleOffset[channel] = 0;
    setDetune(channel, 8192);
}

void MidiPcmStream::allSoundOff(int channel) {
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(noteStream->notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(noteStream->notes->next())) {
        if ((channel < 0) || (note->channel == channel)) {
            if (note->stream != nullptr) {
                note->stream->fadeOutAndRelease(AudioChannel::sampleRate / 100);
                if (note->stream->isTransitioning()) {
                    noteStream->mixer->addSubStream(note->stream);
                }
                note->release();
            }
            if (note->releaseTimer < 0) {
                activeNotes[note->channel][note->noteKey] = nullptr;
            }
            note->unlink();
        }
    }
}

void MidiPcmStream::setDetune(int channel, int value) {
    channelDetuneValue[channel] = value;
    channelDetuneRatio[channel] = jvm::d2i((std::pow(2.0, (double)value * 5.4931640625E-4) * 2097152.0 + 0.5));
}

void MidiPcmStream::initChannelVolumeScalars() {
    JSYNCHRONIZED(monitor);
    for (int i = 0; i < 16; i++) {
        channelVolumeScalar[i] = 256;
    }
}

void MidiPcmStream::programChange(int program, int channel) {
    if (channelProgram[channel] != program) {
        channelProgram[channel] = program;
        for (int i = 0; i < 128; i++) {
            exclusiveGroupNotes[channel][i] = nullptr;
        }
    }
}

void MidiPcmStream::clearInstruments() {
    JSYNCHRONIZED(monitor);
    for (jvm::Ref<MidiInstrument> instrument = jvm::jcast<MidiInstrument>(instrumentCache->head()); instrument != nullptr; instrument = jvm::jcast<MidiInstrument>(instrumentCache->next())) {
        instrument->unlink();
    }
}

void MidiPcmStream::noteOn(int velocity, int channel, int key) {
    noteOff(key, 64, channel);
    if ((channelFlags[channel] & 0x2) != 0) {
        for (jvm::Ref<MidiNote> portaNote = jvm::jcast<MidiNote>(noteStream->notes->tail()); portaNote != nullptr; portaNote = jvm::jcast<MidiNote>(noteStream->notes->prev())) {
            if (channel == portaNote->channel && portaNote->releaseTimer < 0) {
                activeNotes[channel][portaNote->noteKey] = nullptr;
                activeNotes[channel][key] = portaNote;
                int currentPitch = portaNote->basePitch + ((portaNote->pitchModifier * portaNote->pitchDelta) >> 12);
                portaNote->pitchModifier = 4096;
                portaNote->basePitch += (key - portaNote->noteKey) << 8;
                portaNote->pitchDelta = currentPitch - portaNote->basePitch;
                portaNote->noteKey = key;
                return;
            }
        }
    }
    jvm::Ref<MidiInstrument> instrument = jvm::jcast<MidiInstrument>(instrumentCache->get((int64_t)channelProgram[channel]));
    if (instrument == nullptr) {
        return;
    }
    jvm::Ref<PcmSound> sound = instrument->sounds[key];
    if (sound == nullptr) {
        return;
    }
    jvm::Ref<MidiNote> note = jvm::jnew<MidiNote>();
    note->sound = sound;
    note->instrument = instrument;
    note->channel = channel;
    note->trackState = instrument->trackStates[key];
    note->exclusiveGroup = (int)instrument->noteExclusiveGroup[key];
    note->noteKey = key;
    note->volumeGain = (instrument->noteVolume[key] * velocity * velocity * instrument->volumeMultiplier + 1024) >> 11;
    note->pan = instrument->notePan[key] & 0xFF;
    note->basePitch = (key << 8) - (instrument->notePitchOffset[key] & 0x7FFF);
    note->releaseTimer = -1;
    note->attackEnvelopePos = 0;
    note->releaseEnvelopeIndex = 0;
    note->sustainTimer = 0;
    note->attackEnvelopeIndex = 0;
    if (channelSampleOffset[channel] == 0) {
        note->stream = [&]() -> jvm::Ref<SoundPcmStream> { int seq1 = calculatePitch(note); int seq2 = calculateVolume(note); return SoundPcmStream::create(sound, seq1, seq2, calculatePan(note)); }();
    } else {
        note->stream = [&]() -> jvm::Ref<SoundPcmStream> { int seq3 = calculatePitch(note); return SoundPcmStream::create(sound, seq3, 0, calculatePan(note)); }();
        applyLoopStartOffset(note, instrument->notePitchOffset[key] < 0);
    }
    if (instrument->notePitchOffset[key] < 0) {
        note->stream->setLoops(-1);
    }
    if (note->exclusiveGroup >= 0) {
        jvm::Ref<MidiNote> prevNote = exclusiveGroupNotes[channel][note->exclusiveGroup];
        if (prevNote != nullptr && prevNote->releaseTimer < 0) {
            activeNotes[channel][prevNote->noteKey] = nullptr;
            prevNote->releaseTimer = 0;
        }
        exclusiveGroupNotes[channel][note->exclusiveGroup] = note;
    }
    noteStream->notes->addTail(note);
    activeNotes[channel][key] = note;
}

void MidiPcmStream::dispatchMidiEvent(int event) {
    int status = event & 0xF0;
    int channel = 0;
    int data1 = 0;
    int data2 = 0;
    if (status == 128) {
        channel = event & 0xF;
        data2 = (event >> 16) & 0x7F;
        data1 = (event >> 8) & 0x7F;
        noteOff(data1, data2, channel);
    } else if (status == 144) {
        data1 = (event >> 8) & 0x7F;
        channel = event & 0xF;
        data2 = (event >> 16) & 0x7F;
        if (data2 > 0) {
            noteOn(data2, channel, data1);
        } else {
            noteOff(data1, 64, channel);
        }
    } else if (status == 160) {
        channel = event & 0xF;
        data1 = (event >> 8) & 0x7F;
        data2 = (event >> 16) & 0x7F;
        setPolyphonicAftertouch(data2, data1, channel);
    } else if (status == 176) {
        data1 = (event >> 8) & 0x7F;
        channel = event & 0xF;
        data2 = (event >> 16) & 0x7F;
        if (data1 == 0) {
            channelBankSelect[channel] = (data2 << 14) + (channelBankSelect[channel] & -2080769);
        }
        if (data1 == 32) {
            channelBankSelect[channel] = (channelBankSelect[channel] & -16257) + (data2 << 7);
        }
        if (data1 == 1) {
            channelModulation[channel] = (data2 << 7) + (channelModulation[channel] & -16257);
        }
        if (data1 == 33) {
            channelModulation[channel] = (channelModulation[channel] & -128) + data2;
        }
        if (data1 == 5) {
            channelPortamentoTime[channel] = (channelPortamentoTime[channel] & -16257) + (data2 << 7);
        }
        if (data1 == 37) {
            channelPortamentoTime[channel] = data2 + (channelPortamentoTime[channel] & -128);
        }
        if (data1 == 7) {
            channelVolume[channel] = (data2 << 7) + (channelVolume[channel] & -16257);
        }
        if (data1 == 39) {
            channelVolume[channel] = (channelVolume[channel] & -128) + data2;
        }
        if (data1 == 10) {
            channelPan[channel] = (channelPan[channel] & -16257) + (data2 << 7);
        }
        if (data1 == 42) {
            channelPan[channel] = data2 + (channelPan[channel] & -128);
        }
        if (data1 == 11) {
            channelExpression[channel] = (channelExpression[channel] & -16257) + (data2 << 7);
        }
        if (data1 == 43) {
            channelExpression[channel] = data2 + (channelExpression[channel] & -128);
        }
        if (data1 == 64) {
            if (data2 >= 64) {
                channelFlags[channel] |= 0x1;
            } else {
                channelFlags[channel] &= -2;
            }
        }
        if (data1 == 65) {
            if (data2 < 64) {
                releaseOrphanedPortamentoNotes(channel);
                channelFlags[channel] &= -3;
            } else {
                channelFlags[channel] |= 0x2;
            }
        }
        if (data1 == 99) {
            channelRpnNrpn[channel] = (data2 << 7) + (channelRpnNrpn[channel] & 0x7F);
        }
        if (data1 == 98) {
            channelRpnNrpn[channel] = (channelRpnNrpn[channel] & 0x3F80) + data2;
        }
        if (data1 == 101) {
            channelRpnNrpn[channel] = (data2 << 7) + (channelRpnNrpn[channel] & 0x7F) + 16384;
        }
        if (data1 == 100) {
            channelRpnNrpn[channel] = data2 + (channelRpnNrpn[channel] & 0x3F80) + 16384;
        }
        if (data1 == 120) {
            allSoundOff(channel);
        }
        if (data1 == 121) {
            resetAllControllers(channel);
        }
        if (data1 == 123) {
            allNotesOff(channel);
        }
        int rpn = 0;
        if (data1 == 6) {
            rpn = channelRpnNrpn[channel];
            if (rpn == 16384) {
                channelPitchBendRange[channel] = (channelPitchBendRange[channel] & -16257) + (data2 << 7);
            }
        }
        if (data1 == 38) {
            rpn = channelRpnNrpn[channel];
            if (rpn == 16384) {
                channelPitchBendRange[channel] = (channelPitchBendRange[channel] & -128) + data2;
            }
        }
        if (data1 == 16) {
            channelSampleOffset[channel] = (channelSampleOffset[channel] & -16257) + (data2 << 7);
        }
        if (data1 == 48) {
            channelSampleOffset[channel] = (channelSampleOffset[channel] & -128) + data2;
        }
        if (data1 == 81) {
            if (data2 >= 64) {
                channelFlags[channel] |= 0x4;
            } else {
                releaseCustomHoldPedal(channel);
                channelFlags[channel] &= -5;
            }
        }
        if (data1 == 17) {
            setDetune(channel, (data2 << 7) + (channelDetuneValue[channel] & -16257));
        }
        if (data1 == 49) {
            setDetune(channel, (channelDetuneValue[channel] & -128) + data2);
        }
    } else if (status == 192) {
        data1 = (event >> 8) & 0x7F;
        channel = event & 0xF;
        programChange(channelBankSelect[channel] + data1, channel);
    } else if (status == 208) {
        channel = event & 0xF;
        data1 = (event >> 8) & 0x7F;
        setChannelPressure(channel, data1);
    } else if (status == 224) {
        channel = event & 0xF;
        data1 = ((event >> 9) & 0x3F80) + ((event & 0x7FBE) >> 8);
        setPitchBend(channel, data1);
    } else {
        status = event & 0xFF;
        if (status == 255) {
            stopAllNotes(true);
        }
    }
}

void MidiPcmStream::allNotesOff(int channel) {
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(noteStream->notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(noteStream->notes->next())) {
        if (((channel < 0) || (channel == note->channel)) && note->releaseTimer < 0) {
            activeNotes[note->channel][note->noteKey] = nullptr;
            note->releaseTimer = 0;
        }
    }
}

void MidiPcmStream::playSong(bool looping, jvm::Ref<Song> song) {
    JSYNCHRONIZED(monitor);
    loadSong(looping, song, true);
}

void MidiPcmStream::read(jvm::JArray<int> buffer, int offset, int length) {
    JSYNCHRONIZED(monitor);
    if (midiDecoder->isValid()) {
        int tickLength = jvm::idiv(midiDecoder->division * TEMPO_SCALE, AudioChannel::sampleRate);
        do {
            int64_t endTime = elapsedTimeMicros + (int64_t)length * (int64_t)tickLength;
            if (currentTimeMicros - endTime >= INT64_C(0)) {
                elapsedTimeMicros = endTime;
                break;
            }
            int samplesToAdvance = (int)(jvm::ldiv((currentTimeMicros + (int64_t)tickLength - elapsedTimeMicros - INT64_C(1)), (int64_t)tickLength));
            elapsedTimeMicros += (int64_t)tickLength * (int64_t)samplesToAdvance;
            noteStream->read(buffer, offset, samplesToAdvance);
            length -= samplesToAdvance;
            offset += samplesToAdvance;
            advanceSequencer();
        } while (midiDecoder->isValid());
    }
    noteStream->read(buffer, offset, length);
}

bool MidiPcmStream::advanceNoteEnvelope(int samplesToRead, int bufferOffset, jvm::Ref<MidiNote> note, jvm::JArray<int> buffer) {
    note->retriggerDelay = AudioChannel::sampleRate / 100;
    if (note->releaseTimer >= 0 && ((note->stream == nullptr) || note->stream->isOutOfBounds())) {
        note->release();
        note->unlink();
        if (note->exclusiveGroup > 0 && note == exclusiveGroupNotes[note->channel][note->exclusiveGroup]) {
            exclusiveGroupNotes[note->channel][note->exclusiveGroup] = nullptr;
        }
        return true;
    }
    int portamento = note->pitchModifier;
    if (portamento > 0) {
        portamento -= jvm::d2i((std::pow(2.0, (double)channelPortamentoTime[note->channel] * 4.921259842519685E-4) * 16.0 + 0.5));
        if (portamento < 0) {
            portamento = 0;
        }
        note->pitchModifier = portamento;
    }
    note->stream->setRate(calculatePitch(note));
    jvm::Ref<MidiTrackState> state = note->trackState;
    note->vibratoPhase += state->vibratoSpeed;
    note->tickCount++;
    double pitchFactor = (double)(((note->noteKey - 60) << 8) + ((note->pitchModifier * note->pitchDelta) >> 12)) * 5.086263020833333E-6;
    bool shouldRelease = false;
    if (state->decayRate > 0) {
        if (state->sustainRate > 0) {
            note->sustainTimer += jvm::d2i((std::pow(2.0, pitchFactor * (double)state->sustainRate) * 128.0 + 0.5));
        } else {
            note->sustainTimer += 128;
        }
        if (note->sustainTimer * state->decayRate >= 819200) {
            shouldRelease = true;
        }
    }
    if (state->attackEnvelope != nullptr) {
        if (state->attackRate <= 0) {
            note->attackEnvelopePos += 128;
        } else {
            note->attackEnvelopePos += jvm::d2i((std::pow(2.0, (double)state->attackRate * pitchFactor) * 128.0 + 0.5));
        }
        while (note->attackEnvelopeIndex < state->attackEnvelope.length() - 2 && note->attackEnvelopePos > (state->attackEnvelope[note->attackEnvelopeIndex + 2] & 0xFF) << 8) {
            note->attackEnvelopeIndex += 2;
        }
        if (state->attackEnvelope.length() - 2 == note->attackEnvelopeIndex && state->attackEnvelope[note->attackEnvelopeIndex + 1] == 0) {
            shouldRelease = true;
        }
    }
    if (note->releaseTimer >= 0 && state->releaseEnvelope != nullptr && (channelFlags[note->channel] & 0x1) == 0 && ((note->exclusiveGroup < 0) || (exclusiveGroupNotes[note->channel][note->exclusiveGroup] != note))) {
        if (state->releaseRate > 0) {
            note->releaseTimer += jvm::d2i((std::pow(2.0, (double)state->releaseRate * pitchFactor) * 128.0 + 0.5));
        } else {
            note->releaseTimer += 128;
        }
        while (state->releaseEnvelope.length() - 2 > note->releaseEnvelopeIndex && (state->releaseEnvelope[note->releaseEnvelopeIndex + 2] & 0xFF) << 8 < note->releaseTimer) {
            note->releaseEnvelopeIndex += 2;
        }
        if (note->releaseEnvelopeIndex == state->releaseEnvelope.length() - 2) {
            shouldRelease = true;
        }
    }
    if (!shouldRelease) {
        [&]() { jvm::Ref<SoundPcmStream> seq1 = note->stream; int seq2 = note->retriggerDelay; int seq3 = calculateVolume(note); seq1->fadeToVolumeAndPan(seq2, seq3, calculatePan(note)); }();
        return false;
    }
    note->stream->fadeOutAndRelease(note->retriggerDelay);
    if (buffer == nullptr) {
        note->stream->skip(samplesToRead);
    } else {
        note->stream->read(buffer, bufferOffset, samplesToRead);
    }
    if (note->stream->isTransitioning()) {
        noteStream->mixer->addSubStream(note->stream);
    }
    note->release();
    if (note->releaseTimer >= 0) {
        note->unlink();
        if (note->exclusiveGroup > 0 && exclusiveGroupNotes[note->channel][note->exclusiveGroup] == note) {
            exclusiveGroupNotes[note->channel][note->exclusiveGroup] = nullptr;
        }
    }
    return true;
}

jvm::Ref<PcmStream> MidiPcmStream::firstSubStream() {
    JSYNCHRONIZED(monitor);
    return noteStream;
}

void MidiPcmStream::noteOff(int key, int velocity, int channel) {
    jvm::Ref<MidiNote> note = activeNotes[channel][key];
    if (note == nullptr) {
        return;
    }
    activeNotes[channel][key] = nullptr;
    if ((channelFlags[channel] & 0x2) == 0) {
        note->releaseTimer = 0;
        return;
    }
    for (jvm::Ref<MidiNote> other = jvm::jcast<MidiNote>(noteStream->notes->head()); other != nullptr; other = jvm::jcast<MidiNote>(noteStream->notes->next())) {
        if (other->channel == note->channel && other->releaseTimer < 0 && other != note) {
            note->releaseTimer = 0;
            break;
        }
    }
}

void MidiPcmStream::advanceSequencer() {
    int track = currentTrack;
    int tick = currentTick;
    int64_t timeMicros = currentTimeMicros;
    if (nextSong != nullptr && tick == crossfadeTick) {
        loadSong(loop, nextSong, crossfadeReset);
        advanceSequencer();
        return;
    }
    while (currentTick == tick) {
        while (tick == midiDecoder->times[track]) {
            midiDecoder->loadTrackPosition(track);
            int event = midiDecoder->getNextEvent(track);
            if (event == 1) {
                midiDecoder->loadEndOfTrackPosition();
                midiDecoder->saveTrackPosition(track);
                if (midiDecoder->hasNextTrack()) {
                    if (nextSong != nullptr) {
                        playSong(loop, nextSong);
                        advanceSequencer();
                        return;
                    }
                    if (!loop || (tick == 0)) {
                        stopAllNotes(true);
                        midiDecoder->release();
                        return;
                    }
                    midiDecoder->setStartMillis(timeMicros);
                }
                break;
            }
            if ((event & 0x80) != 0) {
                dispatchMidiEvent(event);
            }
            midiDecoder->addDeltaTime(track);
            midiDecoder->saveTrackPosition(track);
        }
        track = midiDecoder->getNextTrack();
        tick = midiDecoder->times[track];
        timeMicros = midiDecoder->getTimeMillis(tick);
    }
    currentTrack = track;
    currentTimeMicros = timeMicros;
    currentTick = tick;
    if (nextSong != nullptr && tick > crossfadeTick) {
        currentTrack = -1;
        currentTick = crossfadeTick;
        currentTimeMicros = midiDecoder->getTimeMillis(currentTick);
    }
}

void MidiPcmStream::setPolyphonicAftertouch(int pressure, int key, int channel) {
}

int MidiPcmStream::calculatePan(jvm::Ref<MidiNote> note) {
    int pan = channelPan[note->channel];
    return pan < 8192 ? (note->pan * pan + 32) >> 6 : 16384 - (((128 - note->pan) * (-pan + 16384) + 32) >> 6);
}

void MidiPcmStream::skip(int length) {
    JSYNCHRONIZED(monitor);
    if (midiDecoder->isValid()) {
        int tickLength = jvm::idiv(midiDecoder->division * TEMPO_SCALE, AudioChannel::sampleRate);
        do {
            int64_t endTime = elapsedTimeMicros + (int64_t)length * (int64_t)tickLength;
            if (currentTimeMicros - endTime >= INT64_C(0)) {
                elapsedTimeMicros = endTime;
                break;
            }
            int samplesToSkip = (int)(jvm::ldiv(((int64_t)tickLength + currentTimeMicros - elapsedTimeMicros - INT64_C(1)), (int64_t)tickLength));
            length -= samplesToSkip;
            elapsedTimeMicros += (int64_t)samplesToSkip * (int64_t)tickLength;
            noteStream->skip(samplesToSkip);
            advanceSequencer();
        } while (midiDecoder->isValid());
    }
    noteStream->skip(length);
}

void MidiPcmStream::releaseCustomHoldPedal(int channel) {
    if ((channelFlags[channel] & 0x4) == 0) {
        return;
    }
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(noteStream->notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(noteStream->notes->next())) {
        if (note->channel == channel) {
            note->portamentoPos = 0;
        }
    }
}

int MidiPcmStream::calculatePitch(jvm::Ref<MidiNote> note) {
    jvm::Ref<MidiTrackState> state = note->trackState;
    int pitch = ((note->pitchDelta * note->pitchModifier) >> 12) + note->basePitch;
    pitch += (channelPitchBendRange[note->channel] * (channelPitchBend[note->channel] - 8192)) >> 12;
    int result = 0;
    if (state->vibratoSpeed > 0 && ((state->vibratoDepth > 0) || (channelModulation[note->channel] > 0))) {
        result = state->vibratoDepth << 2;
        int delay = state->vibratoDelay << 1;
        if (delay > note->tickCount) {
            result = jvm::idiv(note->tickCount * result, delay);
        }
        result += channelModulation[note->channel] >> 7;
        double vibratoSin = std::sin((double)(note->vibratoPhase & 0x1FF) * 0.01227184630308513);
        pitch += jvm::d2i(((double)result * vibratoSin));
    }
    result = jvm::d2i(((double)(note->sound->rate * 256) * std::pow(2.0, (double)pitch * 3.255208333333333E-4) / (double)AudioChannel::sampleRate + 0.5));
    return result >= 1 ? result : 1;
}

int MidiPcmStream::getVolume() {
    return volume;
}

void MidiPcmStream::stopAllNotes(bool forceSoundOff) {
    if (forceSoundOff) {
        allSoundOff(-1);
    } else {
        allNotesOff(-1);
    }
    resetAllControllers(-1);
    int i = 0;
    for (i = 0; i < 16; i++) {
        channelProgram[i] = defaultProgram[i];
    }
    for (i = 0; i < 16; i++) {
        channelBankSelect[i] = defaultProgram[i] & -128;
    }
}

void MidiPcmStream::applyLoopStartOffset(jvm::Ref<MidiNote> note, bool isPingPong) {
    int sampleLen = note->sound->samples.length();
    int offset = 0;
    if (isPingPong && note->sound->pingPongLoop) {
        int mirroredLen = sampleLen + sampleLen - note->sound->start;
        sampleLen <<= 8;
        offset = (int)(((int64_t)mirroredLen * (int64_t)channelSampleOffset[note->channel]) >> 6);
        if (offset >= sampleLen) {
            note->stream->reverseDirection();
            offset = sampleLen + sampleLen - offset - 1;
        }
    } else {
        offset = (int)(((int64_t)sampleLen * (int64_t)channelSampleOffset[note->channel]) >> 6);
    }
    note->stream->setSamplePosition(offset);
}

void MidiPcmStream::releaseOrphanedPortamentoNotes(int channel) {
    if ((channelFlags[channel] & 0x2) == 0) {
        return;
    }
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(noteStream->notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(noteStream->notes->next())) {
        if (channel == note->channel && activeNotes[channel][note->noteKey] == nullptr && note->releaseTimer < 0) {
            note->releaseTimer = 0;
        }
    }
}

bool MidiPcmStream::isNoteFinished(jvm::Ref<MidiNote> note) {
    if (note->stream != nullptr) {
        return false;
    }
    if (note->releaseTimer >= 0) {
        note->unlink();
        if (note->exclusiveGroup > 0 && exclusiveGroupNotes[note->channel][note->exclusiveGroup] == note) {
            exclusiveGroupNotes[note->channel][note->exclusiveGroup] = nullptr;
        }
    }
    return true;
}

void MidiPcmStream::reset() {
    JSYNCHRONIZED(monitor);
    stopPlayback(true);
}

void MidiPcmStream::setVolume(int vol) {
    JSYNCHRONIZED(monitor);
    volume = vol;
}

void MidiPcmStream::stopPlayback(bool reset) {
    JSYNCHRONIZED(monitor);
    midiDecoder->release();
    nextSong = nullptr;
    stopAllNotes(reset);
}

int MidiPcmStream::calculateVolume(jvm::Ref<MidiNote> note) {
    if (channelVolumeScalar[note->channel] == 0) {
        return 0;
    }
    jvm::Ref<MidiTrackState> state = note->trackState;
    int vol = (channelVolume[note->channel] * channelExpression[note->channel] + 4096) >> 13;
    int volSquared = (vol * vol + 16384) >> 15;
    int gainVol = (note->volumeGain * volSquared + 16384) >> 15;
    int masterVol = (gainVol * volume + 128) >> 8;
    vol = (channelVolumeScalar[note->channel] * masterVol + 128) >> 8;
    if (state->decayRate > 0) {
        vol = jvm::d2i((std::pow(0.5, (double)note->sustainTimer * 1.953125E-5 * (double)state->decayRate) * (double)vol + 0.5));
    }
    int envPos = 0;
    int envValue = 0;
    int prevKeyframe = 0;
    int nextKeyframe = 0;
    if (state->attackEnvelope != nullptr) {
        envPos = note->attackEnvelopePos;
        envValue = (int)state->attackEnvelope[note->attackEnvelopeIndex + 1];
        if (state->attackEnvelope.length() - 2 > note->attackEnvelopeIndex) {
            nextKeyframe = (state->attackEnvelope[note->attackEnvelopeIndex + 2] & 0xFF) << 8;
            prevKeyframe = (state->attackEnvelope[note->attackEnvelopeIndex] & 0xFF) << 8;
            envValue += jvm::idiv((state->attackEnvelope[note->attackEnvelopeIndex + 3] - envValue) * (envPos - prevKeyframe), (nextKeyframe - prevKeyframe));
        }
        vol = (envValue * vol + 32) >> 6;
    }
    if (note->releaseTimer > 0 && state->releaseEnvelope != nullptr) {
        envPos = note->releaseTimer;
        envValue = (int)state->releaseEnvelope[note->releaseEnvelopeIndex + 1];
        if (state->releaseEnvelope.length() - 2 > note->releaseEnvelopeIndex) {
            prevKeyframe = (state->releaseEnvelope[note->releaseEnvelopeIndex] & 0xFF) << 8;
            nextKeyframe = (state->releaseEnvelope[note->releaseEnvelopeIndex + 2] & 0xFF) << 8;
            envValue += jvm::idiv((envPos - prevKeyframe) * (-envValue + state->releaseEnvelope[note->releaseEnvelopeIndex + 3]), (nextKeyframe - prevKeyframe));
        }
        vol = (vol * envValue + 32) >> 6;
    }
    return vol;
}

jvm::Ref<PcmStream> MidiPcmStream::nextSubStream() {
    JSYNCHRONIZED(monitor);
    return nullptr;
}

} // namespace rt4
