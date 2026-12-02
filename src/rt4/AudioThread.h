// rt4/AudioThread.java -> C++11. Hand-ported.
#ifndef RT4_AUDIOTHREAD_H
#define RT4_AUDIOTHREAD_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class AudioChannel;
class SignLink;

// client!cj
class AudioThread : public jext::java_lang_Runnable {  // Java class
public:
    jvm::Ref<SignLink> signLink;  // client!cj.m Lsignlink!ll;
    jvm::JArray<jvm::Ref<AudioChannel> > channels;  // client!cj.p [Lclient!vh;
    std::atomic<jboolean> stop{false};  // client!cj.g Z
    std::atomic<jboolean> running{false};  // client!cj.t Z

    AudioThread();
    virtual ~AudioThread();

    void run();  // client!cj.run ()V
};

} // namespace rt4

#endif
