#include "audio/SynthInstrument.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "core/Random.h"

namespace rt4 {

namespace {

const int PERIOD = 32768;  // of the waves

struct Waves {
    int16_t sine[PERIOD];
    int8_t noise[PERIOD];

    Waves() {
        Random random(0);
        for (int8_t& value : noise) value = (int8_t)((random.nextInt() & 0x2) - 1);
        for (int i = 0; i < PERIOD; i++) sine[i] = (int16_t)truncToInt(std::sin((double)i / 5215.1903) * 16384.0);
    }
};

int waveAt(int form, int phase, int amplitude) {
    static const Waves waves;
    enum { SQUARE = 1, SINE, SAW, NOISE };
    const int place = phase & (PERIOD - 1);
    switch (form) {
    case SQUARE: return place < PERIOD / 2 ? amplitude : -amplitude;
    case SINE: return (Wrapping((int)waves.sine[place]) * amplitude) >> 14;
    case SAW: return ((Wrapping(place) * amplitude) >> 14) - amplitude;
    case NOISE: return waves.noise[(phase / 2607) & (PERIOD - 1)] * amplitude;
    default: return 0;
    }
}

// How far a wave moves with each sample: at the least, and what a full envelope adds to it.
struct Step {
    int least, range;

    Step(const SynthEnvelope& envelope, double samplesPerMilli, double pitch = 1.0)
        : least(truncToInt((double)envelope.low * 32.768 / samplesPerMilli)),
          range(truncToInt((double)(envelope.high - envelope.low) * 32.768 * pitch / samplesPerMilli)) {}
    int at(int level) const { return ((Wrapping(level) * range) >> 16) + least; }
};

} // namespace

void SynthInstrument::Modulation::decode(Buffer& data) {
    present = data.g1() != 0;
    if (!present) return;
    data.offset--;
    rate.decode(data);
    depth.decode(data);
}

void SynthInstrument::Modulation::reset() {
    rate.reset();
    depth.reset();
}

SynthInstrument::SynthInstrument(Buffer& data) {
    pitch_.decode(data);
    volume_.decode(data);
    vibrato_.decode(data);
    tremolo_.decode(data);
    gate_.decode(data);
    while (harmonics_.size() < 10) {
        const int volume = data.gsmarts();
        if (volume == 0) break;
        const int semitones = data.gsmart();
        const int delay = data.gsmarts();
        harmonics_.push_back(Harmonic{volume, semitones, delay});
    }
    echoDelay_ = data.gsmarts();
    echoVolume_ = data.gsmarts();
    length = data.g2();
    start = data.g2();
    filter_.decode(data, filterEnvelope_);
}

std::vector<int> SynthInstrument::play(int sampleCount) {
    std::vector<int> samples(sampleCount);
    if (length < 10) return samples;
    const double samplesPerMilli = (double)sampleCount / (double)length;
    addTones(samples, samplesPerMilli);
    if (gate_.present) applyGate(samples);
    if (echoDelay_ > 0 && echoVolume_ > 0) {
        const int delay = truncToInt((double)echoDelay_ * samplesPerMilli);
        for (int i = delay; i < sampleCount; i++) samples[i] += samples[i - delay] * echoVolume_ / 100;
    }
    if (!filter_.isEmpty()) applyFilter(samples);
    for (int& sample : samples) sample = std::max(-32768, std::min(sample, 32767));
    return samples;
}

void SynthInstrument::addTones(std::vector<int>& samples, double samplesPerMilli) {
    struct Oscillator {
        Wrapping phase;
        int delay, amplitude;
        Step step;
    };
    std::vector<Oscillator> oscillators;
    for (const Harmonic& harmonic : harmonics_) {
        Step step(pitch_, samplesPerMilli, std::pow(1.0057929410678534, (double)harmonic.semitones));
        oscillators.push_back(Oscillator{0, truncToInt((double)harmonic.delay * samplesPerMilli), (harmonic.volume << 14) / 100, step});
    }
    const int count = (int)samples.size();
    const Step vibratoStep(vibrato_.rate, samplesPerMilli), tremoloStep(tremolo_.rate, samplesPerMilli);
    Wrapping vibratoPhase, tremoloPhase;
    pitch_.reset();
    volume_.reset();
    vibrato_.reset();
    tremolo_.reset();
    for (int i = 0; i < count; i++) {
        int pitch = pitch_.next(count);
        int volume = volume_.next(count);
        if (vibrato_.present) {
            const int rate = vibrato_.rate.next(count), depth = vibrato_.depth.next(count);
            pitch += waveAt(vibrato_.rate.form, vibratoPhase, depth) >> 1;
            vibratoPhase += vibratoStep.at(rate);
        }
        if (tremolo_.present) {
            const int rate = tremolo_.rate.next(count), depth = tremolo_.depth.next(count);
            volume = (Wrapping(volume) * ((waveAt(tremolo_.rate.form, tremoloPhase, depth) >> 1) + 32768)) >> 15;
            tremoloPhase += tremoloStep.at(rate);
        }
        for (Oscillator& oscillator : oscillators) {
            if (i + oscillator.delay >= count) continue;
            samples[i + oscillator.delay] += waveAt(pitch_.form, oscillator.phase, (Wrapping(volume) * oscillator.amplitude) >> 15);
            oscillator.phase += oscillator.step.at(pitch);
        }
    }
}

// Lets the sound through and holds it back in turns.
void SynthInstrument::applyGate(std::vector<int>& samples) {
    const int count = (int)samples.size();
    const SynthEnvelope& range = gate_.rate;
    gate_.reset();
    bool closed = true;
    int time = 0;
    for (int& sample : samples) {
        const int closedLevel = gate_.rate.next(count), openLevel = gate_.depth.next(count);
        time += 256;
        if (time >= range.low + ((Wrapping(range.high - range.low) * (closed ? closedLevel : openLevel)) >> 8)) {
            time = 0;
            closed = !closed;
        }
        if (closed) sample = 0;
    }
}

void SynthInstrument::applyFilter(std::vector<int>& samples) {
    const int BLOCK = 128;  // the filter changes this often
    const int count = (int)samples.size();
    filterEnvelope_.reset();
    int level = filterEnvelope_.next(count + 1);
    filter_.compute((float)level / 65536.0f);
    // Each sample is made from the ones after it, not filtered yet, and the filtered ones before it.
    const int ahead = filter_.count(0);
    if (count < ahead + filter_.count(1)) return;
    const auto product = [](int sample, int factor) { return (int)(((int64_t)sample * factor) >> 16); };
    for (int i = 0; i < count; i++) {
        // (the last samples keep the filter of the block before them)
        if (i >= BLOCK && i % BLOCK == 0 && i < count - ahead) filter_.compute((float)level / 65536.0f);
        Wrapping sum = i + ahead < count ? product(samples[i + ahead], filter_.gain()) : 0;
        for (int j = std::max(0, i + ahead - count); j < ahead; j++) sum += product(samples[i + ahead - 1 - j], filter_.factor(0, j));
        for (int j = 0; j < std::min(i, filter_.count(1)); j++) sum -= product(samples[i - 1 - j], filter_.factor(1, j));
        samples[i] = sum;
        level = filterEnvelope_.next(count + 1);
    }
}

} // namespace rt4
