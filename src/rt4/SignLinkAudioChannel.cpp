// rt4/SignLinkAudioChannel.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SignLinkAudioChannel.h"

#include "rt4/AudioChannel.h"
#include "rt4/AudioSource.h"
#include "rt4/SignLink.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SignLinkAudioChannel --------------------------------------------------

jvm::Ref<AudioSource> SignLinkAudioChannel::audioSource;

// client!hl.<init> (Lsignlink!ll;I)V
SignLinkAudioChannel::SignLinkAudioChannel(jvm::Ref<SignLink> signLink, jint channel) {
    SignLinkAudioChannel::audioSource = signLink->getAudioSource();
    this->channel = channel;
}

SignLinkAudioChannel::~SignLinkAudioChannel() {
}

// client!hl.c ()I
jint SignLinkAudioChannel::getBufferSize() {
    return SignLinkAudioChannel::audioSource->getBufferSize(this->channel);
}

// client!hl.a ()V
void SignLinkAudioChannel::write() {
    SignLinkAudioChannel::audioSource->write(this->channel, this->samples);
}

// client!hl.a (Ljava/awt/Component;)V
void SignLinkAudioChannel::init(jvm::Ref<jext::java_awt_Component> component) {
    SignLinkAudioChannel::audioSource->init(AudioChannel::sampleRate, component, AudioChannel::stereo);
}

// client!hl.b ()V
void SignLinkAudioChannel::close() {
    SignLinkAudioChannel::audioSource->close(this->channel);
}

// client!hl.a (I)V
void SignLinkAudioChannel::open(jint bufferCapacity) {
    if (bufferCapacity > 32768) {
        throw jvm::IllegalArgumentException();
    }
    SignLinkAudioChannel::audioSource->open(this->channel, bufferCapacity);
}

// client!hl.d ()V
void SignLinkAudioChannel::flush() {
    SignLinkAudioChannel::audioSource->flush(this->channel);
}


} // namespace rt4
