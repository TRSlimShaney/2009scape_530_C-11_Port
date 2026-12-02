// rt4/JavaAudioChannel.java -> C++11. Hand-ported.
// javax.sound.sampled.SourceDataLine is a platform audio line (SDL queued audio).
#include "rt4/JavaAudioChannel.h"

#include "platform/Platform.h"
#include "rt4/AudioChannel.h"
#include "rt4/IntUtils.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

JavaAudioChannel::JavaAudioChannel() {
}

JavaAudioChannel::~JavaAudioChannel() {
    if (this->dataLine != 0) platform::audioClose(this->dataLine);
}

// client!qa.d ()V
void JavaAudioChannel::flush() {
    if (this->dataLine != 0) {
        platform::audioClose(this->dataLine);
        this->dataLine = 0;
    }
}

// client!qa.a (Ljava/awt/Component;)V
void JavaAudioChannel::init(jvm::Ref<jext::java_awt_Component> parent) {
    // Java scans the mixers for a "SoundMAX" device (a driver workaround in close()); none here.
    // audioFormat: AudioChannel.sampleRate Hz, 16-bit signed little-endian, mono or stereo
    this->outputBuffer = JArray<jbyte>(0x100 << (AudioChannel::stereo ? 2 : 1));
}

// client!qa.a (I)V
void JavaAudioChannel::open(jint size) {
    this->dataLine = platform::audioOpen(AudioChannel::sampleRate, AudioChannel::stereo ? 2 : 1, size);
    if (this->dataLine == 0) {
        // Java: LineUnavailableException; it retries once with the size rounded up to a power of 2
        if (IntUtils::bitCountFast(size) == 1) {
            throw jvm::Exception("LineUnavailableException");
        }
        this->open(IntUtils::clp2(size));
        return;
    }
    this->bufferSize = size;
}

// client!qa.b ()V
void JavaAudioChannel::close() {
    platform::audioFlush(this->dataLine);
    // isSoundMax is never set: Java returns here as well
}

// client!qa.c ()I
jint JavaAudioChannel::getBufferSize() {
    // bufferSize - dataLine.available() frames = the frames still queued
    return platform::audioQueuedBytes(this->dataLine) >> (AudioChannel::stereo ? 2 : 1);
}

// client!qa.a ()V
void JavaAudioChannel::write() {
    jint sampleCount = 256;
    if (AudioChannel::stereo) {
        sampleCount = 512;
    }
    for (jint i = 0; i < sampleCount; i++) {
        jint sample = this->samples[i];
        if ((sample + 8388608 & (jint)0xFF000000) != 0) {
            sample = sample >> 31 ^ 0x7FFFFF;
        }
        this->outputBuffer[i * 2] = (jbyte)(sample >> 8);
        this->outputBuffer[i * 2 + 1] = (jbyte)(sample >> 16);
    }
    platform::audioWrite(this->dataLine, this->outputBuffer.data(), sampleCount << 1);
}

} // namespace rt4
