#include "rt4/SignLinkAudioChannel.h"

#include "rt4/AudioChannel.h"
#include "rt4/AudioSource.h"
#include "rt4/SignLink.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<AudioSource> SignLinkAudioChannel::audioSource;

SignLinkAudioChannel::SignLinkAudioChannel(jvm::Ref<SignLink> signLink, int channel) {
    audioSource = signLink->getAudioSource();
    this->channel = channel;
}

SignLinkAudioChannel::~SignLinkAudioChannel() {
}

int SignLinkAudioChannel::getBufferSize() {
    return audioSource->getBufferSize(channel);
}

void SignLinkAudioChannel::write() {
    audioSource->write(channel, samples);
}

void SignLinkAudioChannel::init(jvm::Ref<jext::java_awt_Component> component) {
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
