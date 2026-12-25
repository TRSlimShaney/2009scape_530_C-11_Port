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

MidiInstrument::MidiInstrument(jvm::JArray<int8_t> data) {
    notePan = jvm::JArray<int8_t>(128);
    soundLookup = jvm::JArray<int>(128);
    noteVolume = jvm::JArray<int8_t>(128);
    sounds = jvm::JArray<jvm::Ref<PcmSound> >(128);
    notePitchOffset = jvm::JArray<int16_t>(128);
    trackStates = jvm::JArray<jvm::Ref<MidiTrackState> >(128);
    int runLength = 0;
    noteExclusiveGroup = jvm::JArray<int8_t>(128);
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(data);
    while (buffer->data[runLength + buffer->offset] != 0) {
        runLength++;
    }
    jvm::JArray<int8_t> exclusiveGroupRuns = jvm::JArray<int8_t>(runLength);
    int i = 0;
    for (i = 0; i < runLength; i++) {
        exclusiveGroupRuns[i] = buffer->g1b();
    }
    buffer->offset++;
    runLength++;
    i = buffer->offset;
    buffer->offset += runLength;
    int panRunLength = 0;
    for (panRunLength = 0; buffer->data[buffer->offset + panRunLength] != 0; panRunLength++) {
    }
    jvm::JArray<int8_t> panRuns = jvm::JArray<int8_t>(panRunLength);
    int j = 0;
    for (j = 0; j < panRunLength; j++) {
        panRuns[j] = buffer->g1b();
    }
    buffer->offset++;
    panRunLength++;
    int trackMapRunLength = 0;
    j = buffer->offset;
    buffer->offset += panRunLength;
    while (buffer->data[trackMapRunLength + buffer->offset] != 0) {
        trackMapRunLength++;
    }
    jvm::JArray<int8_t> trackMapRuns = jvm::JArray<int8_t>(trackMapRunLength);
    for (int k = 0; k < trackMapRunLength; k++) {
        trackMapRuns[k] = buffer->g1b();
    }
    buffer->offset++;
    trackMapRunLength++;
    jvm::JArray<int8_t> trackMapping = jvm::JArray<int8_t>(trackMapRunLength);
    int trackStateCount = 0;
    int n = 0;
    if (trackMapRunLength <= 1) {
        trackStateCount = trackMapRunLength;
    } else {
        trackStateCount = 2;
        trackMapping[1] = (int8_t)1;
        int groupId = 1;
        for (n = 2; n < trackMapRunLength; n++) {
            int value = buffer->g1();
            if (value == 0) {
                groupId = trackStateCount++;
            } else {
                if (value <= groupId) {
                    value--;
                }
                groupId = value;
            }
            trackMapping[n] = (int8_t)groupId;
        }
    }
    jvm::JArray<jvm::Ref<MidiTrackState> > states = jvm::JArray<jvm::Ref<MidiTrackState> >(trackStateCount);
    for (n = 0; n < states.length(); n++) {
        jvm::Ref<MidiTrackState> state = states[n] = jvm::jnew<MidiTrackState>();
        int size = buffer->g1();
        if (size > 0) {
            state->attackEnvelope = jvm::JArray<int8_t>(size * 2);
        }
        size = buffer->g1();
        if (size > 0) {
            state->releaseEnvelope = jvm::JArray<int8_t>(size * 2 + 2);
            state->releaseEnvelope[1] = (int8_t)64;
        }
    }
    n = buffer->g1();
    jvm::JArray<int8_t> volumeModifiers = n > 0 ? jvm::JArray<int8_t>(n * 2) : jvm::JArray<int8_t>();
    n = buffer->g1();
    jvm::JArray<int8_t> panModifiers = n > 0 ? jvm::JArray<int8_t>(n * 2) : jvm::JArray<int8_t>();
    int volumeRunLength = 0;
    for (volumeRunLength = 0; buffer->data[volumeRunLength + buffer->offset] != 0; volumeRunLength++) {
    }
    jvm::JArray<int8_t> volumeRuns = jvm::JArray<int8_t>(volumeRunLength);
    int accumulator = 0;
    for (accumulator = 0; accumulator < volumeRunLength; accumulator++) {
        volumeRuns[accumulator] = buffer->g1b();
    }
    buffer->offset++;
    volumeRunLength++;
    accumulator = 0;
    int remaining = 0;
    for (remaining = 0; remaining < 128; remaining++) {
        accumulator += buffer->g1();
        notePitchOffset[remaining] = (int16_t)accumulator;
    }
    accumulator = 0;
    for (remaining = 0; remaining < 128; remaining++) {
        accumulator += buffer->g1();
        notePitchOffset[remaining] = (int16_t)(notePitchOffset[remaining] + (accumulator << 8));
    }
    remaining = 0;
    int runIndex = 0;
    int soundId = 0;
    int note = 0;
    for (note = 0; note < 128; note++) {
        if (remaining == 0) {
            if (volumeRuns.length() > runIndex) {
                remaining = (int)volumeRuns[runIndex++];
            } else {
                remaining = -1;
            }
            soundId = buffer->gVarInt();
        }
        notePitchOffset[note] = (int16_t)(notePitchOffset[note] + (((soundId - 1) & 0x2) << 14));
        soundLookup[note] = soundId;
        remaining--;
    }
    remaining = 0;
    note = 0;
    runIndex = 0;
    int exclusiveGroup = 0;
    for (exclusiveGroup = 0; exclusiveGroup < 128; exclusiveGroup++) {
        if (soundLookup[exclusiveGroup] != 0) {
            if (remaining == 0) {
                note = buffer->data[i++] - 1;
                if (exclusiveGroupRuns.length() > runIndex) {
                    remaining = (int)exclusiveGroupRuns[runIndex++];
                } else {
                    remaining = -1;
                }
            }
            remaining--;
            noteExclusiveGroup[exclusiveGroup] = (int8_t)note;
        }
    }
    remaining = 0;
    runIndex = 0;
    exclusiveGroup = 0;
    for (int noteIdx = 0; noteIdx < 128; noteIdx++) {
        if (soundLookup[noteIdx] != 0) {
            if (remaining == 0) {
                exclusiveGroup = (buffer->data[j++] + 16) << 2;
                if (runIndex < panRuns.length()) {
                    remaining = (int)panRuns[runIndex++];
                } else {
                    remaining = -1;
                }
            }
            remaining--;
            notePan[noteIdx] = (int8_t)exclusiveGroup;
        }
    }
    runIndex = 0;
    remaining = 0;
    jvm::Ref<MidiTrackState> currentState = nullptr;
    int noteIdx2 = 0;
    for (noteIdx2 = 0; noteIdx2 < 128; noteIdx2++) {
        if (soundLookup[noteIdx2] != 0) {
            if (remaining == 0) {
                currentState = states[trackMapping[runIndex]];
                if (runIndex >= trackMapRuns.length()) {
                    remaining = -1;
                } else {
                    remaining = (int)trackMapRuns[runIndex++];
                }
            }
            trackStates[noteIdx2] = currentState;
            remaining--;
        }
    }
    remaining = 0;
    runIndex = 0;
    noteIdx2 = 0;
    int noteIdx3 = 0;
    for (noteIdx3 = 0; noteIdx3 < 128; noteIdx3++) {
        if (remaining == 0) {
            if (runIndex < volumeRuns.length()) {
                remaining = (int)volumeRuns[runIndex++];
            } else {
                remaining = -1;
            }
            if (soundLookup[noteIdx3] > 0) {
                noteIdx2 = buffer->g1() + 1;
            }
        }
        remaining--;
        noteVolume[noteIdx3] = (int8_t)noteIdx2;
    }
    volumeMultiplier = buffer->g1() + 1;
    jvm::Ref<MidiTrackState> state;
    int envIdx = 0;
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
                state->releaseEnvelope[envIdx] = (int8_t)accumulator;
            }
        }
    }
    for (noteIdx3 = 0; noteIdx3 < trackStateCount; noteIdx3++) {
        state = states[noteIdx3];
        if (state->attackEnvelope != nullptr) {
            accumulator = 0;
            for (envIdx = 2; envIdx < state->attackEnvelope.length(); envIdx += 2) {
                accumulator = accumulator + buffer->g1() + 1;
                state->attackEnvelope[envIdx] = (int8_t)accumulator;
            }
        }
    }
    int8_t nextNote = 0;
    int interpolation = 0;
    int noteKey = 0;
    int scaledValue = 0;
    int noteKey2 = 0;
    int8_t prevNote = 0;
    if (volumeModifiers != nullptr) {
        accumulator = buffer->g1();
        volumeModifiers[0] = (int8_t)accumulator;
        for (noteIdx3 = 2; noteIdx3 < volumeModifiers.length(); noteIdx3 += 2) {
            accumulator = accumulator + buffer->g1() + 1;
            volumeModifiers[noteIdx3] = (int8_t)accumulator;
        }
        prevNote = volumeModifiers[0];
        int8_t prevValue = volumeModifiers[1];
        for (envIdx = 0; envIdx < prevNote; envIdx++) {
            noteVolume[envIdx] = (int8_t)((prevValue * noteVolume[envIdx] + 32) >> 6);
        }
        envIdx = 2;
        while (envIdx < volumeModifiers.length()) {
            nextNote = volumeModifiers[envIdx];
            int8_t nextValue = volumeModifiers[envIdx + 1];
            envIdx += 2;
            interpolation = (nextNote - prevNote) * prevValue + (nextNote - prevNote) / 2;
            for (noteKey = (int)prevNote; noteKey < nextNote; noteKey++) {
                scaledValue = floorDiv(interpolation, nextNote - prevNote);
                interpolation += nextValue - prevValue;
                noteVolume[noteKey] = (int8_t)((scaledValue * noteVolume[noteKey] + 32) >> 6);
            }
            prevValue = nextValue;
            prevNote = nextNote;
        }
        for (noteKey2 = (int)prevNote; noteKey2 < 128; noteKey2++) {
            noteVolume[noteKey2] = (int8_t)((noteVolume[noteKey2] * prevValue + 32) >> 6);
        }
    }
    if (panModifiers != nullptr) {
        accumulator = buffer->g1();
        panModifiers[0] = (int8_t)accumulator;
        for (noteIdx3 = 2; noteIdx3 < panModifiers.length(); noteIdx3 += 2) {
            accumulator = accumulator + buffer->g1() + 1;
            panModifiers[noteIdx3] = (int8_t)accumulator;
        }
        prevNote = panModifiers[0];
        int prevPan = panModifiers[1] << 1;
        for (envIdx = 0; envIdx < prevNote; envIdx++) {
            noteKey2 = prevPan + (notePan[envIdx] & 0xFF);
            if (noteKey2 < 0) {
                noteKey2 = 0;
            }
            if (noteKey2 > 128) {
                noteKey2 = 128;
            }
            notePan[envIdx] = (int8_t)noteKey2;
        }
        envIdx = 2;
        int nextPan = 0;
        while (envIdx < panModifiers.length()) {
            nextNote = panModifiers[envIdx];
            interpolation = (nextNote - prevNote) * prevPan + (nextNote - prevNote) / 2;
            nextPan = panModifiers[envIdx + 1] << 1;
            envIdx += 2;
            for (noteKey = (int)prevNote; noteKey < nextNote; noteKey++) {
                scaledValue = floorDiv(interpolation, nextNote - prevNote);
                interpolation += nextPan - prevPan;
                int adjustedPan = scaledValue + (notePan[noteKey] & 0xFF);
                if (adjustedPan < 0) {
                    adjustedPan = 0;
                }
                if (adjustedPan > 128) {
                    adjustedPan = 128;
                }
                notePan[noteKey] = (int8_t)adjustedPan;
            }
            prevNote = nextNote;
            prevPan = nextPan;
        }
        for (noteKey2 = (int)prevNote; noteKey2 < 128; noteKey2++) {
            nextPan = (notePan[noteKey2] & 0xFF) + prevPan;
            if (nextPan < 0) {
                nextPan = 0;
            }
            if (nextPan > 128) {
                nextPan = 128;
            }
            notePan[noteKey2] = (int8_t)nextPan;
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

int MidiInstrument::floorDiv(int numerator, int denominator) {
    int sign = jvm::iushr(numerator, 31);
    return jvm::idiv((numerator + sign), denominator) - sign;
}

jvm::Ref<MidiInstrument> MidiInstrument::loadInstrument(jvm::Ref<Js5> js5, int fileId) {
    jvm::JArray<int8_t> data = js5->fetchFile(fileId);
    return data == nullptr ? jvm::Ref<MidiInstrument>() : jvm::jnew<MidiInstrument>(data);
}

void MidiInstrument::freeSoundTable() {
    soundLookup = nullptr;
}

bool MidiInstrument::resolveSounds(jvm::JArray<int> pendingIds, jvm::Ref<SoundBank> soundBank, jvm::JArray<int8_t> filter) {
    int lastSoundId = 0;
    jvm::Ref<PcmSound> sound = nullptr;
    bool allResolved = true;
    for (int note = 0; note < 128; note++) {
        if ((filter == nullptr) || (filter[note] != 0)) {
            int soundId = soundLookup[note];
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
                    sounds[note] = sound;
                    soundLookup[note] = 0;
                }
            }
        }
    }
    return allResolved;
}

} // namespace rt4
