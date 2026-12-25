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
    if (dataLine != 0) platform::audioClose(dataLine);
}

void JavaAudioChannel::flush() {
    if (dataLine != 0) {
        platform::audioClose(dataLine);
        dataLine = 0;
    }
}

void JavaAudioChannel::init(jvm::Ref<jext::java_awt_Component> parent) {
    // Java scans the mixers for a "SoundMAX" device (a driver workaround in close()); none here.
    // audioFormat: AudioChannel.sampleRate Hz, 16-bit signed little-endian, mono or stereo
    outputBuffer = JArray<int8_t>(0x100 << (AudioChannel::stereo ? 2 : 1));
}

void JavaAudioChannel::open(int size) {
    dataLine = platform::audioOpen(AudioChannel::sampleRate, AudioChannel::stereo ? 2 : 1, size);
    if (dataLine == 0) {
        // Java: LineUnavailableException; it retries once with the size rounded up to a power of 2
        if (IntUtils::bitCountFast(size) == 1) {
            throw jvm::Exception("LineUnavailableException");
        }
        open(IntUtils::clp2(size));
        return;
    }
    bufferSize = size;
}

void JavaAudioChannel::close() {
    platform::audioFlush(dataLine);
    // isSoundMax is never set: Java returns here as well
}

int JavaAudioChannel::getBufferSize() {
    // bufferSize - dataLine.available() frames = the frames still queued
    return platform::audioQueuedBytes(dataLine) >> (AudioChannel::stereo ? 2 : 1);
}

void JavaAudioChannel::write() {
    int sampleCount = 256;
    if (AudioChannel::stereo) {
        sampleCount = 512;
    }
    for (int i = 0; i < sampleCount; i++) {
        int sample = samples[i];
        if ((sample + 8388608 & (int)0xFF000000) != 0) {
            sample = sample >> 31 ^ 0x7FFFFF;
        }
        outputBuffer[i * 2] = (int8_t)(sample >> 8);
        outputBuffer[i * 2 + 1] = (int8_t)(sample >> 16);
    }
    platform::audioWrite(dataLine, outputBuffer.data(), sampleCount << 1);
}

} // namespace rt4
