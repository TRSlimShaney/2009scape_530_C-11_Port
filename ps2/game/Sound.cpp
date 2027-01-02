// platform/SoundOutput.h for the console. The client has one output for its music and one for all other sounds; the console's sound
// module takes one. A thread adds them up and sends that on, a little ahead of what is heard.
#include "Sound.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include <audsrv.h>

#include "Ticks.h"
#include "platform/SoundOutput.h"

namespace platform {

namespace {

// What the client has written and the console hasn't taken yet: in stereo, one after the other, and around again. The client's
// thread only moves "written", the sending one only "taken".
struct Line {
    std::vector<int16_t> samples;
    int frames = 0;  // room
    volatile uint32_t written = 0, taken = 0;
    volatile bool isOpen = false;
    bool isStereo = false;
};
#ifdef PROFILE
volatile int s_gaps = 0, s_loudest = 0, s_sent = 0;
#endif
const int LINES = 4;
Line s_lines[LINES];
bool s_isWorking = false;

const int AT_ONCE = 256;               // frames
const int AHEAD = 1536;                // in the module: 70 ms. The client isn't asked again before 10 have gone by
alignas(64) int16_t s_sum[AT_ONCE * 2];

void mix() {
    int all[AT_ONCE * 2] = {};
    for (Line& line : s_lines) {
        if (!line.isOpen) continue;
        const int count = std::min((int)(line.written - line.taken), +AT_ONCE);
        for (int i = 0; i < count;) {  // as far as the end of the room, and from its start
            const int at = (int)((line.taken + (uint32_t)i) % (uint32_t)line.frames), run = std::min(count - i, line.frames - at);
            const int16_t* const from = &line.samples[(size_t)at * 2];
            int* const to = all + i * 2;
            for (int j = 0; j < run * 2; j++) to[j] += from[j];
            i += run;
        }
        line.taken = line.taken + (uint32_t)count;
#ifdef PROFILE
        if (count < AT_ONCE) s_gaps = s_gaps + 1;
#endif
    }
    for (int i = 0; i < AT_ONCE * 2; i++) s_sum[i] = (int16_t)std::max(-32768, std::min(all[i], 32767));
#ifdef PROFILE
    s_sent = s_sent + 1;
    for (int16_t sample : s_sum) s_loudest = std::max(+s_loudest, std::abs((int)sample));
#endif
}

void run() {
    for (;;) {
        ticks::wait(ticks::SOON);
        bool isOpen = false;
        for (const Line& line : s_lines) isOpen |= line.isOpen;
        if (!isOpen) continue;
        for (int queued = audsrv_queued() / 4; queued < AHEAD; queued += AT_ONCE) {
            mix();
            audsrv_play_audio(reinterpret_cast<const char*>(s_sum), sizeof s_sum);
        }
    }
}

} // namespace

std::unique_ptr<SoundOutput> SoundOutput::open(int sampleRate, int channels, int capacity) {
    if (!s_isWorking) return nullptr;
    for (int i = 0; i < LINES; i++) {
        Line& line = s_lines[i];
        if (line.isOpen) continue;
        audsrv_fmt_t format = {};
        format.freq = sampleRate;
        format.bits = 16;
        format.channels = 2;
        static int s_rate = 0;
        if (s_rate != sampleRate && audsrv_set_format(&format) != 0) return nullptr;
        s_rate = sampleRate;
        line.frames = capacity;
        line.samples.assign((size_t)capacity * 2, 0);
        line.written = line.taken = 0;
        line.isStereo = channels == 2;
        line.isOpen = true;
        return std::unique_ptr<SoundOutput>(new SoundOutput((uint32_t)i, channels * 2, capacity));
    }
    return nullptr;
}

SoundOutput::~SoundOutput() { s_lines[device_].isOpen = false; }  // its memory is for the next one: the thread may just be reading it

void SoundOutput::write(const int16_t* samples, int frames) {
    Line& line = s_lines[device_];
    while (frames <= capacity_ && queuedFrames() + frames > capacity_) ticks::wait(ticks::SAFELY);
    for (int i = 0; i < frames;) {
        const int at = (int)((line.written + (uint32_t)i) % (uint32_t)line.frames), run = std::min(frames - i, line.frames - at);
        int16_t* const to = &line.samples[(size_t)at * 2];
        if (line.isStereo) std::memcpy(to, samples + i * 2, (size_t)run * 4);
        else for (int j = 0; j < run; j++) to[j * 2] = to[j * 2 + 1] = samples[i + j];
        i += run;
    }
    line.written = line.written + (uint32_t)frames;
}

int SoundOutput::queuedFrames() const { return (int)(s_lines[device_].written - s_lines[device_].taken); }

void SoundOutput::clear() { s_lines[device_].taken = s_lines[device_].written; }

} // namespace platform

namespace sound {

void report() {
#ifdef PROFILE
    std::printf("SOUND %d parts sent, %d of them without all of a line, the loudest %d\n", platform::s_sent, platform::s_gaps, platform::s_loudest);
    platform::s_sent = platform::s_gaps = platform::s_loudest = 0;
#endif
}

void start() {
    audsrv_set_volume(MAX_VOLUME);
    platform::s_isWorking = true;
    ticks::startThread(platform::run, 16 * 1024, ticks::SENDING_PRIORITY);
}

} // namespace sound
