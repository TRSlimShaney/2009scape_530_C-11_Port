#include "audio/SoundPcmStream.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

#include "audio/AudioChannel.h"
#include "config/GlobalConfig.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

SoundPcmStream::SoundPcmStream(const Ref<PcmSound>& sound, int sampleRate, int volume, int pan)
    : sampleRate(sampleRate), volume(volume), pan(pan) {
    this->sound = sound;
    jumpToVolume();
}

Ref<SoundPcmStream> SoundPcmStream::create(const Ref<PcmSound>& sound, int sampleRate, int volume, int pan) {
    if (sound->samples == nullptr || sound->samples.length() == 0) return nullptr;
    return makeRef<SoundPcmStream>(sound, sampleRate, volume, pan);
}

Ref<SoundPcmStream> SoundPcmStream::create(const Ref<PcmSound>& sound, int volume) {
    return create(sound, sound->rate * WHOLE / GlobalConfig::AUDIO_SAMPLE_RATE, volume << 6, 8192);
}

// ---- volume --------------------------------------------------------------------------------

int SoundPcmStream::leftVolumeOf(int volume, int pan) {
    return pan < 0 ? volume : truncToInt((double)volume * std::sqrt((double)(16384 - pan) / 8192.0) + 0.5);
}

int SoundPcmStream::rightVolumeOf(int volume, int pan) {
    return pan < 0 ? -volume : truncToInt((double)volume * std::sqrt((double)pan / 8192.0) + 0.5);
}

void SoundPcmStream::jumpToVolume() {
    currentVolume_ = volume;
    leftVolume_ = leftVolumeOf(volume, pan);
    rightVolume_ = rightVolumeOf(volume, pan);
}

void SoundPcmStream::setVolume(int volume) {
    AudioLock lock;
    setVolumeAndPan(volume << 6, getPan());
}

void SoundPcmStream::setVolumeAndPan(int volume, int pan) {
    this->volume = volume;
    this->pan = pan;
    fadeRemaining_ = 0;
    jumpToVolume();
}

void SoundPcmStream::fadeToVolumeAndPan(int frames, int volume, int pan) {
    if (frames == 0) {
        setVolumeAndPan(volume, pan);
        return;
    }
    const int change = volume - currentVolume_;
    const int leftChange = leftVolumeOf(volume, pan) - leftVolume_;
    const int rightChange = rightVolumeOf(volume, pan) - rightVolume_;
    if (leftChange == 0 && rightChange == 0) {
        fadeRemaining_ = 0;
        return;
    }
    // At least one of the volumes must change with every frame.
    frames = std::min(frames, std::max(std::abs(change), std::max(std::abs(leftChange), std::abs(rightChange))));
    fadeRemaining_ = frames;
    this->volume = volume;
    this->pan = pan;
    volumeStep_ = change / frames;
    leftVolumeStep_ = leftChange / frames;
    rightVolumeStep_ = rightChange / frames;
}

void SoundPcmStream::fadeOutAndRelease(int frames) {
    if (frames == 0) {
        setVolumeAndPan(0, getPan());
        finished = true;
    } else if (leftVolume_ == 0 && rightVolume_ == 0) {
        fadeRemaining_ = 0;
        volume = 0;
        currentVolume_ = 0;
        finished = true;
    } else {
        frames = std::min(frames, std::max(std::abs(currentVolume_), std::max(std::abs(leftVolume_), std::abs(rightVolume_))));
        fadeRemaining_ = frames;
        volume = RELEASED;
        volumeStep_ = -currentVolume_ / frames;
        leftVolumeStep_ = -leftVolume_ / frames;
        rightVolumeStep_ = -rightVolume_ / frames;
    }
}

void SoundPcmStream::cancelFade() {
    if (fadeRemaining_ == 0) return;
    if (volume == RELEASED) volume = 0;
    fadeRemaining_ = 0;
    jumpToVolume();
}

// The steps of a fade are whole numbers, so it can end some way off. The rest is then faded one by
// one. Returns whether the stream has finished with this.
bool SoundPcmStream::finishFade() {
    const int target = getVolume();
    const int targetLeft = volume == RELEASED ? 0 : leftVolumeOf(target, pan);
    const int targetRight = volume == RELEASED ? 0 : rightVolumeOf(target, pan);
    if (currentVolume_ == target && leftVolume_ == targetLeft && rightVolume_ == targetRight) {
        if (volume != RELEASED) return false;
        volume = 0;
        finished = true;
        return true;
    }
    const auto stepTowards = [this](int from, int to) {
        const int distance = std::abs(to - from);
        if (distance != 0 && (fadeRemaining_ == 0 || fadeRemaining_ > distance)) fadeRemaining_ = distance;
        return from < to ? 1 : from > to ? -1 : 0;
    };
    volumeStep_ = stepTowards(currentVolume_, target);
    leftVolumeStep_ = stepTowards(leftVolume_, targetLeft);
    rightVolumeStep_ = stepTowards(rightVolume_, targetRight);
    return false;
}

