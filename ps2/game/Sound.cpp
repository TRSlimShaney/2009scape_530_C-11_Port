// platform/SoundOutput.h for the console. The client has one output for its music and one for all other sounds; the console's sound
// module takes one. A thread adds them up and sends that on, a little ahead of what is heard.
#include "Sound.h"

#include <algorithm>
#include <cstdint>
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
        for (int i = 0; i < count; i++) {
            const size_t from = (line.taken + (uint32_t)i) % (uint32_t)line.frames * 2;
            all[i * 2] += line.samples[from];
            all[i * 2 + 1] += line.samples[from + 1];
        }
        line.taken = line.taken + (uint32_t)count;
    }
    for (int i = 0; i < AT_ONCE * 2; i++) s_sum[i] = (int16_t)std::max(-32768, std::min(all[i], 32767));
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
    for (int i = 0; i < frames; i++) {
        const size_t to = (line.written + (uint32_t)i) % (uint32_t)line.frames * 2;
        line.samples[to] = samples[line.isStereo ? i * 2 : i];
        line.samples[to + 1] = samples[line.isStereo ? i * 2 + 1 : i];
    }
    line.written = line.written + (uint32_t)frames;
}

int SoundOutput::queuedFrames() const { return (int)(s_lines[device_].written - s_lines[device_].taken); }

void SoundOutput::clear() { s_lines[device_].taken = s_lines[device_].written; }

} // namespace platform

namespace sound {

void start() {
    audsrv_set_volume(MAX_VOLUME);
    platform::s_isWorking = true;
    ticks::startThread(platform::run, 16 * 1024, ticks::SENDING_PRIORITY);
}

} // namespace sound
