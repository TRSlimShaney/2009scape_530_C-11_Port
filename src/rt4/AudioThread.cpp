// rt4/AudioThread.java -> C++11. Hand-ported.
#include "rt4/AudioThread.h"

#include "rt4/AudioChannel.h"
#include "rt4/GameShell.h"
#include "rt4/SignLink.h"
#include "rt4/ThreadUtils.h"
#include "rt4/TracingException.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- AudioThread -----------------------------------------------------------

AudioThread::AudioThread() {
    this->channels = jvm::JArray<jvm::Ref<AudioChannel> >(2);  // field initializer
}

AudioThread::~AudioThread() {
}

// client!cj.run ()V
void AudioThread::run() {
    this->running = true;
    try {
        while (!this->stop) {
            for (jint i = 0; i < 2; i++) {
                Ref<AudioChannel> channel = this->channels[i];
                if (channel != nullptr) {
                    channel->loop();
                }
            }
            ThreadUtils::sleep(INT64_C(10));
            GameShell::flush(this->signLink, Ref<jvm::JObject>());
        }
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        TracingException::report(nullptr, ex);
    } catch (...) {
        this->running = false;  // finally
        throw;
    }
    this->running = false;  // finally
}


} // namespace rt4
