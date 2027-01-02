#include "audio/AudioChannel.h"

#include <algorithm>
#include <atomic>
#include <thread>

#include "config/GlobalConfig.h"
#include "core/ErrorLog.h"
#include "core/Errors.h"
#include "core/MonotonicClock.h"
#include "core/Object.h"
#include "platform/Platform.h"

namespace rt4 {

namespace {

const int SAMPLE_RATE = GlobalConfig::AUDIO_SAMPLE_RATE;

// Runs while there are channels.
class AudioThread {
public:
    void add(const Ref<AudioChannel>& channel) {
        std::lock_guard<std::mutex> lock(mutex_);
        channels_.push_back(channel);
        if (thread_.joinable()) return;
        stop_ = false;
        thread_ = std::thread([this] { run(); });
    }

    void remove(AudioChannel* channel) {
        std::thread last;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            channels_.erase(std::remove_if(channels_.begin(), channels_.end(), [=](const Ref<AudioChannel>& c) { return c.get() == channel; }), channels_.end());
            if (!channels_.empty()) return;
            stop_ = true;
            last.swap(thread_);
        }
        if (last.joinable()) last.join();
    }

private:
    void run() {
        while (!stop_) {
            std::vector<Ref<AudioChannel>> channels;
            {
                std::lock_guard<std::mutex> lock(mutex_);
                channels = channels_;
            }
            for (const Ref<AudioChannel>& channel : channels) channel->update();
            channels.clear();
            platform::sleep(10);
        }
    }

    std::mutex mutex_;
    std::vector<Ref<AudioChannel>> channels_;
    std::thread thread_;
    std::atomic<bool> stop_{false};
};

AudioThread& audioThread() {
    static AudioThread* const instance = new AudioThread();  // never destroyed: the process may end while it runs
    return *instance;
}

} // namespace

bool AudioChannel::stereo = false;

Ref<AudioChannel> AudioChannel::open(int framesAhead, const Ref<PcmStream>& stream) {
    Ref<AudioChannel> channel = makeRef<AudioChannel>(framesAhead, stream);
    if (channel->openLine()) audioThread().add(channel);
    else channel->closed_ = true;
    return channel;
}

AudioChannel::AudioChannel(int framesAhead, const Ref<PcmStream>& stream)
    : stream_(stream), mixedAt_(MonotonicClock::currentTimeMillis()), framesAhead_(framesAhead),
      capacity_(std::min((framesAhead & -1024) + 1024, (int)MAX_CAPACITY)), mixed_(BLOCK * (stereo ? 2 : 1)), output_(mixed_.length()) {}

AudioChannel::~AudioChannel() { closeLine(); }

bool AudioChannel::openLine() {
    closeLine();
    line_ = platform::SoundOutput::open(SAMPLE_RATE, mixed_.length() / BLOCK, capacity_);
    ignoreGap_ = true;
    return line_ != nullptr;
}

void AudioChannel::closeLine() {
    line_.reset();
}

void AudioChannel::discardQueued() {
    std::lock_guard<std::mutex> lock(mutex_);
    ignoreGap_ = true;
    if (line_ != nullptr) line_->clear();
}

void AudioChannel::ignoreGap() {
    std::lock_guard<std::mutex> lock(mutex_);
    ignoreGap_ = true;
}

void AudioChannel::quit() {
    audioThread().remove(this);
    std::lock_guard<std::mutex> lock(mutex_);
    closed_ = true;
    closeLine();
}

void AudioChannel::update() {
    std::lock_guard<std::mutex> lock(mutex_);
    const int64_t now = MonotonicClock::currentTimeMillis();
    if (closed_ || now < reopenAt_) return;
    bool playing = false;
    try {
        playing = (line_ != 0 || openLine()) && fill(now);
    } catch (const Error& ex) {
        reportError(ex);
    }
    if (!playing) {
        closeLine();
        reopenAt_ = now + 2000;
    }
    // Without a line, the stream still goes on, some five seconds late.
    if (now > mixedAt_ + 500000) mixedAt_ = now;
    AudioLock streams;
    while (now > mixedAt_ + 5000) {
        framesToChoice_ = std::max(framesToChoice_ - BLOCK, 0);
        stream_->skip(BLOCK);
        mixedAt_ += BLOCK * 1000 / SAMPLE_RATE;
    }
}

