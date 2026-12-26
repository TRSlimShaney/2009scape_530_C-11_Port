#include "platform/SoundOutput.h"

#include <SDL.h>

#include <algorithm>

namespace platform {

std::unique_ptr<SoundOutput> SoundOutput::open(int sampleRate, int channels, int capacity) {
    static const bool isWorking = SDL_InitSubSystem(SDL_INIT_AUDIO) == 0;
    if (!isWorking) return nullptr;
    SDL_AudioSpec wanted, got;
    SDL_zero(wanted);
    wanted.freq = sampleRate;
    wanted.format = AUDIO_S16SYS;
    wanted.channels = (Uint8)channels;
    wanted.samples = 512;
    const SDL_AudioDeviceID device = SDL_OpenAudioDevice(nullptr, 0, &wanted, &got, 0);
    if (device == 0) return nullptr;
    SDL_PauseAudioDevice(device, 0);
    return std::unique_ptr<SoundOutput>(new SoundOutput(device, channels * 2, capacity));
}

SoundOutput::~SoundOutput() { SDL_CloseAudioDevice(device_); }

void SoundOutput::write(const int16_t* samples, int frames) {
    while (frames <= capacity_ && (int)SDL_GetQueuedAudioSize(device_) / bytesPerFrame_ + frames > capacity_) SDL_Delay(1);
    SDL_QueueAudio(device_, samples, (Uint32)(frames * bytesPerFrame_));
}

int SoundOutput::queuedFrames() const { return std::min((int)SDL_GetQueuedAudioSize(device_) / bytesPerFrame_, capacity_); }

void SoundOutput::clear() { SDL_ClearQueuedAudio(device_); }

} // namespace platform
