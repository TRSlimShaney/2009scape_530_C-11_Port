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

MidiNoteStream::MidiNoteStream(jvm::Ref<MidiPcmStream> parent) {
    notes = jvm::jnew<LinkedList>();
    mixer = jvm::jnew<MixerPcmStream>();
    this->parent = parent;
}

MidiNoteStream::~MidiNoteStream() {
}

jvm::Ref<PcmStream> MidiNoteStream::nextSubStream() {
    jvm::Ref<MidiNote> note;
    do {
        note = jvm::jcast<MidiNote>(notes->next());
        if (note == nullptr) {
            return nullptr;
        }
    } while (note->stream == nullptr);
    return note->stream;
}

jvm::Ref<PcmStream> MidiNoteStream::firstSubStream() {
    jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(notes->head());
    if (note == nullptr) {
        return nullptr;
    } else if (note->stream == nullptr) {
        return nextSubStream();
    } else {
        return note->stream;
    }
}

void MidiNoteStream::skip(jvm::Ref<MidiNote> instrument, int len) {
    if ((parent->channelFlags[instrument->channel] & 0x4) != 0 && instrument->releaseTimer < 0) {
        int detuneStep = jvm::idiv(parent->channelDetuneRatio[instrument->channel], AudioChannel::sampleRate);
        int samplesUntilRetrigger = jvm::idiv((detuneStep + 1048575 - instrument->portamentoPos), detuneStep);
        instrument->portamentoPos = (detuneStep * len + instrument->portamentoPos) & 0xFFFFF;
        if (len >= samplesUntilRetrigger) {
            if (parent->channelSampleOffset[instrument->channel] == 0) {
                instrument->stream = [&]() -> jvm::Ref<SoundPcmStream> { jvm::Ref<PcmSound> seq1 = instrument->sound; int seq2 = instrument->stream->getAbsoluteRate(); int seq3 = instrument->stream->getVolume(); return SoundPcmStream::create(seq1, seq2, seq3, instrument->stream->getPan()); }();
            } else {
                instrument->stream = [&]() -> jvm::Ref<SoundPcmStream> { jvm::Ref<PcmSound> seq4 = instrument->sound; int seq5 = instrument->stream->getAbsoluteRate(); return SoundPcmStream::create(seq4, seq5, 0, instrument->stream->getPan()); }();
                parent->applyLoopStartOffset(instrument, instrument->instrument->notePitchOffset[instrument->noteKey] < 0);
            }
            if (instrument->instrument->notePitchOffset[instrument->noteKey] < 0) {
                instrument->stream->setLoops(-1);
            }
            len = jvm::idiv(instrument->portamentoPos, detuneStep);
        }
    }
    instrument->stream->skip(len);
}

int MidiNoteStream::getActiveChannelCount() {
    return 0;
}

void MidiNoteStream::skip(int len) {
    mixer->skip(len);
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(notes->next())) {
        if (!parent->isNoteFinished(note)) {
            int len2 = len;
            do {
                if (len2 <= note->retriggerDelay) {
                    skip(note, len2);
                    note->retriggerDelay -= len2;
                    break;
                }
                skip(note, note->retriggerDelay);
                len2 -= note->retriggerDelay;
            } while (!parent->advanceNoteEnvelope(len2, 0, note, nullptr));
        }
    }
}

void MidiNoteStream::read(jvm::JArray<int> buf, int offset, int len) {
    mixer->read(buf, offset, len);
    for (jvm::Ref<MidiNote> note = jvm::jcast<MidiNote>(notes->head()); note != nullptr; note = jvm::jcast<MidiNote>(notes->next())) {
        if (!parent->isNoteFinished(note)) {
            int remaining = len;
            int pos = offset;
            do {
                if (remaining <= note->retriggerDelay) {
                    readNoteWithRetrigger(buf, note, pos, remaining, pos + remaining);
                    note->retriggerDelay -= remaining;
                    break;
                }
                readNoteWithRetrigger(buf, note, pos, note->retriggerDelay, remaining + pos);
                remaining -= note->retriggerDelay;
                pos += note->retriggerDelay;
            } while (!parent->advanceNoteEnvelope(remaining, pos, note, buf));
        }
    }
}

void MidiNoteStream::readNoteWithRetrigger(jvm::JArray<int> buf, jvm::Ref<MidiNote> note, int offset, int len, int end) {
    if ((parent->channelFlags[note->channel] & 0x4) != 0 && note->releaseTimer < 0) {
        int detuneStep = jvm::idiv(parent->channelDetuneRatio[note->channel], AudioChannel::sampleRate);
        while (true) {
            int samplesUntilRetrigger = jvm::idiv((detuneStep + 1048575 - note->portamentoPos), detuneStep);
            if (len < samplesUntilRetrigger) {
                note->portamentoPos += len * detuneStep;
                break;
            }
            len -= samplesUntilRetrigger;
            note->stream->read(buf, offset, samplesUntilRetrigger);
            int fadeLen = AudioChannel::sampleRate / 100;
            jvm::Ref<SoundPcmStream> prevStream = note->stream;
            int maxFadeLen = jvm::idiv(262144, detuneStep);
            if (maxFadeLen < fadeLen) {
                fadeLen = maxFadeLen;
            }
            note->portamentoPos += detuneStep * samplesUntilRetrigger - 1048576;
            if (parent->channelSampleOffset[note->channel] == 0) {
                note->stream = [&]() -> jvm::Ref<SoundPcmStream> { jvm::Ref<PcmSound> seq1 = note->sound; int seq2 = prevStream->getAbsoluteRate(); int seq3 = prevStream->getVolume(); return SoundPcmStream::create(seq1, seq2, seq3, prevStream->getPan()); }();
            } else {
                note->stream = [&]() -> jvm::Ref<SoundPcmStream> { jvm::Ref<PcmSound> seq4 = note->sound; int seq5 = prevStream->getAbsoluteRate(); return SoundPcmStream::create(seq4, seq5, 0, prevStream->getPan()); }();
                parent->applyLoopStartOffset(note, note->instrument->notePitchOffset[note->noteKey] < 0);
                note->stream->fadeToVolume(fadeLen, prevStream->getVolume());
            }
            if (note->instrument->notePitchOffset[note->noteKey] < 0) {
                note->stream->setLoops(-1);
            }
            offset += samplesUntilRetrigger;
            prevStream->fadeOutAndRelease(fadeLen);
            prevStream->read(buf, offset, end - offset);
            if (prevStream->isTransitioning()) {
                mixer->addSubStream(prevStream);
            }
        }
    }
    note->stream->read(buf, offset, len);
}

} // namespace rt4