namespace {

// With 8 bits fewer each, and not more than fit
void toOutput(const int* from, int count, int16_t* to) {
    int i = 0;
#ifdef _EE
    if (((reinterpret_cast<uintptr_t>(from) | reinterpret_cast<uintptr_t>(to)) & 15) == 0) {
        alignas(16) const int32_t limits[2][4] = {{0x7FFF, 0x7FFF, 0x7FFF, 0x7FFF}, {-0x8000, -0x8000, -0x8000, -0x8000}};
        for (; i + 8 <= count; i += 8) {
            __asm__(
                "lq $10, 0(%[limits])\n\tlq $11, 16(%[limits])\n\t"
                "lq $8, 0(%[from])\n\tlq $9, 16(%[from])\n\t"
                "psraw $8, $8, 8\n\tpsraw $9, $9, 8\n\t"
                "pminw $8, $8, $10\n\tpminw $9, $9, $10\n\t"
                "pmaxw $8, $8, $11\n\tpmaxw $9, $9, $11\n\t"
                "ppach $8, $9, $8\n\tsq $8, 0(%[to])"
                : : [from] "r"(from + i), [to] "r"(to + i), [limits] "r"(limits) : "$8", "$9", "$10", "$11", "memory");
        }
    }
#endif
    for (; i < count; i++) to[i] = (int16_t)std::max(-0x8000, std::min(from[i] >> 8, 0x7FFF));
}

} // namespace

// Mixes ahead as much as is missing. Returns false if the line has stopped taking anything.
bool AudioChannel::fill(int64_t now) {
    int queued = line_->queuedFrames();
    consumed_ = std::max(consumed_, queuedBefore_ - queued);
    int target = std::min(framesAhead_ + extraFrames_, MAX_CAPACITY - BLOCK);
    if (capacity_ < target + BLOCK) {
        capacity_ = std::min(capacity_ + 1024, (int)MAX_CAPACITY);
        queued = 0;
        if (!openLine()) return false;
        if (capacity_ < target + BLOCK) {
            target = capacity_ - BLOCK;
            extraFrames_ = target - framesAhead_;
        }
    }
    while (queued < target) {
        queued += BLOCK;
        mixBlock();
        toOutput(mixed_.data(), mixed_.length(), output_.data());
        line_->write(output_.data(), BLOCK);
    }
    if (now > periodEnd_) {
        if (ignoreGap_) {
            ignoreGap_ = false;
        } else if (consumed_ == 0 && consumedBefore_ == 0) {
            return false;
        } else {
            extraFrames_ = std::min(consumedBefore_, consumed_);
            consumedBefore_ = consumed_;
        }
        periodEnd_ = now + 2000;
        consumed_ = 0;
    }
    queuedBefore_ = queued;
    return true;
}

void AudioChannel::mixBlock() {
    std::fill(mixed_.begin(), mixed_.end(), 0);
    AudioLock streams;
    framesToChoice_ -= BLOCK;
    if (framesToChoice_ <= 0) {
        framesToChoice_ = std::max(framesToChoice_ + SAMPLE_RATE / 16, 0);
        chooseVoices();
    }
    stream_->read(mixed_, 0, BLOCK);
    mixedAt_ = MonotonicClock::currentTimeMillis();
}

namespace {

void silence(PcmStream* stream) {
    if (stream->sound != nullptr) stream->sound->voices = 0;
    stream->active = false;
    std::vector<PcmStream*> parts;
    stream->listParts(parts);
    for (PcmStream* part : parts) silence(part);
}

} // namespace

// Only so many voices are heard at once: the loudest ones. A sound that is already heard from
// another stream has to wait for a lower level each time.
void AudioChannel::chooseVoices() {
    silence(stream_.get());
    enqueue(stream_.get(), stream_->getEffectiveVolume());
    const auto anyWaiting = [this] {
        return std::any_of(waiting_, waiting_ + LEVELS, [](const std::vector<PcmStream*>& level) { return !level.empty(); });
    };
    std::vector<PcmStream*> parts;
    int voices = 0;
    for (int round = LEVELS - 1; voices < MAX_VOICES && anyWaiting(); round--) {
        // Round 7 looks at level 7 only; round 3 at level 3, and at level 7 for sounds heard once; round -1
        // at level 3 for those heard once, and at level 7 for those heard twice; and so on.
        int heard = round < 0 ? -(round >> 2) : 0;
        for (int level = round < 0 ? round & 3 : round; level < LEVELS && voices < MAX_VOICES; level += 4, heard++) {
            std::vector<PcmStream*>& waiting = waiting_[level];
            size_t kept = 0;
            for (size_t i = 0; i < waiting.size(); i++) {  // (it can grow meanwhile)
                PcmStream* const stream = waiting[i];
                if (stream->sound != nullptr && stream->sound->voices > heard) {
                    waiting[kept++] = stream;
                    continue;
                }
                stream->active = true;
                const int taken = stream->getActiveChannelCount();
                voices += taken;
                if (stream->sound != nullptr) stream->sound->voices += taken;
                if (voices >= MAX_VOICES) break;
                parts.clear();
                stream->listParts(parts);
                for (PcmStream* part : parts) enqueue(part, (stream->priority * part->getEffectiveVolume()) >> 8);
            }
            waiting.resize(kept);
        }
    }
    for (std::vector<PcmStream*>& level : waiting_) level.clear();
}

void AudioChannel::enqueue(PcmStream* stream, int priority) {
    stream->priority = priority;
    waiting_[priority >> 5].push_back(stream);
}

} // namespace rt4
