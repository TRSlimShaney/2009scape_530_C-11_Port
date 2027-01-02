#include "platform/MidiOutput.h"

#include <algorithm>
#include <chrono>
#include <cmath>

#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mmsystem.h>
#endif

namespace platform {

namespace {

const int NOTE_ON = 0x90, NOTE_OFF = 0x80, CONTROLLER = 0xB0;
const int VOLUME = 7, SUSTAIN = 64, ALL_SOUND_OFF = 120, ALL_NOTES_OFF = 123;
const int LATEST = 100;  // milliseconds: a note that is later than this isn't started any more

uint32_t controller(int channel, int number, int value) { return (uint32_t)(CONTROLLER | channel | number << 8 | value << 16); }

#if defined(_WIN32)

std::string nameOf(UINT device) {
    MIDIOUTCAPSW caps = {};
    if (midiOutGetDevCapsW(device, &caps, sizeof caps) != MMSYSERR_NOERROR) return "";
    char name[MAXPNAMELEN * 3 + 1] = {};
    WideCharToMultiByte(CP_UTF8, 0, caps.szPname, -1, name, sizeof name - 1, nullptr, nullptr);
    return name;
}

class WindowsPort : public MidiOutput::Port {
public:
    explicit WindowsPort(UINT device) : device_(device) {}
    ~WindowsPort() override {
        if (handle_ == nullptr) return;
        midiOutReset(handle_);
        midiOutClose(handle_);
    }
    bool open() override {
        if (midiOutOpen(&handle_, device_, 0, 0, CALLBACK_NULL) == MMSYSERR_NOERROR) return true;
        handle_ = nullptr;
        return false;
    }
    bool send(uint32_t message) override {
        const MMRESULT result = midiOutShortMsg(handle_, message);
        return result == MMSYSERR_NOERROR || result == MIDIERR_NOTREADY;  // (busy: only this message is lost)
    }

private:
    const UINT device_;
    HMIDIOUT handle_ = nullptr;
};

#endif

} // namespace

std::vector<std::string> MidiOutput::devices() {
    std::vector<std::string> names;
#if defined(_WIN32)
    for (UINT i = 0; i < midiOutGetNumDevs(); i++) {
        const std::string name = nameOf(i);
        if (!name.empty() && std::find(names.begin(), names.end(), name) == names.end()) names.push_back(name);
    }
#endif
    return names;
}

std::unique_ptr<MidiOutput> MidiOutput::open(const std::string& device) {
#if defined(_WIN32)
    for (UINT i = 0; i < midiOutGetNumDevs(); i++) {
        if (nameOf(i) == device) return std::unique_ptr<MidiOutput>(new MidiOutput(std::unique_ptr<Port>(new WindowsPort(i))));
    }
#endif
    return nullptr;
}

MidiOutput::MidiOutput(std::unique_ptr<Port> port) : port_(std::move(port)) {
    std::fill(channelVolumes_, channelVolumes_ + 16, 100);
    thread_ = std::thread([this] { run(); });
}

MidiOutput::~MidiOutput() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        isClosing_ = true;
    }
    changed_.notify_one();
    thread_.join();
}

void MidiOutput::send(uint32_t message, int64_t time) {
    if (failed_) return;
    std::lock_guard<std::mutex> lock(mutex_);
    const bool isFirst = waiting_.empty() || time < waiting_.begin()->first;
    waiting_.emplace(time, message);
    if (isFirst) changed_.notify_one();
}

void MidiOutput::setVolume(int volume) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (volume == volume_) return;
    volume_ = volume;
    volumeChanged_ = true;
    changed_.notify_one();
}

void MidiOutput::silence() {
    std::lock_guard<std::mutex> lock(mutex_);
    waiting_.clear();
    isSilenced_ = true;
    changed_.notify_one();
}

// ---- the thread ----------------------------------------------------------------------------

void MidiOutput::run() {
#if defined(_WIN32)
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_TIME_CRITICAL);  // it has little to do, but has to do it in time
#endif
    if (!port_->open()) {
        failed_ = true;
        return;
    }
    std::unique_lock<std::mutex> lock(mutex_);
    while (!isClosing_ && !failed_) {
        const int64_t now = MidiOutput::now();
        if (isSilenced_) {
            isSilenced_ = false;
            lock.unlock();
            silenceNow();
            lock.lock();
        } else if (volumeChanged_) {
            volumeChanged_ = false;
            sentVolume_ = volume_;
            lock.unlock();
            for (int channel = 0; channel < 16; channel++) sendVolume(channel);
            lock.lock();
        } else if (waiting_.empty()) {
            changed_.wait(lock);
        } else if (waiting_.begin()->first > now) {
            changed_.wait_for(lock, std::chrono::milliseconds(waiting_.begin()->first - now));
        } else {
            const int64_t time = waiting_.begin()->first;
            const uint32_t message = waiting_.begin()->second;
            waiting_.erase(waiting_.begin());
            if ((message & 0xF0) == NOTE_ON && now - time > LATEST) continue;
            lock.unlock();
            sendNow(message);
            lock.lock();
        }
    }
    lock.unlock();
    if (!failed_) silenceNow();
}

void MidiOutput::sendNow(uint32_t message) {
    const int channel = message & 0xF, type = message & 0xF0, first = message >> 8 & 0x7F, second = message >> 16 & 0x7F;
    if (type == CONTROLLER && first == VOLUME) {
        channelVolumes_[channel] = second;
        return sendVolume(channel);
    }
    if (type == NOTE_ON || type == NOTE_OFF) isDown_[channel][first] = type == NOTE_ON && second != 0;
    if (!port_->send(message)) failed_ = true;
}

// Devices play a channel as loud as the square of its volume.
void MidiOutput::sendVolume(int channel) {
    const int value = (int)(channelVolumes_[channel] * std::sqrt(sentVolume_ / 256.0) + 0.5);
    if (!port_->send(controller(channel, VOLUME, std::min(value, 127)))) failed_ = true;
}

void MidiOutput::silenceNow() {
    for (int channel = 0; channel < 16; channel++) {
        for (int key = 0; key < 128; key++) {  // not every device knows the messages for all of them
            if (isDown_[channel][key]) sendNow((uint32_t)(NOTE_OFF | channel | key << 8));
        }
        for (const int number : {SUSTAIN, ALL_NOTES_OFF, ALL_SOUND_OFF}) sendNow(controller(channel, number, 0));
    }
}

} // namespace platform
