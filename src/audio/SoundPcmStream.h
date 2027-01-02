#ifndef RT4_SOUNDPCMSTREAM_H
#define RT4_SOUNDPCMSTREAM_H

#include <cstdint>

#include "audio/PackedSamples.h"
#include "audio/PcmStream.h"
#include "core/UniqueArray.h"

namespace rt4 {

// Plays one sampled sound at any speed, forwards or backwards, in a loop or not. Changes of volume
// can be spread over a number of frames, so that they don't click.
class SoundPcmStream : public PcmStream {
public:
    static const int WHOLE = 256;  // one sample, in positions and rates

    int loopCount = 0;       // how often the loop is still to be played again; negative: for ever
    int sampleRate;          // how far each frame moves the position; negative: backwards
    int volume;              // 64 times 0 to 255
    int pan;                 // 0 (left) to 16384 (right); negative: the same on both sides, in opposite phase
    int samplePosition = 0;  // in 256ths of a sample

    SoundPcmStream(const Ref<PcmSound>& sound, int sampleRate, int volume, int pan);

    ~SoundPcmStream();

    // Both return null for a sound without samples.
    static Ref<SoundPcmStream> create(const Ref<PcmSound>& sound, int sampleRate, int volume, int pan);
    static Ref<SoundPcmStream> create(const Ref<PcmSound>& sound, int volume);  // as recorded, at a volume of 0 to 255

    int getActiveChannelCount() override { return volume == 0 && fadeRemaining_ == 0 ? 0 : 1; }
    int getEffectiveVolume() override;
    void read(ArrayView<int> buffer, int offset, int frames) override;
    void skip(int frames) override;

    void setLoops(int loops) { loopCount = loops; }
    void setRate(int rate) { sampleRate = sampleRate < 0 ? -rate : rate; }
    int getAbsoluteRate() const { return sampleRate < 0 ? -sampleRate : sampleRate; }
    void reverseDirection() { sampleRate = -getAbsoluteRate(); }  // from here on it plays backwards
    void setSamplePosition(int position);
    bool isOutOfBounds() const { return samplePosition < 0 || samplePosition >= sound->length() * WHOLE; }

    int getVolume() const { return volume == RELEASED ? 0 : volume; }
    int getPan() const { return pan < 0 ? -1 : pan; }
    void setVolume(int volume);  // 0 to 255; called by the game
    void setVolumeAndPan(int volume, int pan);
    void fadeToVolume(int frames, int volume) { fadeToVolumeAndPan(frames, volume, getPan()); }
    void fadeToVolumeAndPan(int frames, int volume, int pan);
    void fadeOutAndRelease(int frames);  // the stream is finished once it is silent
    void loseVoice() { chipVoice_ = -1; }  // another one needs it more (ChipVoices)
    bool isTransitioning() const { return fadeRemaining_ != 0; }

private:
    static const int RELEASED = INT32_MIN;  // as volume: finished at the end of the fade

    static int leftVolumeOf(int volume, int pan);
    static int rightVolumeOf(int volume, int pan);
    // If a chip plays it: its voice, or -1, and what that was told last
    void readByChip(int offset, int frames);
    int chipVoice_ = -1;
    uint16_t chipPitch_ = 0, chipLeft_ = 0, chipRight_ = 0;

    void jumpToVolume();
    void cancelFade();
    bool finishFade();

    bool enterSound();
    void leaveSound();
    bool wrapAround();
    int play(ArrayView<int> buffer, int frame, int endFrame, int limit, int sampleAtLimit);
    int playFrames(ArrayView<int> buffer, int frame, int endFrame, int limit, int sampleAtLimit);
    template <typename Sample>
    int playFrom(const Sample* samples, ArrayView<int> buffer, int frame, int endFrame, int limit, int sampleAtLimit);
    int playPacked(ArrayView<int> buffer, int frame, int endFrame, int limit, int sampleAtLimit);
    PackedSamples::Place place_;  // in the sound, if that is packed
    template <typename SampleAt>
    void mix(ArrayView<int> buffer, int frame, int endFrame, const SampleAt& sampleAt);

    // The volumes at this moment (all three are kept up in mono and in stereo), and how much they
    // change with each frame while fading.
    int currentVolume_ = 0, leftVolume_ = 0, rightVolume_ = 0;
    int volumeStep_ = 0, leftVolumeStep_ = 0, rightVolumeStep_ = 0;
    int fadeRemaining_ = 0;  // frames
};

} // namespace rt4

#endif
