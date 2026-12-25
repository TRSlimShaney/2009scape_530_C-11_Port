#include "audio/SignLinkAudioChannel.h"

#include "audio/AudioChannel.h"
#include "audio/AudioSource.h"
#include "net/SignLink.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<AudioSource> SignLinkAudioChannel::audioSource;

SignLinkAudioChannel::SignLinkAudioChannel(Ref<SignLink> signLink, int channel) {
    audioSource = signLink->getAudioSource();
    this->channel = channel;
}

SignLinkAudioChannel::~SignLinkAudioChannel() = default;

int SignLinkAudioChannel::getBufferSize() {
    return audioSource->getBufferSize(channel);
}

void SignLinkAudioChannel::write() {
    audioSource->write(channel, samples);
}

void SignLinkAudioChannel::init(Ref<jext::java_awt_Component> component) {
    audioSource->init(AudioChannel::sampleRate, component, AudioChannel::stereo);
}

void SignLinkAudioChannel::close() {
    audioSource->close(channel);
}

void SignLinkAudioChannel::open(int bufferCapacity) {
    if (bufferCapacity > 32768) {
        throw jvm::IllegalArgumentException();
    }
    audioSource->open(channel, bufferCapacity);
}

void SignLinkAudioChannel::flush() {
    audioSource->flush(channel);
}

} // namespace rt4