int SoundPcmStream::getEffectiveVolume() {
    int loudness = std::abs((currentVolume_ * 3) >> 6);
    // A sound that ends counts for less the closer it is to its end.
    if (loopCount == 0) loudness -= divide(Wrapping(loudness) * samplePosition, sound->samples.length() * WHOLE);
    else if (loopCount > 0) loudness -= (int)(Wrapping(loudness) * sound->start) / sound->samples.length();
    return std::min(loudness, 255);
}

// ---- position ------------------------------------------------------------------------------

void SoundPcmStream::setSamplePosition(int position) {
    samplePosition = std::max(-1, std::min(position, sound->samples.length() * WHOLE));
}

// Before playing on. Returns false if the stream is past the end it moves to.
bool SoundPcmStream::enterSound() {
    if (sound->end <= sound->start || sound->start < 0 || sound->end > sound->samples.length()) loopCount = 0;
    const int length = sound->samples.length() * WHOLE;
    if (samplePosition < 0) {
        if (sampleRate <= 0) return false;
        samplePosition = 0;
    }
    if (samplePosition >= length) {
        if (sampleRate >= 0) return false;
        samplePosition = length - 1;
    }
    return true;
}

void SoundPcmStream::leaveSound() {
    cancelFade();
    finished = true;
}

// Takes the position back into the loop, if it has just moved past the loop's end; otherwise returns false.
bool SoundPcmStream::wrapAround() {
    const int loopStart = sound->start * WHOLE, loopEnd = sound->end * WHOLE;
    const bool backwards = sampleRate < 0;
    if (backwards ? samplePosition >= loopStart : samplePosition < loopEnd) return false;
    if (sound->pingPongLoop) {
        samplePosition = 2 * (backwards ? loopStart : loopEnd) - samplePosition - 1;
        sampleRate = -sampleRate;
        if (loopCount > 0) loopCount--;
        return true;
    }
    const int loopLength = loopEnd - loopStart;
    int loops = (backwards ? loopEnd - samplePosition - 1 : samplePosition - loopStart) / loopLength;
    if (loopCount > 0) {
        loops = std::min(loops, loopCount);
        loopCount -= loops;
    }
    samplePosition += backwards ? loops * loopLength : -loops * loopLength;
    return true;
}

void SoundPcmStream::skip(int frames) {
    if (fadeRemaining_ > frames) {
        currentVolume_ += volumeStep_ * frames;
        leftVolume_ += leftVolumeStep_ * frames;
        rightVolume_ += rightVolumeStep_ * frames;
        fadeRemaining_ -= frames;
    } else if (fadeRemaining_ > 0) {
        if (volume == RELEASED) {
            volume = 0;
            finished = true;
            frames = fadeRemaining_;
        }
        fadeRemaining_ = 0;
        jumpToVolume();
    }
    if (!enterSound()) {
        leaveSound();
        return;
    }
    samplePosition = samplePosition + Wrapping(sampleRate) * frames;
    while (loopCount != 0) {
        if (!wrapAround()) return;
    }
    if (isOutOfBounds()) {
        samplePosition = sampleRate < 0 ? -1 : sound->samples.length() * WHOLE;
        leaveSound();
    }
}

void SoundPcmStream::read(ArrayView<int> buffer, int offset, int frames) {
    if (volume == 0 && fadeRemaining_ == 0) {
        skip(frames);
        return;
    }
    if (!enterSound()) {
        leaveSound();
        return;
    }
    const Array<int8_t>& samples = sound->samples;
    const int endFrame = offset + frames;
    int frame = offset;
    while (loopCount != 0) {
        // Between the last sample before the end of the loop and the one that is played next
        const bool backwards = sampleRate < 0;
        const int next = samples[backwards == sound->pingPongLoop ? sound->start : sound->end - 1];
        frame = play(buffer, frame, endFrame, (backwards ? sound->start : sound->end) * WHOLE, next);
        if (!wrapAround()) return;
    }
    play(buffer, frame, endFrame, sampleRate < 0 ? 0 : samples.length() * WHOLE, 0);
    if (isOutOfBounds()) {
        samplePosition = sampleRate < 0 ? -1 : samples.length() * WHOLE;
        leaveSound();
    }
}

