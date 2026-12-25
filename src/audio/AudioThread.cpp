#include "audio/AudioThread.h"

#include "audio/AudioChannel.h"
#include "client/GameShell.h"
#include "core/ThreadUtils.h"
#include "core/TracingException.h"
#include "net/SignLink.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

AudioThread::AudioThread() {
    channels = JArray<Ref<AudioChannel>>(2);
}

AudioThread::~AudioThread() = default;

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
