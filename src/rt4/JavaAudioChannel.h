#ifndef RT4_JAVAAUDIOCHANNEL_H
#define RT4_JAVAAUDIOCHANNEL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/AudioChannel.h"

namespace rt4 {

class JavaAudioChannel : public AudioChannel {
public:
    int bufferSize{};
    intptr_t dataLine = 0;  // (a platform audio line; 0: none)
    jvm::JArray<int8_t> outputBuffer;
    bool isSoundMax = false;

    JavaAudioChannel();
    virtual ~JavaAudioChannel();

    using AudioChannel::init;
    virtual void flush() override;
    virtual void init(jvm::Ref<jext::java_awt_Component> parent) override;
    virtual void open(int size) override;
    virtual void close() override;
    virtual int getBufferSize() override;
    virtual void write() override;
};

} // namespace rt4

#endif
