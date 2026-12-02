// rt4/MidiInstrument.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MidiInstrument.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/MidiTrackState.h"
#include "rt4/Node.h"
#include "rt4/PcmSound.h"
#include "rt4/SoundBank.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MidiInstrument --------------------------------------------------------

// client!jk.<init> ([B)V
MidiInstrument::MidiInstrument(jvm::JArray<jbyte> data) {
    this->notePan = jvm::JArray<jbyte>(128);  // field initializer
    this->soundLookup = jvm::JArray<jint>(128);  // field initializer
    this->noteVolume = jvm::JArray<jbyte>(128);  // field initializer
    this->sounds = jvm::JArray<jvm::Ref<PcmSound> >(128);  // field initializer
    this->notePitchOffset = jvm::JArray<jshort>(128);  // field initializer
    this->trackStates = jvm::JArray<jvm::Ref<MidiTrackState> >(128);  // field initializer
    jint runLength = 0;
    this->noteExclusiveGroup = jvm::JArray<jbyte>(128);
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(data);
    while (buffer->data[runLength + buffer->offset] != 0) {
        runLength++;
    }
    jvm::JArray<jbyte> exclusiveGroupRuns = jvm::JArray<jbyte>(runLength);
    jint i = 0;
    for (i = 0; i < runLength; i++) {
        exclusiveGroupRuns[i] = buffer->g1b();
    }
    buffer->offset++;
    runLength++;
    i = buffer->offset;
    buffer->offset += runLength;
    jint panRunLength = 0;
    for (panRunLength = 0; buffer->data[buffer->offset + panRunLength] != 0; panRunLength++) {
    }
    jvm::JArray<jbyte> panRuns = jvm::JArray<jbyte>(panRunLength);
    jint j = 0;
    for (j = 0; j < panRunLength; j++) {
        panRuns[j] = buffer->g1b();
    }
    buffer->offset++;
    panRunLength++;
    jint trackMapRunLength = 0;
    j = buffer->offset;
    buffer->offset += panRunLength;
    while (buffer->data[trackMapRunLength + buffer->offset] != 0) {
        trackMapRunLength++;
    }
    jvm::JArray<jbyte> trackMapRuns = jvm::JArray<jbyte>(trackMapRunLength);
    for (jint k = 0; k < trackMapRunLength; k++) {
        trackMapRuns[k] = buffer->g1b();
    }
    buffer->offset++;
    trackMapRunLength++;
    jvm::JArray<jbyte> trackMapping = jvm::JArray<jbyte>(trackMapRunLength);
    jint trackStateCount = 0;
    jint n = 0;
    if (trackMapRunLength <= 1) {
        trackStateCount = trackMapRunLength;
    } else {
        trackStateCount = 2;
        trackMapping[1] = (jbyte)1;
        jint groupId = 1;
        for (n = 2; n < trackMapRunLength; n++) {
            jint value = buffer->g1();
            if (value == 0) {
                groupId = trackStateCount++;
            } else {
                if (value <= groupId) {
                    value--;
                }
                groupId = value;
            }
            trackMapping[n] = (jbyte)groupId;
        }
    }
    jvm::JArray<jvm::Ref<MidiTrackState> > states = jvm::JArray<jvm::Ref<MidiTrackState> >(trackStateCount);
    for (n = 0; n < states.length(); n++) {
        jvm::Ref<MidiTrackState> state = states[n] = jvm::jnew<MidiTrackState>();
        jint size = buffer->g1();
        if (size > 0) {
            state->attackEnvelope = jvm::JArray<jbyte>(size * 2);
        }
        size = buffer->g1();
        if (size > 0) {
            state->releaseEnvelope = jvm::JArray<jbyte>(size * 2 + 2);
            state->releaseEnvelope[1] = (jbyte)64;
        }
    }
    n = buffer->g1();
    jvm::JArray<jbyte> volumeModifiers = n > 0 ? jvm::JArray<jbyte>(n * 2) : jvm::JArray<jbyte>();
    n = buffer->g1();
    jvm::JArray<jbyte> panModifiers = n > 0 ? jvm::JArray<jbyte>(n * 2) : jvm::JArray<jbyte>();
    jint volumeRunLength = 0;
    for (volumeRunLength = 0; buffer->data[volumeRunLength + buffer->offset] != 0; volumeRunLength++) {
    }
    jvm::JArray<jbyte> volumeRuns = jvm::JArray<jbyte>(volumeRunLength);
    jint accumulator = 0;
    for (accumulator = 0; accumulator < volumeRunLength; accumulator++) {
        volumeRuns[accumulator] = buffer->g1b();
    }
    buffer->offset++;
    volumeRunLength++;
    accumulator = 0;
    jint remaining = 0;
    for (remaining = 0; remaining < 128; remaining++) {
        accumulator += buffer->g1();
        this->notePitchOffset[remaining] = (jshort)accumulator;
    }
    accumulator = 0;
    for (remaining = 0; remaining < 128; remaining++) {
        accumulator += buffer->g1();
        this->notePitchOffset[remaining] = (jshort)(this->notePitchOffset[remaining] + (accumulator << 8));
    }
    remaining = 0;
    jint runIndex = 0;
    jint soundId = 0;
    jint note = 0;
    for (note = 0; note < 128; note++) {
        if (remaining == 0) {
            if (volumeRuns.length() > runIndex) {
                remaining = (jint)volumeRuns[runIndex++];
            } else {
                remaining = -1;
            }
            soundId = buffer->gVarInt();
        }
        this->notePitchOffset[note] = (jshort)(this->notePitchOffset[note] + (((soundId - 1) & 0x2) << 14));
        this->soundLookup[note] = soundId;
        remaining--;
    }
    remaining = 0;
    note = 0;
    runIndex = 0;
    jint exclusiveGroup = 0;
    for (exclusiveGroup = 0; exclusiveGroup < 128; exclusiveGroup++) {
        if (this->soundLookup[exclusiveGroup] != 0) {
            if (remaining == 0) {
                note = buffer->data[i++] - 1;
                if (exclusiveGroupRuns.length() > runIndex) {
                    remaining = (jint)exclusiveGroupRuns[runIndex++];
                } else {
                    remaining = -1;
                }
            }
            remaining--;
            this->noteExclusiveGroup[exclusiveGroup] = (jbyte)note;
        }
    }
    remaining = 0;
    runIndex = 0;
    exclusiveGroup = 0;
    for (jint noteIdx = 0; noteIdx < 128; noteIdx++) {
        if (this->soundLookup[noteIdx] != 0) {
            if (remaining == 0) {
                exclusiveGroup = (buffer->data[j++] + 16) << 2;
                if (runIndex < panRuns.length()) {
                    remaining = (jint)panRuns[runIndex++];
                } else {
                    remaining = -1;
                }
            }
            remaining--;
            this->notePan[noteIdx] = (jbyte)exclusiveGroup;
        }
    }
    runIndex = 0;
    remaining = 0;
    jvm::Ref<MidiTrackState> currentState = nullptr;
    jint noteIdx2 = 0;
    for (noteIdx2 = 0; noteIdx2 < 128; noteIdx2++) {
        if (this->soundLookup[noteIdx2] != 0) {
            if (remaining == 0) {
                currentState = states[trackMapping[runIndex]];
                if (runIndex >= trackMapRuns.length()) {
                    remaining = -1;
                } else {
                    remaining = (jint)trackMapRuns[runIndex++];
                }
            }
            this->trackStates[noteIdx2] = currentState;
            remaining--;
        }
    }
    remaining = 0;
    runIndex = 0;
    noteIdx2 = 0;
    jint noteIdx3 = 0;
    for (noteIdx3 = 0; noteIdx3 < 128; noteIdx3++) {
        if (remaining == 0) {
            if (runIndex < volumeRuns.length()) {
                remaining = (jint)volumeRuns[runIndex++];
            } else {
                remaining = -1;
            }
            if (this->soundLookup[noteIdx3] > 0) {
                noteIdx2 = buffer->g1() + 1;
            }
        }
        remaining--;
        this->noteVolume[noteIdx3] = (jbyte)noteIdx2;
    }
    this->volumeMultiplier = buffer->g1() + 1;
    jvm::Ref<MidiTrackState> state;
    jint envIdx = 0;
    for (noteIdx3 = 0; noteIdx3 < trackStateCount; noteIdx3++) {
        state = states[noteIdx3];
        if (state->attackEnvelope != nullptr) {
            for (envIdx = 1; envIdx < state->attackEnvelope.length(); envIdx += 2) {
                state->attackEnvelope[envIdx] = buffer->g1b();
            }
        }
        if (state->releaseEnvelope != nullptr) {
            for (envIdx = 3; envIdx < state->releaseEnvelope.length() - 2; envIdx += 2) {
                state->releaseEnvelope[envIdx] = buffer->g1b();
            }
        }
    }
    if (volumeModifiers != nullptr) {
        for (noteIdx3 = 1; noteIdx3 < volumeModifiers.length(); noteIdx3 += 2) {
            volumeModifiers[noteIdx3] = buffer->g1b();
        }
    }
    if (panModifiers != nullptr) {
        for (noteIdx3 = 1; noteIdx3 < panModifiers.length(); noteIdx3 += 2) {
            panModifiers[noteIdx3] = buffer->g1b();
        }
    }
    for (noteIdx3 = 0; noteIdx3 < trackStateCount; noteIdx3++) {
        state = states[noteIdx3];
        if (state->releaseEnvelope != nullptr) {
            accumulator = 0;
            for (envIdx = 2; envIdx < state->releaseEnvelope.length(); envIdx += 2) {
                accumulator -= -buffer->g1() - 1;
                state->releaseEnvelope[envIdx] = (jbyte)accumulator;
            }
        }
    }
    for (noteIdx3 = 0; noteIdx3 < trackStateCount; noteIdx3++) {
        state = states[noteIdx3];
        if (state->attackEnvelope != nullptr) {
            accumulator = 0;
            for (envIdx = 2; envIdx < state->attackEnvelope.length(); envIdx += 2) {
                accumulator = accumulator + buffer->g1() + 1;
                state->attackEnvelope[envIdx] = (jbyte)accumulator;
            }
        }
    }
    jbyte nextNote = 0;
    jint interpolation = 0;
    jint noteKey = 0;
    jint scaledValue = 0;
    jint noteKey2 = 0;
    jbyte prevNote = 0;
    if (volumeModifiers != nullptr) {
        accumulator = buffer->g1();
        volumeModifiers[0] = (jbyte)accumulator;
        for (noteIdx3 = 2; noteIdx3 < volumeModifiers.length(); noteIdx3 += 2) {
            accumulator = accumulator + buffer->g1() + 1;
            volumeModifiers[noteIdx3] = (jbyte)accumulator;
        }
        prevNote = volumeModifiers[0];
        jbyte prevValue = volumeModifiers[1];
        for (envIdx = 0; envIdx < prevNote; envIdx++) {
            this->noteVolume[envIdx] = (jbyte)((prevValue * this->noteVolume[envIdx] + 32) >> 6);
        }
        envIdx = 2;
        while (envIdx < volumeModifiers.length()) {
            nextNote = volumeModifiers[envIdx];
            jbyte nextValue = volumeModifiers[envIdx + 1];
            envIdx += 2;
            interpolation = (nextNote - prevNote) * prevValue + (nextNote - prevNote) / 2;
            for (noteKey = (jint)prevNote; noteKey < nextNote; noteKey++) {
                scaledValue = MidiInstrument::floorDiv(interpolation, nextNote - prevNote);
                interpolation += nextValue - prevValue;
                this->noteVolume[noteKey] = (jbyte)((scaledValue * this->noteVolume[noteKey] + 32) >> 6);
            }
            prevValue = nextValue;
            prevNote = nextNote;
        }
        for (noteKey2 = (jint)prevNote; noteKey2 < 128; noteKey2++) {
            this->noteVolume[noteKey2] = (jbyte)((this->noteVolume[noteKey2] * prevValue + 32) >> 6);
        }
    }
    if (panModifiers != nullptr) {
        accumulator = buffer->g1();
        panModifiers[0] = (jbyte)accumulator;
        for (noteIdx3 = 2; noteIdx3 < panModifiers.length(); noteIdx3 += 2) {
            accumulator = accumulator + buffer->g1() + 1;
            panModifiers[noteIdx3] = (jbyte)accumulator;
        }
        prevNote = panModifiers[0];
        jint prevPan = panModifiers[1] << 1;
        for (envIdx = 0; envIdx < prevNote; envIdx++) {
            noteKey2 = prevPan + (this->notePan[envIdx] & 0xFF);
            if (noteKey2 < 0) {
                noteKey2 = 0;
            }
            if (noteKey2 > 128) {
                noteKey2 = 128;
            }
            this->notePan[envIdx] = (jbyte)noteKey2;
        }
        envIdx = 2;
        jint nextPan = 0;
        while (envIdx < panModifiers.length()) {
            nextNote = panModifiers[envIdx];
            interpolation = (nextNote - prevNote) * prevPan + (nextNote - prevNote) / 2;
            nextPan = panModifiers[envIdx + 1] << 1;
            envIdx += 2;
            for (noteKey = (jint)prevNote; noteKey < nextNote; noteKey++) {
                scaledValue = MidiInstrument::floorDiv(interpolation, nextNote - prevNote);
                interpolation += nextPan - prevPan;
                jint adjustedPan = scaledValue + (this->notePan[noteKey] & 0xFF);
                if (adjustedPan < 0) {
                    adjustedPan = 0;
                }
                if (adjustedPan > 128) {
                    adjustedPan = 128;
                }
                this->notePan[noteKey] = (jbyte)adjustedPan;
            }
            prevNote = nextNote;
            prevPan = nextPan;
        }
        for (noteKey2 = (jint)prevNote; noteKey2 < 128; noteKey2++) {
            nextPan = (this->notePan[noteKey2] & 0xFF) + prevPan;
            if (nextPan < 0) {
                nextPan = 0;
            }
            if (nextPan > 128) {
                nextPan = 128;
            }
            this->notePan[noteKey2] = (jbyte)nextPan;
        }
    }
    for (noteIdx3 = 0; noteIdx3 < trackStateCount; noteIdx3++) {
        states[noteIdx3]->decayRate = buffer->g1();
    }
    for (noteIdx3 = 0; noteIdx3 < trackStateCount; noteIdx3++) {
        state = states[noteIdx3];
        if (state->attackEnvelope != nullptr) {
            state->attackRate = buffer->g1();
        }
        if (state->releaseEnvelope != nullptr) {
            state->releaseRate = buffer->g1();
        }
        if (state->decayRate > 0) {
            state->sustainRate = buffer->g1();
        }
    }
    for (noteIdx3 = 0; noteIdx3 < trackStateCount; noteIdx3++) {
        states[noteIdx3]->vibratoSpeed = buffer->g1();
    }
    for (noteIdx3 = 0; noteIdx3 < trackStateCount; noteIdx3++) {
        state = states[noteIdx3];
        if (state->vibratoSpeed > 0) {
            state->vibratoDepth = buffer->g1();
        }
    }
    for (noteIdx3 = 0; noteIdx3 < trackStateCount; noteIdx3++) {
        state = states[noteIdx3];
        if (state->vibratoDepth > 0) {
            state->vibratoDelay = buffer->g1();
        }
    }
}

