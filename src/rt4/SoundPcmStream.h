#ifndef RT4_SOUNDPCMSTREAM_H
#define RT4_SOUNDPCMSTREAM_H

#include "jvm/jvm.h"
#include "rt4/PcmStream.h"

namespace rt4 {

class PcmSound;

class SoundPcmStream : public PcmStream {
public:
    int volumeDelta{};
    int leftVolumeDelta{};
    int currentVolume{};
    int loopCount{};
    int fadeRemaining{};
    int rightVolume{};
    int rightVolumeDelta{};
    int leftVolume{};
    int start{};
    int end{};
    bool pingPongLoop{};
    int sampleRate{};
    int volume{};
    int pan{};
    int samplePosition{};

    SoundPcmStream(Ref<PcmSound> sound, int sampleRate, int volume);
    SoundPcmStream(Ref<PcmSound> sound, int sampleRate, int volume, int pan);
    virtual ~SoundPcmStream();

    static Ref<SoundPcmStream> create(Ref<PcmSound> sound, int volume);
    static int mixForwardStereo(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream);
    static int mixForwardStereoResampledFading(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int leftVolDelta, int rightVolDelta, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream, int rate, int lastSample);
    static int mixForwardMonoResampledFading(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int vol, int volDelta, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream, int rate, int lastSample);
    static int mixBackwardMonoResampled(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int vol, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream, int rate, int lastSample);
    static int mixForwardMono(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int vol, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream);
    static int mixForwardStereoFading(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int leftVolDelta, int rightVolDelta, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream);
    static int mixBackwardMonoFading(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int vol, int volDelta, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream);
    static int mixForwardMonoFading(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int vol, int volDelta, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream);
    static Ref<SoundPcmStream> create(Ref<PcmSound> sound, int sampleRate, int volume, int pan);
    static int mixForwardStereoResampled(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream, int rate, int lastSample);
    static int mixForwardMonoResampled(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int vol, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream, int rate, int lastSample);
    static int calculateRightVolume(int volume, int pan);
    static int calculateLeftVolume(int volume, int pan);
    static int mixBackwardStereoResampled(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream, int rate, int lastSample);
    static int mixBackwardMono(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int vol, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream);
    static int mixBackwardMonoResampledFading(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int vol, int volDelta, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream, int rate, int lastSample);
    static int mixBackwardStereo(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream);
    static int mixBackwardStereoResampledFading(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int leftVolDelta, int rightVolDelta, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream, int rate, int lastSample);
    static int mixBackwardStereoFading(JArray<int8_t> samples, JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int leftVolDelta, int rightVolDelta, int maxOutPos, int sampleEnd, Ref<SoundPcmStream> stream);
    virtual void read(JArray<int> buffer, int offset, int length) override;  // ([III)V; synchronized
    bool applyVolumeTransition();
    void fadeOutAndRelease(int duration);  // synchronized
    int readForward(JArray<int> output, int outPos, int sampleEnd, int maxOutPos, int boundarySample);
    void setVolume(int volume);  // synchronized
    virtual int getEffectiveVolume() override;
    virtual int getActiveChannelCount() override;
    int getVolume();  // synchronized
    virtual void skip(int length) override;  // synchronized
    void setLoops(int loops);  // synchronized
    void resetVolume();  // synchronized
    void fadeToVolume(int volume, int pan);  // (II)V; synchronized
    virtual Ref<PcmStream> firstSubStream() override;
    void setSamplePosition(int position);  // synchronized
    int readBackward(JArray<int> output, int outPos, int sampleEnd, int maxOutPos, int boundarySample);
    int getAbsoluteRate();  // synchronized
    void cancelTransition();
    void setVolumeAndPan(int volume, int pan);  // (II)V; synchronized
    void reverseDirection();  // synchronized
    void setRate(int rate);  // synchronized
    bool isOutOfBounds();
    bool isTransitioning();
    void recalculateChannelVolumes();
    void fadeToVolumeAndPan(int duration, int targetVolume, int targetPan);  // (III)V; synchronized
    int getPan();  // synchronized
    virtual Ref<PcmStream> nextSubStream() override;
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
