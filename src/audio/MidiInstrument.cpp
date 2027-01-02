#include "audio/MidiInstrument.h"

#include <algorithm>
#include <cstdint>

#include "audio/SoundBank.h"
#include "cache/Js5.h"
#include "core/Array.h"
#include "core/Buffer.h"
#include "core/Errors.h"

namespace rt4 {

namespace {

// Neighbouring keys mostly have the same values. A list of run lengths tells how many keys each
// value holds for; the last value holds for all the keys that are left.
class Runs {
public:
    explicit Runs(Buffer& buffer) {
        while (const int8_t length = buffer.g1b()) lengths_.push_back(length);
    }
    int count() const { return (int)lengths_.size() + 1; }

    void restart() {
        next_ = 0;
        left_ = 0;
    }
    // Goes to the next key. Returns whether another value starts there.
    bool startsAnother() {
        const bool starts = left_ == 0;
        if (starts) left_ = next_ < lengths_.size() ? lengths_[next_++] : -1;
        left_--;
        return starts;
    }

private:
    std::vector<int8_t> lengths_;
    size_t next_ = 0;
    int left_ = 0;
};

int floorDivide(int numerator, int denominator) {
    const int sign = numerator < 0 ? 1 : 0;
    return (numerator + sign) / denominator - sign;
}

// Space for a curve's points, two numbers each
std::vector<int8_t> makeCurve(int points) { return std::vector<int8_t>(points * 2); }

void readValues(Buffer& buffer, std::vector<int8_t>& curve) {
    for (size_t i = 1; i < curve.size(); i += 2) curve[i] = buffer.g1b();
}

// The first point, unlike the others, has its place only in some curves.
void readPlaces(Buffer& buffer, std::vector<int8_t>& curve, bool withFirst) {
    if (curve.empty()) return;
    int place = withFirst ? buffer.g1() : 0;
    curve[0] = (int8_t)place;
    for (size_t i = 2; i < curve.size(); i += 2) {
        place += buffer.g1() + 1;
        curve[i] = (int8_t)place;
    }
}

// Calls apply(key, value) for all keys, with the values on a curve of (key, value) points.
template <typename Apply>
void applyCurve(const std::vector<int8_t>& curve, int scale, const Apply& apply) {
    if (curve.empty()) return;
    for (size_t i = 0; i < curve.size(); i += 2) {
        if (curve[i] < 0) throw Error("Bad key");
    }
    int fromKey = curve[0], fromValue = curve[1] * scale;
    for (int key = 0; key < fromKey; key++) apply(key, fromValue);
    for (size_t i = 2; i < curve.size(); i += 2) {
        const int toKey = curve[i], toValue = curve[i + 1] * scale, distance = toKey - fromKey;
        int sum = distance * fromValue + distance / 2;
        for (int key = fromKey; key < toKey; key++) {
            apply(key, floorDivide(sum, distance));
            sum += toValue - fromValue;
        }
        fromKey = toKey;
        fromValue = toValue;
    }
    for (int key = fromKey; key < 128; key++) apply(key, fromValue);
}

} // namespace

MidiInstrument::MidiInstrument(const Array<int8_t>& data) {
    Buffer buffer(data);

    // The values of these two follow their run lengths, and are read further down.
    Runs groupRuns(buffer);
    int groupPosition = buffer.offset;
    buffer.offset += groupRuns.count();
    Runs panRuns(buffer);
    int panPosition = buffer.offset;
    buffer.offset += panRuns.count();

    // Which envelope each run of keys has: 0 is the next one that wasn't used yet.
    Runs envelopeRuns(buffer);
    std::vector<int> envelopeOfRun(envelopeRuns.count());
    int envelopeCount = 1;
    for (size_t i = 1; i < envelopeOfRun.size(); i++) {
        const int previous = envelopeOfRun[i - 1];
        int envelope = i == 1 ? 0 : buffer.g1();
        if (envelope == 0) envelope = envelopeCount++;
        else if (envelope <= previous) envelope--;
        envelopeOfRun[i] = envelope;
    }
    for (const int envelope : envelopeOfRun) {
        if (envelope >= envelopeCount) throw Error("Bad envelope");
    }

    envelopes_.resize(envelopeCount);
    for (MidiEnvelope& envelope : envelopes_) {
        envelope.attack = makeCurve(buffer.g1());
        if (const int points = buffer.g1()) {
            // It starts at full volume, and ends in silence.
            envelope.release = makeCurve(points + 1);
            envelope.release[1] = 64;
        }
    }
    std::vector<int8_t> volumeCurve = makeCurve(buffer.g1());
    std::vector<int8_t> panCurve = makeCurve(buffer.g1());

    Runs soundRuns(buffer);
    int pitch = 0;
    for (Key& key : keys) key.pitch = (int16_t)(pitch += buffer.g1());
    pitch = 0;
    for (Key& key : keys) key.pitch = (int16_t)(key.pitch + ((pitch += buffer.g1()) << 8));
    int soundId = 0;
    for (Key& key : keys) {
        if (soundRuns.startsAnother()) soundId = buffer.gVarInt();
        key.soundId = soundId;
        key.pitch = (int16_t)(key.pitch + (((soundId - 1) & 0x2) << 14));
    }

    int group = 0, pan = 0, run = -1;
    for (Key& key : keys) {
        if (key.soundId == 0) continue;
        if (groupRuns.startsAnother()) group = data.at(groupPosition++) - 1;
        key.exclusiveGroup = (int8_t)group;
        if (panRuns.startsAnother()) pan = (data.at(panPosition++) + 16) << 2;
        key.pan = (uint8_t)pan;
        if (envelopeRuns.startsAnother()) run++;
        key.envelope = &envelopes_[envelopeOfRun[run]];
    }
    soundRuns.restart();
    int keyVolume = 0;
    for (Key& key : keys) {
        if (soundRuns.startsAnother() && key.soundId > 0) keyVolume = buffer.g1() + 1;
        key.volume = (int8_t)keyVolume;
    }
    volume = buffer.g1() + 1;

    for (MidiEnvelope& envelope : envelopes_) {
        readValues(buffer, envelope.attack);
        // (the first and the last value are known)
        for (size_t i = 3; i + 2 < envelope.release.size(); i += 2) envelope.release[i] = buffer.g1b();
    }
    readValues(buffer, volumeCurve);
    readValues(buffer, panCurve);
    for (MidiEnvelope& envelope : envelopes_) readPlaces(buffer, envelope.release, false);
    for (MidiEnvelope& envelope : envelopes_) readPlaces(buffer, envelope.attack, false);
    readPlaces(buffer, volumeCurve, true);
    applyCurve(volumeCurve, 1, [this](int key, int value) { keys[key].volume = (int8_t)((value * keys[key].volume + 32) >> 6); });
    readPlaces(buffer, panCurve, true);
    applyCurve(panCurve, 2, [this](int key, int value) { keys[key].pan = (uint8_t)std::max(0, std::min(keys[key].pan + value, 128)); });

    for (MidiEnvelope& envelope : envelopes_) envelope.decay = buffer.g1();
    for (MidiEnvelope& envelope : envelopes_) {
        if (!envelope.attack.empty()) envelope.attackRate = buffer.g1();
        if (!envelope.release.empty()) envelope.releaseRate = buffer.g1();
        if (envelope.decay > 0) envelope.decayRate = buffer.g1();
    }
    for (MidiEnvelope& envelope : envelopes_) envelope.vibratoSpeed = buffer.g1();
    for (MidiEnvelope& envelope : envelopes_) {
        if (envelope.vibratoSpeed > 0) envelope.vibratoDepth = buffer.g1();
    }
    for (MidiEnvelope& envelope : envelopes_) {
        if (envelope.vibratoDepth > 0) envelope.vibratoDelay = buffer.g1();
    }
}

Ref<MidiInstrument> MidiInstrument::load(Js5& archive, int id) {
    const Array<int8_t> data = archive.fetchFile(id);
    return data == nullptr ? nullptr : makeRef<MidiInstrument>(data);
}

bool MidiInstrument::loadSounds(SoundBank& sounds, const std::array<bool, 128>& used, int& budget) {
    bool complete = true;
    int id = 0;
    bool isLooped = false;
    Ref<PcmSound> sound;
    for (size_t i = 0; i < keys.size(); i++) {
        Key& key = keys[i];
        if (!used[i] || key.soundId == 0) continue;
        if (key.soundId != id || key.isLooped() != isLooped) {
            id = key.soundId;
            isLooped = key.isLooped();
            const int number = (id - 1) >> 2;
            sound = ((id - 1) & 1) == 0 ? sounds.getSynthSound(number, budget) : sounds.getVorbisSound(number, budget, isLooped);
            if (sound == nullptr) complete = false;
        }
        if (sound != nullptr) {
            key.sound = sound;
            key.soundId = 0;
        }
    }
    return complete;
}

} // namespace rt4
