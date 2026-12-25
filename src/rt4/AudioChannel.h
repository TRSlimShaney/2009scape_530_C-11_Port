#ifndef RT4_AUDIOCHANNEL_H
#define RT4_AUDIOCHANNEL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class AudioThread;
class PcmStream;
class SignLink;

class AudioChannel : public jvm::JObject {
public:
    static bool stereo;
    static int threadPriority;
    static Ref<AudioThread> thread;
    static int sampleRate;
    Ref<PcmStream> stream;
    JArray<int> samples;
    int bufferAdjustment{};
    int sampleRate2{};
    int bufferCapacity{};
    int maxActiveChannels = 32;
    int64_t time_{};
    JArray<Ref<PcmStream>> priorityBucketHeads;
    int consumedSamples = 0;
    int64_t calculateConsumptionAt = INT64_C(0);
    int priorityUpdateCountdown = 0;
    bool skipConsumptionCheck = true;
    JArray<Ref<PcmStream>> priorityBucketTails;
    int64_t closeUntil = INT64_C(0);
    int prevConsumedSamples = 0;
    int prevBufferSize = 0;

    AudioChannel();
    virtual ~AudioChannel();

    static void init(bool stereo);
    static Ref<AudioChannel> create(int bufferSize, Ref<SignLink> signLink, Ref<jext::java_awt_Component> component, int channelId);
    static void setInactive(Ref<PcmStream> stream);
    virtual void write();
    virtual void open(int capacity);
    virtual void close();
    void read(JArray<int> buf);
    void loop();  // synchronized
    void setStream(Ref<PcmStream> stream);  // synchronized
    void insertStreamByPriority(Ref<PcmStream> stream, int priority);
    virtual int getBufferSize();
    void forceClose();  // synchronized
    void pauseConsumptionCheck();
    virtual void flush();
    void skip();
    void quit();  // synchronized
    virtual void init(Ref<jext::java_awt_Component> component);
    jvm::Monitor monitor;       // synchronized methods
};

} // namespace rt4

#endif
