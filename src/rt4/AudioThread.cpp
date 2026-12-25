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

AudioThread::AudioThread() {
    channels = jvm::JArray<jvm::Ref<AudioChannel> >(2);
}

AudioThread::~AudioThread() {
}

void AudioThread::run() {
    running = true;
    try {
        while (!stop) {
            for (int i = 0; i < 2; i++) {
                Ref<AudioChannel> channel = channels[i];
                if (channel != nullptr) {
                    channel->loop();
                }
            }
            ThreadUtils::sleep(INT64_C(10));
            GameShell::flush(signLink, Ref<jvm::JObject>());
        }
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        TracingException::report(nullptr, ex);
    } catch (...) {
        running = false;  // finally
        throw;
    }
    running = false;  // finally
}

} // namespace rt4
