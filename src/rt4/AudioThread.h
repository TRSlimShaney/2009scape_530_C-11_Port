#ifndef RT4_AUDIOTHREAD_H
#define RT4_AUDIOTHREAD_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class AudioChannel;
class SignLink;

class AudioThread : public jext::java_lang_Runnable {
public:
    jvm::Ref<SignLink> signLink;
    jvm::JArray<jvm::Ref<AudioChannel> > channels;
    std::atomic<bool> stop{false};
    std::atomic<bool> running{false};

    AudioThread();
    virtual ~AudioThread();

    void run();
};

} // namespace rt4

#endif
