#ifndef RT4_PLATFORM_SOUNDOUTPUT_H
#define RT4_PLATFORM_SOUNDOUTPUT_H

#include <cstdint>
#include <memory>

namespace platform {

// Plays what is written to it: signed 16-bit samples, a frame being one for each channel.
class SoundOutput {
public:
    // Null if there is no device for it. capacity: the most frames that can wait to be played.
    static std::unique_ptr<SoundOutput> open(int sampleRate, int channels, int capacity);
    ~SoundOutput();
    SoundOutput(const SoundOutput&) = delete;
    SoundOutput& operator=(const SoundOutput&) = delete;

    void write(const int16_t* samples, int frames);  // waits until there is room
    int queuedFrames() const;
    void clear();  // what waits isn't played

private:
    SoundOutput(uint32_t device, int bytesPerFrame, int capacity) : device_(device), bytesPerFrame_(bytesPerFrame), capacity_(capacity) {}

    const uint32_t device_;
    const int bytesPerFrame_, capacity_;
};

} // namespace platform

#endif
