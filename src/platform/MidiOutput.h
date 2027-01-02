// Not in the original: a MIDI device of the computer, which plays the music instead of the game's instruments.
#ifndef RT4_PLATFORM_MIDIOUTPUT_H
#define RT4_PLATFORM_MIDIOUTPUT_H

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "core/MonotonicClock.h"

namespace platform {

// Sends each message when its time comes, from a thread of its own. A message is a status byte with its data
// bytes above it.
class MidiOutput {
public:
    // What the messages go to. All is called from that thread, as opening one can take seconds.
    class Port {
    public:
        virtual ~Port() {}  // closes it
        virtual bool open() = 0;
        virtual bool send(uint32_t message) = 0;  // false if the device is gone
    };

    static std::vector<std::string> devices();  // their names; none where the port has no support for them
    static std::unique_ptr<MidiOutput> open(const std::string& device);  // null if there is none of that name

    explicit MidiOutput(std::unique_ptr<Port> port);
    ~MidiOutput();  // silences and closes it
    MidiOutput(const MidiOutput&) = delete;
    MidiOutput& operator=(const MidiOutput&) = delete;

    static int64_t now() { return rt4::MonotonicClock::nanoseconds() / 1000000; }  // milliseconds, by a clock that nobody sets: the computer corrects its time of day now and then
    void send(uint32_t message, int64_t time);
    void setVolume(int volume);  // 0 to 256, at once: over the volumes in the messages
    void silence();  // at once, and what still waits isn't sent
    bool failed() const { return failed_; }

private:
    void run();
    void sendNow(uint32_t message);
    void sendVolume(int channel);
    void silenceNow();

    const std::unique_ptr<Port> port_;
    std::mutex mutex_;
    std::condition_variable changed_;
    std::multimap<int64_t, uint32_t> waiting_;
    int volume_ = 256;
    bool volumeChanged_ = false, isSilenced_ = false, isClosing_ = false;
    std::atomic<bool> failed_{false};
    // Only for the thread
    int channelVolumes_[16], sentVolume_ = 256;
    bool isDown_[16][128] = {};
    std::thread thread_;
};

} // namespace platform

#endif
