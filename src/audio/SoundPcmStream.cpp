#include "audio/SoundPcmStream.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <type_traits>

#include "audio/AudioChannel.h"
#include "audio/SoundChip.h"
#include "audio/SoundMath.h"
#include "config/GlobalConfig.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

SoundPcmStream::SoundPcmStream(const Ref<PcmSound>& sound, int sampleRate, int volume, int pan)
    : sampleRate(sampleRate), volume(volume), pan(pan) {
    this->sound = sound;
    isOnChip = sound->chipPlace != -1;
    jumpToVolume();
}

Ref<SoundPcmStream> SoundPcmStream::create(const Ref<PcmSound>& sound, int sampleRate, int volume, int pan) {
    if (sound->length() == 0) return nullptr;
    return makeRef<SoundPcmStream>(sound, sampleRate, volume, pan);
}

Ref<SoundPcmStream> SoundPcmStream::create(const Ref<PcmSound>& sound, int volume) {
    return create(sound, sound->rate * WHOLE / GlobalConfig::AUDIO_SAMPLE_RATE, volume << 6, 8192);
}

// ---- volume --------------------------------------------------------------------------------

int SoundPcmStream::leftVolumeOf(int volume, int pan) {
    return pan < 0 ? volume : soundInt((SoundReal)volume * soundRoot((SoundReal)(16384 - pan) / (SoundReal)8192.0) + (SoundReal)0.5);
}

int SoundPcmStream::rightVolumeOf(int volume, int pan) {
    return pan < 0 ? -volume : soundInt((SoundReal)volume * soundRoot((SoundReal)pan / (SoundReal)8192.0) + (SoundReal)0.5);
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
    if (loopCount == 0) loudness -= divide(Wrapping(loudness) * samplePosition, sound->length() * WHOLE);
    else if (loopCount > 0) loudness -= (int)(Wrapping(loudness) * sound->start) / sound->length();
    return std::min(loudness, 255);
}

// ---- position ------------------------------------------------------------------------------

void SoundPcmStream::setSamplePosition(int position) {
    samplePosition = std::max(-1, std::min(position, sound->length() * WHOLE));
}

// Before playing on. Returns false if the stream is past the end it moves to.
bool SoundPcmStream::enterSound() {
    if (sound->end <= sound->start || sound->start < 0 || sound->end > sound->length()) loopCount = 0;
    const int length = sound->length() * WHOLE;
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
        samplePosition = sampleRate < 0 ? -1 : sound->length() * WHOLE;
        leaveSound();
    }
}

SoundPcmStream::~SoundPcmStream() {
    if (chipVoice_ == -1) return;
    ChipVoices::add({ChipVoices::timeOf(0), (uint8_t)chipVoice_, SoundChip::STOP, 0, 0, 0, 0});
    ChipVoices::giveBack(chipVoice_);
}

// It goes on as if it were silent, which also gives the volumes and the place at the end of these frames.
void SoundPcmStream::readByChip(int offset, int frames) {
    const auto toChip = [](int volume) { return (uint16_t)std::max(0, std::min(volume, +SoundChip::LOUDEST)); };
    const uint16_t leftBefore = toChip(leftVolume_), rightBefore = toChip(rightVolume_);
    const int position = samplePosition;
    skip(frames);
    const uint16_t left = toChip(leftVolume_), right = toChip(rightVolume_), pitch = ChipVoices::pitchOf(std::abs(sampleRate));
    const int loudness = std::max(std::max(left, right), std::max(leftBefore, rightBefore));
    const uint32_t when = ChipVoices::timeOf(offset);
    if (chipVoice_ == -1) {
        if (loudness == 0 || isOutOfBounds()) return;
        chipVoice_ = ChipVoices::take(*this, loudness);
        if (chipVoice_ == -1) return;
        // From the middle of a sound only a whole block can be the first.
        const int block = std::max(position, 0) / WHOLE / PackedSamples::PER_BLOCK, loop = loopCount != 0 ? sound->start / PackedSamples::PER_BLOCK : 0;
        ChipVoices::add({when, (uint8_t)chipVoice_, SoundChip::START, pitch, leftBefore, rightBefore, (uint32_t)(sound->chipPlace + block) << 15 | (uint32_t)((loop - block) & 0x7FFF)});
        chipPitch_ = pitch;
        chipLeft_ = leftBefore;
        chipRight_ = rightBefore;
    }
    ChipVoices::tell(chipVoice_, loudness);
    // A tenth of a decibel can wait until it is more.
    const auto isOther = [](int is, int was) { return std::abs(is - was) * 64 > was; };
    if (pitch != chipPitch_ || isOther(left, chipLeft_) || isOther(right, chipRight_)) {
        ChipVoices::add({when, (uint8_t)chipVoice_, SoundChip::CHANGE, pitch, left, right, (uint32_t)frames});
        chipPitch_ = pitch;
        chipLeft_ = left;
        chipRight_ = right;
    }
    if (!finished && (left != 0 || right != 0 || fadeRemaining_ != 0)) return;
    ChipVoices::add({when + (uint32_t)frames, (uint8_t)chipVoice_, SoundChip::STOP, 0, 0, 0, 0});
    ChipVoices::giveBack(chipVoice_);
    chipVoice_ = -1;
}

