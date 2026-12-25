#ifndef RT4_SIGNLINKAUDIOCHANNEL_H
#define RT4_SIGNLINKAUDIOCHANNEL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/AudioChannel.h"

namespace rt4 {

class AudioSource;
class SignLink;

class SignLinkAudioChannel : public AudioChannel {
public:
    static jvm::Ref<AudioSource> audioSource;
    int channel{};

    SignLinkAudioChannel(jvm::Ref<SignLink> signLink, int channel);
    virtual ~SignLinkAudioChannel();

    using AudioChannel::init;
    virtual int getBufferSize() override;
    virtual void write() override;
    virtual void init(jvm::Ref<jext::java_awt_Component> component) override;
    virtual void close() override;
    virtual void open(int bufferCapacity) override;
    virtual void flush() override;
};

} // namespace rt4

#endif
