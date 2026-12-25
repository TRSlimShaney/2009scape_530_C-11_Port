#ifndef RT4_AUDIOSOURCE_H
#define RT4_AUDIOSOURCE_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class AudioSource : public virtual jvm::JObject {
public:
    virtual ~AudioSource();

    virtual void close(int channel) = 0;
    virtual int getBufferSize(int channel) = 0;
    virtual void open(int channel, int bufferCapacity) = 0;
    virtual void flush(int channel) = 0;
    virtual void init(int sampleRate, Ref<jext::java_awt_Component> component, bool stereo) = 0;
    virtual void write(int channel, JArray<int> samples) = 0;
};

} // namespace rt4

#endif