void SoundPcmStream::read(ArrayView<int> buffer, int offset, int frames) {
    if (isOnChip) {
        readByChip(offset, frames);
        return;
    }
    if (volume == 0 && fadeRemaining_ == 0) {
        skip(frames);
        return;
    }
    if (!enterSound()) {
        leaveSound();
        return;
    }
    const int endFrame = offset + frames;
    int frame = offset;
    while (loopCount != 0) {
        // Between the last sample before the end of the loop and the one that is played next
        const bool backwards = sampleRate < 0;
        const bool isStart = backwards == sound->pingPongLoop;
        const int next = !sound->packed.isEmpty() ? isStart ? sound->startSample : sound->lastSample : sound->samples[isStart ? sound->start : sound->end - 1];
        frame = play(buffer, frame, endFrame, (backwards ? sound->start : sound->end) * WHOLE, next);
        if (!wrapAround()) return;
    }
    play(buffer, frame, endFrame, sampleRate < 0 ? 0 : sound->length() * WHOLE, 0);
    if (isOutOfBounds()) {
        samplePosition = sampleRate < 0 ? -1 : sound->length() * WHOLE;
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
    if (!sound->packed.isEmpty()) return playPacked(buffer, frame, endFrame, limit, sampleAtLimit);
    return playFrom(sound->samples.data(), buffer, frame, endFrame, limit, sampleAtLimit);
}

// The part that is played next is unpacked, and played from there.
int SoundPcmStream::playPacked(ArrayView<int> buffer, int frame, int endFrame, int limit, int sampleAtLimit) {
    const int MOST = 512;
    int16_t samples[MOST];
    const int rate = std::abs(sampleRate);
    for (;;) {
        const int stop = std::min(endFrame, frame + (rate == 0 ? endFrame - frame : std::max((MOST - 4) * WHOLE / rate, 1)));
        // One more on each side, to go between two
        const int64_t first = samplePosition, last = first + (int64_t)sampleRate * std::max(stop - frame - 1, 0);
        const int from = (int)std::max<int64_t>((std::min(first, last) >> 8) - 1, 0), to = (int)std::min<int64_t>((std::max(first, last) >> 8) + 2, sound->length());
        if (from < place_.block * PackedSamples::PER_BLOCK && from >= sound->startPlace.block * PackedSamples::PER_BLOCK) place_ = sound->startPlace;
        if (stop > frame) sound->packed.unpack(from, std::min(to, from + MOST), samples, place_);
        const int reached = playFrom(samples - from, buffer, frame, stop, limit, sampleAtLimit);
        if (reached < stop || stop >= endFrame) return reached;
        frame = stop;
    }
}

namespace {

// 256 times a sample of 8 bits, which is one of 16, and so many 256ths of the way to the next
inline int whole(int8_t sample) { return sample * 256; }
inline int whole(int16_t sample) { return sample; }
inline int between(int8_t from, int to, int part) { return from * 256 + (to - from) * part; }
inline int between(int16_t from, int to, int part) { return from + ((to - from) * part >> 8); }

#ifdef _EE
// The processor of a PlayStation 2 can do four frames at once: as mix() with between() does them, but for volumes that stay, and are
// numbers of 16 bits. out is at a multiple of 16; count, of frames, is one of 4. Each sample is from * (256 - part) + to * part.
void mixFours(const int16_t* samples, int* out, int count, int position, int rate, int left, int right) {
    alignas(16) const int32_t given[5][4] = {{position, position + rate, position + 2 * rate, position + 3 * rate}, {4 * rate, 4 * rate, 4 * rate, 4 * rate}, {left, right, left, right}, {256, 256, 256, 256}, {255, 255, 255, 255}};
    const int* const end = out + count * 2;
    __asm__ volatile(
        ".set push\n\t.set noreorder\n\t"
        "lq $2, 0(%[given])\n\tlq $3, 16(%[given])\n\tlq $24, 32(%[given])\n\tlq $25, 48(%[given])\n\tlq $15, 64(%[given])\n"
        "1:\n\t"
        "sra $8, %[position], 8\n\taddu %[position], %[position], %[rate]\n\t"
        "sra $9, %[position], 8\n\taddu %[position], %[position], %[rate]\n\t"
        "sll $8, $8, 1\n\tsll $9, $9, 1\n\t"
        "addu $8, $8, %[samples]\n\taddu $9, $9, %[samples]\n\t"
        "lwr $10, 0($8)\n\tlwl $10, 3($8)\n\t"  // a sample and the next one
        "sra $8, %[position], 8\n\taddu %[position], %[position], %[rate]\n\t"
        "lwr $11, 0($9)\n\tlwl $11, 3($9)\n\t"
        "sra $9, %[position], 8\n\taddu %[position], %[position], %[rate]\n\t"
        "sll $8, $8, 1\n\tsll $9, $9, 1\n\t"
        "addu $8, $8, %[samples]\n\taddu $9, $9, %[samples]\n\t"
        "lwr $12, 0($8)\n\tlwl $12, 3($8)\n\t"
        "lwr $13, 0($9)\n\tlwl $13, 3($9)\n\t"
        "pand $14, $2, $15\n\tpaddw $2, $2, $3\n\t"
        "pextlw $10, $11, $10\n\tpextlw $12, $13, $12\n\t"
        "psllw $8, $14, 16\n\tpsubw $14, $25, $14\n\t"
        "pcpyld $10, $12, $10\n\tpor $14, $14, $8\n\t"
        "lq $8, 0(%[out])\n\tlq $9, 16(%[out])\n\t"
        "phmadh $10, $10, $14\n\t"
        "addiu %[out], %[out], 32\n\t"
        "psraw $10, $10, 8\n\t"
        "pextlw $11, $10, $10\n\tpextuw $12, $10, $10\n\t"  // one for each side
        "phmadh $11, $11, $24\n\tphmadh $12, $12, $24\n\t"
        "psraw $11, $11, 6\n\tpsraw $12, $12, 6\n\t"
        "paddw $8, $8, $11\n\tpaddw $9, $9, $12\n\t"
        "sq $8, -32(%[out])\n\t"
        "bne %[out], %[end], 1b\n\tsq $9, -16(%[out])\n\t"
        ".set pop"
        : [position] "+r"(position), [out] "+r"(out)
        : [given] "r"(given), [rate] "r"(rate), [samples] "r"(samples), [end] "r"(end)
        : "$2", "$3", "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "$24", "$25", "hi", "lo", "memory");
}
#endif

} // namespace

template <typename Sample>
int SoundPcmStream::playFrom(const Sample* samples, ArrayView<int> buffer, int frame, int endFrame, int limit, int sampleAtLimit) {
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
        mix(buffer, frame, end, [=](int position) { return whole(samples[position >> 8]); });
    } else if (sampleRate >= 0) {
        end = frameAfter(limit - samplePosition - 257);
        const auto sampleAt = [=](int position) {
            const Sample* const sample = samples + (position >> 8);
            return between(sample[0], sample[1], position & 0xFF);
        };
#ifdef _EE
        if (std::is_same<Sample, int16_t>::value && AudioChannel::stereo && fadeRemaining_ <= 0 && end - frame >= 8 && ((leftVolume_ | rightVolume_) & ~0x7FFF) == 0) {
            const int before = (int)((16 - (reinterpret_cast<uintptr_t>(&buffer[frame * 2]) & 15)) & 15) / 8, fours = (end - frame - before) & ~3;
            mix(buffer, frame, frame + before, sampleAt);
            frame += before;
            mixFours(reinterpret_cast<const int16_t*>(samples), &buffer[frame * 2], fours, samplePosition, sampleRate, leftVolume_, rightVolume_);
            samplePosition += sampleRate * fours;
            frame += fours;
        }
#endif
        mix(buffer, frame, end, sampleAt);
        frame = end;
        end = frameAfter(limit - samplePosition - 1);
        mix(buffer, frame, end, [=](int position) {
            return between(samples[position >> 8], sampleAtLimit, position & 0xFF);
        });
    } else {
        end = frameAfter(limit - samplePosition + 256);
        mix(buffer, frame, end, [=](int position) {
            const Sample* const sample = samples + (position >> 8);
            return between(sample[-1], sample[0], position & 0xFF);
        });
        frame = end;
        end = frameAfter(limit - samplePosition);
        mix(buffer, frame, end, [=](int position) { return between((Sample)sampleAtLimit, samples[position >> 8], position & 0xFF); });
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
    const int rate = sampleRate;  // the compiler would read it each time, as the buffer could be its place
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
            position += rate;
        }
    } else {
        int volume = currentVolume_;
        int* out = &buffer[frame];
        for (int i = frame; i < endFrame; i++) {
            *out++ += (sampleAt(position) * volume) >> 6;
            volume += volumeStep;
            position += rate;
        }
    }
    currentVolume_ += volumeStep * (endFrame - frame);
    leftVolume_ += leftStep * (endFrame - frame);
    rightVolume_ += rightStep * (endFrame - frame);
    samplePosition = position;
}

} // namespace rt4
