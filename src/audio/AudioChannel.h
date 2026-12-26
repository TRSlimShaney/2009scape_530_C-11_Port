#ifndef RT4_AUDIOCHANNEL_H
#define RT4_AUDIOCHANNEL_H

#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

#include "audio/PcmStream.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "platform/SoundOutput.h"

namespace rt4 {

// Plays a stream on an audio line of its own. A thread shared by all channels keeps a number of
// frames mixed ahead; when the line is found to run dry in between, that number goes up.
class AudioChannel : public Object {
public:
    static bool stereo;  // for all channels; only changed while none is open

    // Without a working audio device, the channel stays silent and the stream isn't played.
    static Ref<AudioChannel> open(int framesAhead, const Ref<PcmStream>& stream);
    explicit AudioChannel(int framesAhead, const Ref<PcmStream>& stream);
    ~AudioChannel();

    void discardQueued();  // drops what is mixed but not heard yet
    void ignoreGap();      // the game is busy: the line may run dry without it meaning anything
    void quit();
    void update();  // for the audio thread

private:
    static const int BLOCK = 256;  // frames mixed at a time
    static const int MAX_CAPACITY = 16384;
    static const int MAX_VOICES = 32;
    static const int LEVELS = 8;  // of priority

    bool openLine();
    void closeLine();
    bool fill(int64_t now);
    void mixBlock();
    void chooseVoices();
    void enqueue(PcmStream* stream, int priority);

    std::mutex mutex_;
    const Ref<PcmStream> stream_;
    std::unique_ptr<platform::SoundOutput> line_;
    bool closed_ = false;
    int64_t reopenAt_ = 0;  // while the line is closed for a moment
    int64_t mixedAt_;

    const int framesAhead_;
    int extraFrames_ = 0;
    int capacity_;                       // of the line
    int queuedBefore_ = 0;               // frames, after the last update
    int consumed_ = 0;                   // the most frames played between two updates in this period
    int consumedBefore_ = 0;             // and in the one before
    int64_t periodEnd_ = 0;
    bool ignoreGap_ = true;

    int framesToChoice_ = 0;
    std::vector<PcmStream*> waiting_[LEVELS];
    UniqueArray<int> mixed_;
    std::vector<int16_t> output_;
};

} // namespace rt4

#endif