MidiInstrument::~MidiInstrument() {
}

// client!sa.c (III)I
jint MidiInstrument::floorDiv(jint numerator, jint denominator) {
    jint sign = jvm::iushr(numerator, 31);
    return jvm::idiv((numerator + sign), denominator) - sign;
}

// client!jb.a (ILclient!ve;I)Lclient!jk;
jvm::Ref<MidiInstrument> MidiInstrument::loadInstrument(jvm::Ref<Js5> js5, jint fileId) {
    jvm::JArray<jbyte> data = js5->fetchFile(fileId);
    return data == nullptr ? jvm::Ref<MidiInstrument>() : jvm::jnew<MidiInstrument>(data);
}

// client!jk.d (B)V
void MidiInstrument::freeSoundTable() {
    this->soundLookup = nullptr;
}

// client!jk.a (I[ILclient!le;[B)Z
jboolean MidiInstrument::resolveSounds(jvm::JArray<jint> pendingIds, jvm::Ref<SoundBank> soundBank, jvm::JArray<jbyte> filter) {
    jint lastSoundId = 0;
    jvm::Ref<PcmSound> sound = nullptr;
    jboolean allResolved = true;
    for (jint note = 0; note < 128; note++) {
        if ((filter == nullptr) || (filter[note] != 0)) {
            jint soundId = this->soundLookup[note];
            if (soundId != 0) {
                if (lastSoundId != soundId) {
                    lastSoundId = soundId--;
                    if ((soundId & 0x1) == 0) {
                        sound = soundBank->getSynthSound(soundId >> 2, pendingIds);
                    } else {
                        sound = soundBank->getVorbisSound(soundId >> 2, pendingIds);
                    }
                    if (sound == nullptr) {
                        allResolved = false;
                    }
                }
                if (sound != nullptr) {
                    this->sounds[note] = sound;
                    this->soundLookup[note] = 0;
                }
            }
        }
    }
    return allResolved;
}


} // namespace rt4
