// rt4/MidiNoteStream.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MidiNoteStream.h"

#include "rt4/AudioChannel.h"
#include "rt4/LinkedList.h"
#include "rt4/MidiInstrument.h"
#include "rt4/MidiNote.h"
#include "rt4/MidiPcmStream.h"
#include "rt4/MixerPcmStream.h"
#include "rt4/Node.h"
#include "rt4/PcmSound.h"
#include "rt4/PcmStream.h"
#include "rt4/SoundPcmStream.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MidiNoteStream --------------------------------------------------------

// client!te.<init> (Lclient!va;)V
MidiNoteStream::MidiNoteStream(jvm::Ref<MidiPcmStream> parent) {
    this->notes = jvm::jnew<LinkedList>();  // field initializer
    this->mixer = jvm::jnew<MixerPcmStream>();  // field initializer
    this->parent = parent;
}

MidiNoteStream::~MidiNoteStream() {
}

// client!te.d ()Lclient!qb;
jvm::Ref<PcmStream> MidiNoteStream::nextSubStream() {
    jvm::Ref<MidiNote> note;
    do {
        note = jvm::jcast<MidiNote>(this->notes->next());
        if (note == nullptr) {
            return nullptr;
        }
    } while (note->stream == nullptr);
    return note->stream;
}

// client!te.b ()Lclient!qb;
jvm::Ref<PcmStream> MidiNoteStream::firstSubStream() {
    jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(this->notes->head());
    if (note == nullptr) {
        return nullptr;
    } else if (note->stream == nullptr) {
        return this->nextSubStream();
    } else {
        return note->stream;
    }
}

// client!te.a (Lclient!mf;II)V
void MidiNoteStream::skip(jvm::Ref<MidiNote> instrument, jint len) {
    if ((this->parent->channelFlags[instrument->channel] & 0x4) != 0 && instrument->releaseTimer < 0) {
        jint detuneStep = jvm::idiv(this->parent->channelDetuneRatio[instrument->channel], AudioChannel::sampleRate);
        jint samplesUntilRetrigger = jvm::idiv((detuneStep + 1048575 - instrument->portamentoPos), detuneStep);
        instrument->portamentoPos = (detuneStep * len + instrument->portamentoPos) & 0xFFFFF;
        if (len >= samplesUntilRetrigger) {
            if (this->parent->channelSampleOffset[instrument->channel] == 0) {
                instrument->stream = [&]() -> jvm::Ref<SoundPcmStream> { jvm::Ref<PcmSound> seq1 = instrument->sound; jint seq2 = instrument->stream->getAbsoluteRate(); jint seq3 = instrument->stream->getVolume(); return SoundPcmStream::create(seq1, seq2, seq3, instrument->stream->getPan()); }();
            } else {
                instrument->stream = [&]() -> jvm::Ref<SoundPcmStream> { jvm::Ref<PcmSound> seq4 = instrument->sound; jint seq5 = instrument->stream->getAbsoluteRate(); return SoundPcmStream::create(seq4, seq5, 0, instrument->stream->getPan()); }();
                this->parent->applyLoopStartOffset(instrument, instrument->instrument->notePitchOffset[instrument->noteKey] < 0);
            }
            if (instrument->instrument->notePitchOffset[instrument->noteKey] < 0) {
                instrument->stream->setLoops(-1);
            }
            len = jvm::idiv(instrument->portamentoPos, detuneStep);
        }
    }
    instrument->stream->skip(len);
}

// client!te.a ()I
jint MidiNoteStream::getActiveChannelCount() {
    return 0;
}

// client!te.c (I)V
void MidiNoteStream::skip(jint len) {
    this->mixer->skip(len);
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(this->notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(this->notes->next())) {
        if (!this->parent->isNoteFinished(note)) {
            jint len2 = len;
            do {
                if (len2 <= note->retriggerDelay) {
                    this->skip(note, len2);
                    note->retriggerDelay -= len2;
                    break;
                }
                this->skip(note, note->retriggerDelay);
                len2 -= note->retriggerDelay;
            } while (!this->parent->advanceNoteEnvelope(len2, 0, note, nullptr));
        }
    }
}

// client!te.b ([III)V
void MidiNoteStream::read(jvm::JArray<jint> buf, jint offset, jint len) {
    this->mixer->read(buf, offset, len);
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(this->notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(this->notes->next())) {
        if (!this->parent->isNoteFinished(note)) {
            jint remaining = len;
            jint pos = offset;
            do {
                if (remaining <= note->retriggerDelay) {
                    this->readNoteWithRetrigger(buf, note, pos, remaining, pos + remaining);
                    note->retriggerDelay -= remaining;
                    break;
                }
                this->readNoteWithRetrigger(buf, note, pos, note->retriggerDelay, remaining + pos);
                remaining -= note->retriggerDelay;
                pos += note->retriggerDelay;
            } while (!this->parent->advanceNoteEnvelope(remaining, pos, note, buf));
        }
    }
}

// client!te.a ([ILclient!mf;IIIB)V
void MidiNoteStream::readNoteWithRetrigger(jvm::JArray<jint> buf, jvm::Ref<MidiNote> note, jint offset, jint len, jint end) {
    if ((this->parent->channelFlags[note->channel] & 0x4) != 0 && note->releaseTimer < 0) {
        jint detuneStep = jvm::idiv(this->parent->channelDetuneRatio[note->channel], AudioChannel::sampleRate);
        while (true) {
            jint samplesUntilRetrigger = jvm::idiv((detuneStep + 1048575 - note->portamentoPos), detuneStep);
            if (len < samplesUntilRetrigger) {
                note->portamentoPos += len * detuneStep;
                break;
            }
            len -= samplesUntilRetrigger;
            note->stream->read(buf, offset, samplesUntilRetrigger);
            jint fadeLen = AudioChannel::sampleRate / 100;
            jvm::Ref<SoundPcmStream> prevStream = note->stream;
            jint maxFadeLen = jvm::idiv(262144, detuneStep);
            if (maxFadeLen < fadeLen) {
                fadeLen = maxFadeLen;
            }
            note->portamentoPos += detuneStep * samplesUntilRetrigger - 1048576;
            if (this->parent->channelSampleOffset[note->channel] == 0) {
                note->stream = [&]() -> jvm::Ref<SoundPcmStream> { jvm::Ref<PcmSound> seq1 = note->sound; jint seq2 = prevStream->getAbsoluteRate(); jint seq3 = prevStream->getVolume(); return SoundPcmStream::create(seq1, seq2, seq3, prevStream->getPan()); }();
            } else {
                note->stream = [&]() -> jvm::Ref<SoundPcmStream> { jvm::Ref<PcmSound> seq4 = note->sound; jint seq5 = prevStream->getAbsoluteRate(); return SoundPcmStream::create(seq4, seq5, 0, prevStream->getPan()); }();
                this->parent->applyLoopStartOffset(note, note->instrument->notePitchOffset[note->noteKey] < 0);
                note->stream->fadeToVolume(fadeLen, prevStream->getVolume());
            }
            if (note->instrument->notePitchOffset[note->noteKey] < 0) {
                note->stream->setLoops(-1);
            }
            offset += samplesUntilRetrigger;
            prevStream->fadeOutAndRelease(fadeLen);
            prevStream->read(buf, offset, end - offset);
            if (prevStream->isTransitioning()) {
                this->mixer->addSubStream(prevStream);
            }
        }
    }
    note->stream->read(buf, offset, len);
}


} // namespace rt4
