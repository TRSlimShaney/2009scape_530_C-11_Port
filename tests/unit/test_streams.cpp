// The players of sampled sounds: made-up sounds played, skipped, faded, looped and turned around at
// random, in mono and in stereo. The expected results were taken from the code that matched the Java
// client line by line (tag java-matching).
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "audio/AudioChannel.h"
#include "audio/PcmSound.h"
#include "audio/PcmStream.h"
#include "audio/SoundPcmStream.h"
#include "core/Random.h"
#include "jvm/jvm.h"

using namespace rt4;

namespace {

uint64_t hash;

void add(int v) {
    for (int shift = 0; shift < 32; shift += 8) hash = (hash ^ (((uint32_t)v >> shift) & 0xFF)) * 0x100000001b3ULL;
}

// One sound, from its start until 60 random operations later
void play(Random& random, bool stereo) {
    const int length = 1 + random.nextInt(400);
    Array<int8_t> samples(length);
    for (int i = 0; i < length; i++) samples[i] = (int8_t)random.nextInt(256);
    const int start = random.nextInt(length), end = start + random.nextInt(length - start + 1);
    const bool pingPong = random.nextInt(2) == 0;
    const int rate = random.nextInt(2) == 0 ? 256 : 1 + random.nextInt(900);
    Ref<PcmSound> sound = makeRef<PcmSound>(22050, samples, start, end, pingPong);
    Ref<SoundPcmStream> stream = SoundPcmStream::create(sound, rate, random.nextInt(16384), random.nextInt(16385));
    stream->setLoops(random.nextInt(6) - 1);
    for (int step = 0; step < 60; step++) {
        const int frames = random.nextInt(random.nextInt(4) == 0 ? 700 : 60);
        switch (random.nextInt(14)) {
        case 0: stream->fadeOutAndRelease(random.nextInt(8) == 0 ? 0 : 1 + random.nextInt(300)); break;
        case 1: stream->setRate(random.nextInt(2) == 0 ? 256 : 1 + random.nextInt(900)); break;
        case 2: stream->reverseDirection(); break;
        case 3: stream->setSamplePosition((random.nextInt(length + 2) - 1) * 256 + (random.nextInt(2) == 0 ? 0 : random.nextInt(256))); break;
        case 4: stream->setVolumeAndPan(random.nextInt(16384), random.nextInt(8) == 0 ? -1 : random.nextInt(16385)); break;
        case 5:
        case 6: stream->fadeToVolumeAndPan(random.nextInt(200), random.nextInt(16384), random.nextInt(16385)); break;
        case 7: stream->setLoops(random.nextInt(6) - 1); break;
        case 8:
        case 9: stream->skip(frames); break;
        default: {
            const int offset = random.nextInt(5);
            Array<int> output((offset + frames) * (stereo ? 2 : 1));
            stream->read(output, offset, frames);
            for (int i = 0; i < output.length(); i++) add(output[i]);
        }
        }
        // (Already past the end of the loop, the old code let a fade run backwards for a moment.)
        if (stream->sampleRate < 0 ? stream->samplePosition < start * 256 : stream->samplePosition >= end * 256) stream->setLoops(0);
        add(stream->samplePosition);
        add(stream->getAbsoluteRate());
        add(stream->getVolume());
        add(stream->getPan());
        add(stream->isTransitioning());
        add(stream->isOutOfBounds());
        add(stream->getActiveChannelCount());
        add(stream->getEffectiveVolume());
    }
}

} // namespace

int main() {
    const uint64_t expected[2] = {0x9578e6436e1423e6ULL, 0x008a561c5ccadaddULL};
    int bad = 0;
    for (int stereo = 0; stereo < 2; stereo++) {
        AudioChannel::stereo = stereo != 0;
        Random random(1234 + stereo);
        hash = 0xcbf29ce484222325ULL;
        for (int i = 0; i < 20000; i++) play(random, stereo != 0);
        if (hash != expected[stereo]) {
            std::printf("%s: got 0x%016llxULL, expected 0x%016llxULL\n", stereo ? "stereo" : "mono", (unsigned long long)hash, (unsigned long long)expected[stereo]);
            bad++;
        }
    }
    std::printf("test_streams: %d of 2 failed\n", bad);
    return bad == 0 ? 0 : 1;
}
