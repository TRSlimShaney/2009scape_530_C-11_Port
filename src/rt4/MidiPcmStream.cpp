// rt4/MidiPcmStream.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- MidiPcmStream ---------------------------------------------------------

// client!va.<init> ()V
MidiPcmStream::MidiPcmStream() {
    jvm::CtorGuard ctorGuard_(this);  // `this` escapes during construction
    this->channelPan = jvm::JArray<jint>(16);  // field initializer
    this->defaultProgram = jvm::JArray<jint>(16);  // field initializer
    this->channelModulation = jvm::JArray<jint>(16);  // field initializer
    this->channelPitchBend = jvm::JArray<jint>(16);  // field initializer
    this->exclusiveGroupNotes = jvm::newArray2D<jvm::Ref<MidiNote> >(16, 128);  // field initializer
    this->channelProgram = jvm::JArray<jint>(16);  // field initializer
    this->channelRpnNrpn = jvm::JArray<jint>(16);  // field initializer
    this->channelDetuneRatio = jvm::JArray<jint>(16);  // field initializer
    this->channelVolume = jvm::JArray<jint>(16);  // field initializer
    this->channelExpression = jvm::JArray<jint>(16);  // field initializer
    this->channelFlags = jvm::JArray<jint>(16);  // field initializer
    this->channelVolumeScalar = jvm::JArray<jint>(16);  // field initializer
    this->channelDetuneValue = jvm::JArray<jint>(16);  // field initializer
    this->channelBankSelect = jvm::JArray<jint>(16);  // field initializer
    this->channelSampleOffset = jvm::JArray<jint>(16);  // field initializer
    this->activeNotes = jvm::newArray2D<jvm::Ref<MidiNote> >(16, 128);  // field initializer
    this->channelPitchBendRange = jvm::JArray<jint>(16);  // field initializer
    this->channelPortamentoTime = jvm::JArray<jint>(16);  // field initializer
    this->midiDecoder = jvm::jnew<MidiDecoder>();  // field initializer
    this->noteStream = jvm::jnew<MidiNoteStream>(jvm::Ref<MidiPcmStream>(this));  // field initializer
    this->instrumentCache = jvm::jnew<HashTable>(128);  // field initializer
    this->initChannelVolumeScalars();
    this->stopAllNotes(true);
}

MidiPcmStream::~MidiPcmStream() {
}