// ---- mixing --------------------------------------------------------------------------------

// Plays until endFrame, or until the position passes the limit. Returns the frame it got to.
// sampleAtLimit is what the sound goes to on the other side of the limit.
int SoundPcmStream::play(ArrayView<int> buffer, int frame, int endFrame, int limit, int sampleAtLimit) {
    while (fadeRemaining_ > 0) {
        const int from = frame;
        frame = playFrames(buffer, frame, std::min(frame + fadeRemaining_, endFrame), limit, sampleAtLimit);
        fadeRemaining_ -= frame - from;
        if (fadeRemaining_ != 0) return frame;
        if (finishFade()) return endFrame;
    }
    return playFrames(buffer, frame, endFrame, limit, sampleAtLimit);
}

int SoundPcmStream::playFrames(ArrayView<int> buffer, int frame, int endFrame, int limit, int sampleAtLimit) {
    const int8_t* const samples = sound->samples.data();
    // The frame at which the position will have moved by more than this distance
    const auto frameAfter = [&](int distance) {
        return sampleRate == 0 ? endFrame : std::max(frame, std::min(endFrame, frame + (distance + sampleRate) / sampleRate));
    };
    int end;
    if (std::abs(sampleRate) == WHOLE && samplePosition % WHOLE == 0) {
        const int framesLeft = sampleRate > 0 ? (limit - samplePosition) / WHOLE : (samplePosition - limit) / WHOLE + 1;
        if (framesLeft < 0 && fadeRemaining_ > 0) {
            // Already past the limit, the original takes the volumes it isn't mixing with back by as many
            // steps, which changes how long the fade lasts.
            if (AudioChannel::stereo) {
                currentVolume_ += volumeStep_ * framesLeft;
            } else {
                leftVolume_ += leftVolumeStep_ * framesLeft;
                rightVolume_ += rightVolumeStep_ * framesLeft;
            }
        }
        end = std::max(frame, std::min(endFrame, frame + framesLeft));
        mix(buffer, frame, end, [=](int position) { return samples[position >> 8] * 256; });
    } else if (sampleRate >= 0) {
        end = frameAfter(limit - samplePosition - 257);
        mix(buffer, frame, end, [=](int position) {
            const int8_t* const sample = samples + (position >> 8);
            return sample[0] * 256 + (sample[1] - sample[0]) * (position & 0xFF);
        });
        frame = end;
        end = frameAfter(limit - samplePosition - 1);
        mix(buffer, frame, end, [=](int position) {
            const int sample = samples[position >> 8];
            return sample * 256 + (sampleAtLimit - sample) * (position & 0xFF);
        });
    } else {
        end = frameAfter(limit - samplePosition + 256);
        mix(buffer, frame, end, [=](int position) {
            const int8_t* const sample = samples + (position >> 8);
            return sample[-1] * 256 + (sample[0] - sample[-1]) * (position & 0xFF);
        });
        frame = end;
        end = frameAfter(limit - samplePosition);
        mix(buffer, frame, end, [=](int position) { return sampleAtLimit * 256 + (samples[position >> 8] - sampleAtLimit) * (position & 0xFF); });
    }
    return end;
}

// Adds the frames up to endFrame to the buffer; sampleAt gives 256 times the sample at a position.
template <typename SampleAt>
void SoundPcmStream::mix(ArrayView<int> buffer, int frame, int endFrame, const SampleAt& sampleAt) {
    if (frame >= endFrame) return;
    const bool fading = fadeRemaining_ > 0;
    const int volumeStep = fading ? volumeStep_ : 0;
    const int leftStep = fading ? leftVolumeStep_ : 0;
    const int rightStep = fading ? rightVolumeStep_ : 0;
    int position = samplePosition;
    if (AudioChannel::stereo) {
        int left = leftVolume_, right = rightVolume_;
        int* out = &buffer[frame * 2];
        for (int i = frame; i < endFrame; i++) {
            const int sample = sampleAt(position);
            *out++ += (sample * left) >> 6;
            *out++ += (sample * right) >> 6;
            left += leftStep;
            right += rightStep;
            position += sampleRate;
        }
    } else {
        int volume = currentVolume_;
        int* out = &buffer[frame];
        for (int i = frame; i < endFrame; i++) {
            *out++ += (sampleAt(position) * volume) >> 6;
            volume += volumeStep;
            position += sampleRate;
        }
    }
    currentVolume_ += volumeStep * (endFrame - frame);
    leftVolume_ += leftStep * (endFrame - frame);
    rightVolume_ += rightStep * (endFrame - frame);
    samplePosition = position;
}

} // namespace rt4
