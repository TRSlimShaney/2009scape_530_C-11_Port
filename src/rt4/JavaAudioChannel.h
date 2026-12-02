// rt4/JavaAudioChannel.java -> C++11. Hand-ported.
#ifndef RT4_JAVAAUDIOCHANNEL_H
#define RT4_JAVAAUDIOCHANNEL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/AudioChannel.h"

namespace rt4 {

// client!qa
class JavaAudioChannel : public AudioChannel {  // Java class
public:
    jint bufferSize{};  // client!qa.L I
    intptr_t dataLine = 0;  // client!qa.M Ljavax/sound/sampled/SourceDataLine; (a platform audio line; 0: none)
    jvm::JArray<jbyte> outputBuffer;  // client!qa.P [B
    jboolean isSoundMax = false;  // client!qa.N Z

    JavaAudioChannel();
    virtual ~JavaAudioChannel();

    using AudioChannel::init;
    virtual void flush() override;  // client!qa.d ()V
    virtual void init(jvm::Ref<jext::java_awt_Component> parent) override;  // client!qa.a (Ljava/awt/Component;)V
    virtual void open(jint size) override;  // client!qa.a (I)V
    virtual void close() override;  // client!qa.b ()V
    virtual jint getBufferSize() override;  // client!qa.c ()I
    virtual void write() override;  // client!qa.a ()V
};

} // namespace rt4

#endif