// client!va.a (Lclient!rf;ILclient!ve;Lclient!le;I)Z
jboolean MidiPcmStream::isSongReady(jvm::Ref<Song> song, jvm::Ref<Js5> js5, jvm::Ref<SoundBank> soundBank) {
    JSYNCHRONIZED(monitor);
    song->createPrograms();
    jboolean ready = true;
    jvm::JArray<jint> sampleRates = jvm::JArray<jint>{GlobalConfig::AUDIO_SAMPLE_RATE};
    for (jvm::Ref<ByteArrayNode> programNode = jvm::jcast<ByteArrayNode>(song->programs->head()); programNode != nullptr; programNode = jvm::jcast<ByteArrayNode>(song->programs->next())) {
        jint programId = (jint)programNode->key;
        jvm::Ref<MidiInstrument> instrument = jvm::jcast<MidiInstrument>(this->instrumentCache->get((jlong)programId));
        if (instrument == nullptr) {
            instrument = MidiInstrument::loadInstrument(js5, programId);
            if (instrument == nullptr) {
                ready = false;
                continue;
            }
            this->instrumentCache->put(instrument, (jlong)programId);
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

// client!va.d (B)V
void MidiPcmStream::releaseInstruments() {
    JSYNCHRONIZED(monitor);
    for (jvm::Ref<MidiInstrument> instrument = jvm::jcast<MidiInstrument>(this->instrumentCache->head()); instrument != nullptr; instrument = jvm::jcast<MidiInstrument>(this->instrumentCache->next())) {
        instrument->freeSoundTable();
    }
}

// client!va.a (III)V
void MidiPcmStream::resetPercussionChannel() {
    this->defaultProgram[9] = 128;
    this->channelBankSelect[9] = 128;
    this->programChange(128, 9);
}

// client!va.d (I)Z
jboolean MidiPcmStream::isValid() {
    JSYNCHRONIZED(monitor);
    return this->midiDecoder->isValid();
}

// client!va.a (ZLclient!rf;ZB)V
void MidiPcmStream::loadSong(jboolean looping, jvm::Ref<Song> song, jboolean reset) {
    JSYNCHRONIZED(monitor);
    this->stopPlayback(reset);
    this->midiDecoder->init(song->midiBytes);
    this->loop = looping;
    this->elapsedTimeMicros = INT64_C(0);
    jint trackCount = this->midiDecoder->getTrackCount();
    for (jint i = 0; i < trackCount; i++) {
        this->midiDecoder->loadTrackPosition(i);
        this->midiDecoder->addDeltaTime(i);
        this->midiDecoder->saveTrackPosition(i);
    }
    this->currentTrack = this->midiDecoder->getNextTrack();
    this->currentTick = this->midiDecoder->times[this->currentTrack];
    this->currentTimeMicros = this->midiDecoder->getTimeMillis(this->currentTick);
}

// client!va.b (III)V
void MidiPcmStream::setPitchBend(jint channel, jint value) {
    this->channelPitchBend[channel] = value;
}

// client!va.a ()I
jint MidiPcmStream::getActiveChannelCount() {
    JSYNCHRONIZED(monitor);
    return 0;
}

// client!va.a (IZI)V
void MidiPcmStream::setChannelPressure(jint channel, jint pressure) {
}

// client!va.a (BII)V
void MidiPcmStream::init() {
    JSYNCHRONIZED(monitor);
    this->resetPercussionChannel();
}

// client!va.c (II)V
void MidiPcmStream::resetAllControllers(jint channel) {
    if (channel < 0) {
        for (jint i = 0; i < 16; i++) {
            this->resetAllControllers(i);
        }
        return;
    }
    this->channelVolume[channel] = 12800;
    this->channelPan[channel] = 8192;
    this->channelExpression[channel] = 16383;
    this->channelPitchBend[channel] = 8192;
    this->channelModulation[channel] = 0;
    this->channelPortamentoTime[channel] = 8192;
    this->releaseOrphanedPortamentoNotes(channel);
    this->releaseCustomHoldPedal(channel);
    this->channelFlags[channel] = 0;
    this->channelRpnNrpn[channel] = 32767;
    this->channelPitchBendRange[channel] = 256;
    this->channelSampleOffset[channel] = 0;
    this->setDetune(channel, 8192);
}

// client!va.a (BI)V
void MidiPcmStream::allSoundOff(jint channel) {
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(this->noteStream->notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(this->noteStream->notes->next())) {
        if ((channel < 0) || (note->channel == channel)) {
            if (note->stream != nullptr) {
                note->stream->fadeOutAndRelease(AudioChannel::sampleRate / 100);
                if (note->stream->isTransitioning()) {
                    this->noteStream->mixer->addSubStream(note->stream);
                }
                note->release();
            }
            if (note->releaseTimer < 0) {
                this->activeNotes[note->channel][note->noteKey] = nullptr;
            }
            note->unlink();
        }
    }
}

// client!va.b (BII)V
void MidiPcmStream::setDetune(jint channel, jint value) {
    this->channelDetuneValue[channel] = value;
    this->channelDetuneRatio[channel] = jvm::d2i((std::pow(2.0, (jdouble)value * 5.4931640625E-4) * 2097152.0 + 0.5));
}

// client!va.c (III)V
void MidiPcmStream::initChannelVolumeScalars() {
    JSYNCHRONIZED(monitor);
    for (jint i = 0; i < 16; i++) {
        this->channelVolumeScalar[i] = 256;
    }
}

// client!va.d (III)V
void MidiPcmStream::programChange(jint program, jint channel) {
    if (this->channelProgram[channel] != program) {
        this->channelProgram[channel] = program;
        for (jint i = 0; i < 128; i++) {
            this->exclusiveGroupNotes[channel][i] = nullptr;
        }
    }
}

// client!va.e (I)V
void MidiPcmStream::clearInstruments() {
    JSYNCHRONIZED(monitor);
    for (jvm::Ref<MidiInstrument> instrument = jvm::jcast<MidiInstrument>(this->instrumentCache->head()); instrument != nullptr; instrument = jvm::jcast<MidiInstrument>(this->instrumentCache->next())) {
        instrument->unlink();
    }
}

// client!va.a (IIII)V
void MidiPcmStream::noteOn(jint velocity, jint channel, jint key) {
    this->noteOff(key, 64, channel);
    if ((this->channelFlags[channel] & 0x2) != 0) {
        for (jvm::Ref<MidiNote> portaNote = jvm::jcast<MidiNote>(this->noteStream->notes->tail()); portaNote != nullptr; portaNote = jvm::jcast<MidiNote>(this->noteStream->notes->prev())) {
            if (channel == portaNote->channel && portaNote->releaseTimer < 0) {
                this->activeNotes[channel][portaNote->noteKey] = nullptr;
                this->activeNotes[channel][key] = portaNote;
                jint currentPitch = portaNote->basePitch + ((portaNote->pitchModifier * portaNote->pitchDelta) >> 12);
                portaNote->pitchModifier = 4096;
                portaNote->basePitch += (key - portaNote->noteKey) << 8;
                portaNote->pitchDelta = currentPitch - portaNote->basePitch;
                portaNote->noteKey = key;
                return;
            }
        }
    }
    jvm::Ref<MidiInstrument> instrument = jvm::jcast<MidiInstrument>(this->instrumentCache->get((jlong)this->channelProgram[channel]));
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
    note->exclusiveGroup = (jint)instrument->noteExclusiveGroup[key];
    note->noteKey = key;
    note->volumeGain = (instrument->noteVolume[key] * velocity * velocity * instrument->volumeMultiplier + 1024) >> 11;
    note->pan = instrument->notePan[key] & 0xFF;
    note->basePitch = (key << 8) - (instrument->notePitchOffset[key] & 0x7FFF);
    note->releaseTimer = -1;
    note->attackEnvelopePos = 0;
    note->releaseEnvelopeIndex = 0;
    note->sustainTimer = 0;
    note->attackEnvelopeIndex = 0;
    if (this->channelSampleOffset[channel] == 0) {
        note->stream = [&]() -> jvm::Ref<SoundPcmStream> { jint seq1 = this->calculatePitch(note); jint seq2 = this->calculateVolume(note); return SoundPcmStream::create(sound, seq1, seq2, this->calculatePan(note)); }();
    } else {
        note->stream = [&]() -> jvm::Ref<SoundPcmStream> { jint seq3 = this->calculatePitch(note); return SoundPcmStream::create(sound, seq3, 0, this->calculatePan(note)); }();
        this->applyLoopStartOffset(note, instrument->notePitchOffset[key] < 0);
    }
    if (instrument->notePitchOffset[key] < 0) {
        note->stream->setLoops(-1);
    }
    if (note->exclusiveGroup >= 0) {
        jvm::Ref<MidiNote> prevNote = this->exclusiveGroupNotes[channel][note->exclusiveGroup];
        if (prevNote != nullptr && prevNote->releaseTimer < 0) {
            this->activeNotes[channel][prevNote->noteKey] = nullptr;
            prevNote->releaseTimer = 0;
        }
        this->exclusiveGroupNotes[channel][note->exclusiveGroup] = note;
    }
    this->noteStream->notes->addTail(note);
    this->activeNotes[channel][key] = note;
}

// client!va.b (BI)V
void MidiPcmStream::dispatchMidiEvent(jint event) {
    jint status = event & 0xF0;
    jint channel = 0;
    jint data1 = 0;
    jint data2 = 0;
    if (status == 128) {
        channel = event & 0xF;
        data2 = (event >> 16) & 0x7F;
        data1 = (event >> 8) & 0x7F;
        this->noteOff(data1, data2, channel);
    } else if (status == 144) {
        data1 = (event >> 8) & 0x7F;
        channel = event & 0xF;
        data2 = (event >> 16) & 0x7F;
        if (data2 > 0) {
            this->noteOn(data2, channel, data1);
        } else {
            this->noteOff(data1, 64, channel);
        }
    } else if (status == 160) {
        channel = event & 0xF;
        data1 = (event >> 8) & 0x7F;
        data2 = (event >> 16) & 0x7F;
        this->setPolyphonicAftertouch(data2, data1, channel);
    } else if (status == 176) {
        data1 = (event >> 8) & 0x7F;
        channel = event & 0xF;
        data2 = (event >> 16) & 0x7F;
        if (data1 == 0) {
            this->channelBankSelect[channel] = (data2 << 14) + (this->channelBankSelect[channel] & -2080769);
        }
        if (data1 == 32) {
            this->channelBankSelect[channel] = (this->channelBankSelect[channel] & -16257) + (data2 << 7);
        }
        if (data1 == 1) {
            this->channelModulation[channel] = (data2 << 7) + (this->channelModulation[channel] & -16257);
        }
        if (data1 == 33) {
            this->channelModulation[channel] = (this->channelModulation[channel] & -128) + data2;
        }
        if (data1 == 5) {
            this->channelPortamentoTime[channel] = (this->channelPortamentoTime[channel] & -16257) + (data2 << 7);
        }
        if (data1 == 37) {
            this->channelPortamentoTime[channel] = data2 + (this->channelPortamentoTime[channel] & -128);
        }
        if (data1 == 7) {
            this->channelVolume[channel] = (data2 << 7) + (this->channelVolume[channel] & -16257);
        }
        if (data1 == 39) {
            this->channelVolume[channel] = (this->channelVolume[channel] & -128) + data2;
        }
        if (data1 == 10) {
            this->channelPan[channel] = (this->channelPan[channel] & -16257) + (data2 << 7);
        }
        if (data1 == 42) {
            this->channelPan[channel] = data2 + (this->channelPan[channel] & -128);
        }
        if (data1 == 11) {
            this->channelExpression[channel] = (this->channelExpression[channel] & -16257) + (data2 << 7);
        }
        if (data1 == 43) {
            this->channelExpression[channel] = data2 + (this->channelExpression[channel] & -128);
        }
        if (data1 == 64) {
            if (data2 >= 64) {
                this->channelFlags[channel] |= 0x1;
            } else {
                this->channelFlags[channel] &= -2;
            }
        }
        if (data1 == 65) {
            if (data2 < 64) {
                this->releaseOrphanedPortamentoNotes(channel);
                this->channelFlags[channel] &= -3;
            } else {
                this->channelFlags[channel] |= 0x2;
            }
        }
        if (data1 == 99) {
            this->channelRpnNrpn[channel] = (data2 << 7) + (this->channelRpnNrpn[channel] & 0x7F);
        }
        if (data1 == 98) {
            this->channelRpnNrpn[channel] = (this->channelRpnNrpn[channel] & 0x3F80) + data2;
        }
        if (data1 == 101) {
            this->channelRpnNrpn[channel] = (data2 << 7) + (this->channelRpnNrpn[channel] & 0x7F) + 16384;
        }
        if (data1 == 100) {
            this->channelRpnNrpn[channel] = data2 + (this->channelRpnNrpn[channel] & 0x3F80) + 16384;
        }
        if (data1 == 120) {
            this->allSoundOff(channel);
        }
        if (data1 == 121) {
            this->resetAllControllers(channel);
        }
        if (data1 == 123) {
            this->allNotesOff(channel);
        }
        jint rpn = 0;
        if (data1 == 6) {
            rpn = this->channelRpnNrpn[channel];
            if (rpn == 16384) {
                this->channelPitchBendRange[channel] = (this->channelPitchBendRange[channel] & -16257) + (data2 << 7);
            }
        }
        if (data1 == 38) {
            rpn = this->channelRpnNrpn[channel];
            if (rpn == 16384) {
                this->channelPitchBendRange[channel] = (this->channelPitchBendRange[channel] & -128) + data2;
            }
        }
        if (data1 == 16) {
            this->channelSampleOffset[channel] = (this->channelSampleOffset[channel] & -16257) + (data2 << 7);
        }
        if (data1 == 48) {
            this->channelSampleOffset[channel] = (this->channelSampleOffset[channel] & -128) + data2;
        }
        if (data1 == 81) {
            if (data2 >= 64) {
                this->channelFlags[channel] |= 0x4;
            } else {
                this->releaseCustomHoldPedal(channel);
                this->channelFlags[channel] &= -5;
            }
        }
        if (data1 == 17) {
            this->setDetune(channel, (data2 << 7) + (this->channelDetuneValue[channel] & -16257));
        }
        if (data1 == 49) {
            this->setDetune(channel, (this->channelDetuneValue[channel] & -128) + data2);
        }
    } else if (status == 192) {
        data1 = (event >> 8) & 0x7F;
        channel = event & 0xF;
        this->programChange(this->channelBankSelect[channel] + data1, channel);
    } else if (status == 208) {
        channel = event & 0xF;
        data1 = (event >> 8) & 0x7F;
        this->setChannelPressure(channel, data1);
    } else if (status == 224) {
        channel = event & 0xF;
        data1 = ((event >> 9) & 0x3F80) + ((event & 0x7FBE) >> 8);
        this->setPitchBend(channel, data1);
    } else {
        status = event & 0xFF;
        if (status == 255) {
            this->stopAllNotes(true);
        }
    }
}

// client!va.d (II)V
void MidiPcmStream::allNotesOff(jint channel) {
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(this->noteStream->notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(this->noteStream->notes->next())) {
        if (((channel < 0) || (channel == note->channel)) && note->releaseTimer < 0) {
            this->activeNotes[note->channel][note->noteKey] = nullptr;
            note->releaseTimer = 0;
        }
    }
}

// client!va.a (ZLclient!rf;I)V
void MidiPcmStream::playSong(jboolean looping, jvm::Ref<Song> song) {
    JSYNCHRONIZED(monitor);
    this->loadSong(looping, song, true);
}

// client!va.b ([III)V
void MidiPcmStream::read(jvm::JArray<jint> buffer, jint offset, jint length) {
    JSYNCHRONIZED(monitor);
    if (this->midiDecoder->isValid()) {
        jint tickLength = jvm::idiv(this->midiDecoder->division * this->TEMPO_SCALE, AudioChannel::sampleRate);
        do {
            jlong endTime = this->elapsedTimeMicros + (jlong)length * (jlong)tickLength;
            if (this->currentTimeMicros - endTime >= INT64_C(0)) {
                this->elapsedTimeMicros = endTime;
                break;
            }
            jint samplesToAdvance = (jint)(jvm::ldiv((this->currentTimeMicros + (jlong)tickLength - this->elapsedTimeMicros - INT64_C(1)), (jlong)tickLength));
            this->elapsedTimeMicros += (jlong)tickLength * (jlong)samplesToAdvance;
            this->noteStream->read(buffer, offset, samplesToAdvance);
            length -= samplesToAdvance;
            offset += samplesToAdvance;
            this->advanceSequencer();
        } while (this->midiDecoder->isValid());
    }
    this->noteStream->read(buffer, offset, length);
}

// client!va.a (IILclient!mf;B[I)Z
jboolean MidiPcmStream::advanceNoteEnvelope(jint samplesToRead, jint bufferOffset, jvm::Ref<MidiNote> note, jvm::JArray<jint> buffer) {
    note->retriggerDelay = AudioChannel::sampleRate / 100;
    if (note->releaseTimer >= 0 && ((note->stream == nullptr) || note->stream->isOutOfBounds())) {
        note->release();
        note->unlink();
        if (note->exclusiveGroup > 0 && note == this->exclusiveGroupNotes[note->channel][note->exclusiveGroup]) {
            this->exclusiveGroupNotes[note->channel][note->exclusiveGroup] = nullptr;
        }
        return true;
    }
    jint portamento = note->pitchModifier;
    if (portamento > 0) {
        portamento -= jvm::d2i((std::pow(2.0, (jdouble)this->channelPortamentoTime[note->channel] * 4.921259842519685E-4) * 16.0 + 0.5));
        if (portamento < 0) {
            portamento = 0;
        }
        note->pitchModifier = portamento;
    }
    note->stream->setRate(this->calculatePitch(note));
    jvm::Ref<MidiTrackState> state = note->trackState;
    note->vibratoPhase += state->vibratoSpeed;
    note->tickCount++;
    jdouble pitchFactor = (jdouble)(((note->noteKey - 60) << 8) + ((note->pitchModifier * note->pitchDelta) >> 12)) * 5.086263020833333E-6;
    jboolean shouldRelease = false;
    if (state->decayRate > 0) {
        if (state->sustainRate > 0) {
            note->sustainTimer += jvm::d2i((std::pow(2.0, pitchFactor * (jdouble)state->sustainRate) * 128.0 + 0.5));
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
            note->attackEnvelopePos += jvm::d2i((std::pow(2.0, (jdouble)state->attackRate * pitchFactor) * 128.0 + 0.5));
        }
        while (note->attackEnvelopeIndex < state->attackEnvelope.length() - 2 && note->attackEnvelopePos > (state->attackEnvelope[note->attackEnvelopeIndex + 2] & 0xFF) << 8) {
            note->attackEnvelopeIndex += 2;
        }
        if (state->attackEnvelope.length() - 2 == note->attackEnvelopeIndex && state->attackEnvelope[note->attackEnvelopeIndex + 1] == 0) {
            shouldRelease = true;
        }
    }
    if (note->releaseTimer >= 0 && state->releaseEnvelope != nullptr && (this->channelFlags[note->channel] & 0x1) == 0 && ((note->exclusiveGroup < 0) || (this->exclusiveGroupNotes[note->channel][note->exclusiveGroup] != note))) {
        if (state->releaseRate > 0) {
            note->releaseTimer += jvm::d2i((std::pow(2.0, (jdouble)state->releaseRate * pitchFactor) * 128.0 + 0.5));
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
        [&]() { jvm::Ref<SoundPcmStream> seq1 = note->stream; jint seq2 = note->retriggerDelay; jint seq3 = this->calculateVolume(note); seq1->fadeToVolumeAndPan(seq2, seq3, this->calculatePan(note)); }();
        return false;
    }
    note->stream->fadeOutAndRelease(note->retriggerDelay);
    if (buffer == nullptr) {
        note->stream->skip(samplesToRead);
    } else {
        note->stream->read(buffer, bufferOffset, samplesToRead);
    }
    if (note->stream->isTransitioning()) {
        this->noteStream->mixer->addSubStream(note->stream);
    }
    note->release();
    if (note->releaseTimer >= 0) {
        note->unlink();
        if (note->exclusiveGroup > 0 && this->exclusiveGroupNotes[note->channel][note->exclusiveGroup] == note) {
            this->exclusiveGroupNotes[note->channel][note->exclusiveGroup] = nullptr;
        }
    }
    return true;
}

// client!va.b ()Lclient!qb;
jvm::Ref<PcmStream> MidiPcmStream::firstSubStream() {
    JSYNCHRONIZED(monitor);
    return this->noteStream;
}

// client!va.a (BIII)V
void MidiPcmStream::noteOff(jint key, jint velocity, jint channel) {
    jvm::Ref<MidiNote> note = this->activeNotes[channel][key];
    if (note == nullptr) {
        return;
    }
    this->activeNotes[channel][key] = nullptr;
    if ((this->channelFlags[channel] & 0x2) == 0) {
        note->releaseTimer = 0;
        return;
    }
    for (jvm::Ref<MidiNote> other = jvm::jcast<MidiNote>(this->noteStream->notes->head()); other != nullptr; other = jvm::jcast<MidiNote>(this->noteStream->notes->next())) {
        if (other->channel == note->channel && other->releaseTimer < 0 && other != note) {
            note->releaseTimer = 0;
            break;
        }
    }
}

// client!va.f (I)V
void MidiPcmStream::advanceSequencer() {
    jint track = this->currentTrack;
    jint tick = this->currentTick;
    jlong timeMicros = this->currentTimeMicros;
    if (this->nextSong != nullptr && tick == this->crossfadeTick) {
        this->loadSong(this->loop, this->nextSong, this->crossfadeReset);
        this->advanceSequencer();
        return;
    }
    while (this->currentTick == tick) {
        while (tick == this->midiDecoder->times[track]) {
            this->midiDecoder->loadTrackPosition(track);
            jint event = this->midiDecoder->getNextEvent(track);
            if (event == 1) {
                this->midiDecoder->loadEndOfTrackPosition();
                this->midiDecoder->saveTrackPosition(track);
                if (this->midiDecoder->hasNextTrack()) {
                    if (this->nextSong != nullptr) {
                        this->playSong(this->loop, this->nextSong);
                        this->advanceSequencer();
                        return;
                    }
                    if (!this->loop || (tick == 0)) {
                        this->stopAllNotes(true);
                        this->midiDecoder->release();
                        return;
                    }
                    this->midiDecoder->setStartMillis(timeMicros);
                }
                break;
            }
            if ((event & 0x80) != 0) {
                this->dispatchMidiEvent(event);
            }
            this->midiDecoder->addDeltaTime(track);
            this->midiDecoder->saveTrackPosition(track);
        }
        track = this->midiDecoder->getNextTrack();
        tick = this->midiDecoder->times[track];
        timeMicros = this->midiDecoder->getTimeMillis(tick);
    }
    this->currentTrack = track;
    this->currentTimeMicros = timeMicros;
    this->currentTick = tick;
    if (this->nextSong != nullptr && tick > this->crossfadeTick) {
        this->currentTrack = -1;
        this->currentTick = this->crossfadeTick;
        this->currentTimeMicros = this->midiDecoder->getTimeMillis(this->currentTick);
    }
}

// client!va.b (IIII)V
void MidiPcmStream::setPolyphonicAftertouch(jint pressure, jint key, jint channel) {
}

// client!va.a (ILclient!mf;)I
jint MidiPcmStream::calculatePan(jvm::Ref<MidiNote> note) {
    jint pan = this->channelPan[note->channel];
    return pan < 8192 ? (note->pan * pan + 32) >> 6 : 16384 - (((128 - note->pan) * (-pan + 16384) + 32) >> 6);
}

// client!va.c (I)V
void MidiPcmStream::skip(jint length) {
    JSYNCHRONIZED(monitor);
    if (this->midiDecoder->isValid()) {
        jint tickLength = jvm::idiv(this->midiDecoder->division * this->TEMPO_SCALE, AudioChannel::sampleRate);
        do {
            jlong endTime = this->elapsedTimeMicros + (jlong)length * (jlong)tickLength;
            if (this->currentTimeMicros - endTime >= INT64_C(0)) {
                this->elapsedTimeMicros = endTime;
                break;
            }
            jint samplesToSkip = (jint)(jvm::ldiv(((jlong)tickLength + this->currentTimeMicros - this->elapsedTimeMicros - INT64_C(1)), (jlong)tickLength));
            length -= samplesToSkip;
            this->elapsedTimeMicros += (jlong)samplesToSkip * (jlong)tickLength;
            this->noteStream->skip(samplesToSkip);
            this->advanceSequencer();
        } while (this->midiDecoder->isValid());
    }
    this->noteStream->skip(length);
}

// client!va.e (II)V
void MidiPcmStream::releaseCustomHoldPedal(jint channel) {
    if ((this->channelFlags[channel] & 0x4) == 0) {
        return;
    }
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(this->noteStream->notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(this->noteStream->notes->next())) {
        if (note->channel == channel) {
            note->portamentoPos = 0;
        }
    }
}

// client!va.a (BLclient!mf;)I
jint MidiPcmStream::calculatePitch(jvm::Ref<MidiNote> note) {
    jvm::Ref<MidiTrackState> state = note->trackState;
    jint pitch = ((note->pitchDelta * note->pitchModifier) >> 12) + note->basePitch;
    pitch += (this->channelPitchBendRange[note->channel] * (this->channelPitchBend[note->channel] - 8192)) >> 12;
    jint result = 0;
    if (state->vibratoSpeed > 0 && ((state->vibratoDepth > 0) || (this->channelModulation[note->channel] > 0))) {
        result = state->vibratoDepth << 2;
        jint delay = state->vibratoDelay << 1;
        if (delay > note->tickCount) {
            result = jvm::idiv(note->tickCount * result, delay);
        }
        result += this->channelModulation[note->channel] >> 7;
        jdouble vibratoSin = std::sin((jdouble)(note->vibratoPhase & 0x1FF) * 0.01227184630308513);
        pitch += jvm::d2i(((jdouble)result * vibratoSin));
    }
    result = jvm::d2i(((jdouble)(note->sound->rate * 256) * std::pow(2.0, (jdouble)pitch * 3.255208333333333E-4) / (jdouble)AudioChannel::sampleRate + 0.5));
    return result >= 1 ? result : 1;
}

// client!va.a (Z)I
jint MidiPcmStream::getVolume() {
    return this->volume;
}

// client!va.a (ZB)V
void MidiPcmStream::stopAllNotes(jboolean forceSoundOff) {
    if (forceSoundOff) {
        this->allSoundOff(-1);
    } else {
        this->allNotesOff(-1);
    }
    this->resetAllControllers(-1);
    jint i = 0;
    for (i = 0; i < 16; i++) {
        this->channelProgram[i] = this->defaultProgram[i];
    }
    for (i = 0; i < 16; i++) {
        this->channelBankSelect[i] = this->defaultProgram[i] & -128;
    }
}

// client!va.a (Lclient!mf;ZB)V
void MidiPcmStream::applyLoopStartOffset(jvm::Ref<MidiNote> note, jboolean isPingPong) {
    jint sampleLen = note->sound->samples.length();
    jint offset = 0;
    if (isPingPong && note->sound->pingPongLoop) {
        jint mirroredLen = sampleLen + sampleLen - note->sound->start;
        sampleLen <<= 8;
        offset = (jint)(((jlong)mirroredLen * (jlong)this->channelSampleOffset[note->channel]) >> 6);
        if (offset >= sampleLen) {
            note->stream->reverseDirection();
            offset = sampleLen + sampleLen - offset - 1;
        }
    } else {
        offset = (jint)(((jlong)sampleLen * (jlong)this->channelSampleOffset[note->channel]) >> 6);
    }
    note->stream->setSamplePosition(offset);
}

// client!va.f (II)V
void MidiPcmStream::releaseOrphanedPortamentoNotes(jint channel) {
    if ((this->channelFlags[channel] & 0x2) == 0) {
        return;
    }
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(this->noteStream->notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(this->noteStream->notes->next())) {
        if (channel == note->channel && this->activeNotes[channel][note->noteKey] == nullptr && note->releaseTimer < 0) {
            note->releaseTimer = 0;
        }
    }
}

// client!va.a (Lclient!mf;I)Z
jboolean MidiPcmStream::isNoteFinished(jvm::Ref<MidiNote> note) {
    if (note->stream != nullptr) {
        return false;
    }
    if (note->releaseTimer >= 0) {
        note->unlink();
        if (note->exclusiveGroup > 0 && this->exclusiveGroupNotes[note->channel][note->exclusiveGroup] == note) {
            this->exclusiveGroupNotes[note->channel][note->exclusiveGroup] = nullptr;
        }
    }
    return true;
}

// client!va.f (B)V
void MidiPcmStream::reset() {
    JSYNCHRONIZED(monitor);
    this->stopPlayback(true);
}

// client!va.g (II)V
void MidiPcmStream::setVolume(jint vol) {
    JSYNCHRONIZED(monitor);
    this->volume = vol;
}

// client!va.b (ZB)V
void MidiPcmStream::stopPlayback(jboolean reset) {
    JSYNCHRONIZED(monitor);
    this->midiDecoder->release();
    this->nextSong = nullptr;
    this->stopAllNotes(reset);
}

// client!va.b (BLclient!mf;)I
jint MidiPcmStream::calculateVolume(jvm::Ref<MidiNote> note) {
    if (this->channelVolumeScalar[note->channel] == 0) {
        return 0;
    }
    jvm::Ref<MidiTrackState> state = note->trackState;
    jint vol = (this->channelVolume[note->channel] * this->channelExpression[note->channel] + 4096) >> 13;
    jint volSquared = (vol * vol + 16384) >> 15;
    jint gainVol = (note->volumeGain * volSquared + 16384) >> 15;
    jint masterVol = (gainVol * this->volume + 128) >> 8;
    vol = (this->channelVolumeScalar[note->channel] * masterVol + 128) >> 8;
    if (state->decayRate > 0) {
        vol = jvm::d2i((std::pow(0.5, (jdouble)note->sustainTimer * 1.953125E-5 * (jdouble)state->decayRate) * (jdouble)vol + 0.5));
    }
    jint envPos = 0;
    jint envValue = 0;
    jint prevKeyframe = 0;
    jint nextKeyframe = 0;
    if (state->attackEnvelope != nullptr) {
        envPos = note->attackEnvelopePos;
        envValue = (jint)state->attackEnvelope[note->attackEnvelopeIndex + 1];
        if (state->attackEnvelope.length() - 2 > note->attackEnvelopeIndex) {
            nextKeyframe = (state->attackEnvelope[note->attackEnvelopeIndex + 2] & 0xFF) << 8;
            prevKeyframe = (state->attackEnvelope[note->attackEnvelopeIndex] & 0xFF) << 8;
            envValue += jvm::idiv((state->attackEnvelope[note->attackEnvelopeIndex + 3] - envValue) * (envPos - prevKeyframe), (nextKeyframe - prevKeyframe));
        }
        vol = (envValue * vol + 32) >> 6;
    }
    if (note->releaseTimer > 0 && state->releaseEnvelope != nullptr) {
        envPos = note->releaseTimer;
        envValue = (jint)state->releaseEnvelope[note->releaseEnvelopeIndex + 1];
        if (state->releaseEnvelope.length() - 2 > note->releaseEnvelopeIndex) {
            prevKeyframe = (state->releaseEnvelope[note->releaseEnvelopeIndex] & 0xFF) << 8;
            nextKeyframe = (state->releaseEnvelope[note->releaseEnvelopeIndex + 2] & 0xFF) << 8;
            envValue += jvm::idiv((envPos - prevKeyframe) * (-envValue + state->releaseEnvelope[note->releaseEnvelopeIndex + 3]), (nextKeyframe - prevKeyframe));
        }
        vol = (vol * envValue + 32) >> 6;
    }
    return vol;
}

// client!va.d ()Lclient!qb;
jvm::Ref<PcmStream> MidiPcmStream::nextSubStream() {
    JSYNCHRONIZED(monitor);
    return nullptr;
}


} // namespace rt4
