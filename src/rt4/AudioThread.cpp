// rt4/AudioThread.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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
    RT4_NOT_PORTED("AudioThread.run()");
    /* Java:
    {
        this.running = true;
        try {
            while (!this.stop) {
                for (int i = 0; i < 2; i++) {
                    AudioChannel channel = this.channels[i];
                    if (channel != null) {
                        channel.loop();
                    }
                }
                ThreadUtils.sleep(10L);
                GameShell.flush(this.signLink, null);
            }
        } catch (Exception ex) {
            ex.printStackTrace();
            TracingException.report(null, ex);
        } finally {
            this.running = false;
        }
    }
    */
}


} // namespace rt4
