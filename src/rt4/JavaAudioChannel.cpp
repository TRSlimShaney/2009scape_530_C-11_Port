// rt4/JavaAudioChannel.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/JavaAudioChannel.h"

#include "rt4/AudioChannel.h"
#include "rt4/IntUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- JavaAudioChannel ------------------------------------------------------

JavaAudioChannel::JavaAudioChannel() {
}

JavaAudioChannel::~JavaAudioChannel() {
}

// client!qa.d ()V
void JavaAudioChannel::flush() {
    RT4_NOT_PORTED("JavaAudioChannel.flush()");
    /* Java:
    {
        if (this.dataLine != null) {
            this.dataLine.close();
            this.dataLine = null;
        }
    }
    */
}

// client!qa.a (Ljava/awt/Component;)V
void JavaAudioChannel::init(jvm::Ref<jext::java_awt_Component> parent) {
    RT4_NOT_PORTED("JavaAudioChannel.init(Component)");
    /* Java:
    {
        Info[] mixerInfos = AudioSystem.getMixerInfo();
        if (mixerInfos != null) {
            for (int i = 0; i < mixerInfos.length; i++) {
                Info info = mixerInfos[i];
                if (info != null) {
                    String name = info.getName();
                    if (name != null && name.toLowerCase().indexOf("soundmax") >= 0) {
                        this.isSoundMax = true;
                    }
                }
            }
        }
        this.audioFormat = new AudioFormat((float) AudioChannel.sampleRate, 16, AudioChannel.stereo ? 2 : 1, true, false);
        this.outputBuffer = new byte[0x100 << (AudioChannel.stereo ? 2 : 1)];
    }
    */
}

// client!qa.a (I)V
void JavaAudioChannel::open(jint size) {
    RT4_NOT_PORTED("JavaAudioChannel.open(int)");
    /* Java:
    {
        try {
            javax.sound.sampled.DataLine.Info lineInfo = new javax.sound.sampled.DataLine.Info(SourceDataLine.class, this.audioFormat, size << (AudioChannel.stereo ? 2 : 1));
            this.dataLine = (SourceDataLine) AudioSystem.getLine(lineInfo);
            this.dataLine.open();
            this.dataLine.start();
            this.bufferSize = size;
        } catch (LineUnavailableException ex) {
            if (IntUtils.bitCountFast(size) == 1) {
                this.dataLine = null;
                throw ex;
            } else {
                this.open(IntUtils.clp2(size));
            }
        }
    }
    */
}

// client!qa.b ()V
void JavaAudioChannel::close() {
    RT4_NOT_PORTED("JavaAudioChannel.close()");
    /* Java:
    {
        this.dataLine.flush();
        if (!this.isSoundMax) {
            return;
        }
        this.dataLine.close();
        this.dataLine = null;
        javax.sound.sampled.DataLine.Info lineInfo = new javax.sound.sampled.DataLine.Info(SourceDataLine.class, this.audioFormat, this.bufferSize << (AudioChannel.stereo ? 2 : 1));
        this.dataLine = (SourceDataLine) AudioSystem.getLine(lineInfo);
        this.dataLine.open();
        this.dataLine.start();
    }
    */
}

// client!qa.c ()I
jint JavaAudioChannel::getBufferSize() {
    RT4_NOT_PORTED("JavaAudioChannel.getBufferSize()");
    /* Java:
    {
        return this.bufferSize - (this.dataLine.available() >> (AudioChannel.stereo ? 2 : 1));
    }
    */
}

// client!qa.a ()V
void JavaAudioChannel::write() {
    RT4_NOT_PORTED("JavaAudioChannel.write()");
    /* Java:
    {
        short sampleCount = 256;
        if (AudioChannel.stereo) {
            sampleCount = 512;
        }
        for (int i = 0; i < sampleCount; i++) {
            int sample = this.samples[i];
            if ((sample + 8388608 & 0xFF000000) != 0) {
                sample = sample >> 31 ^ 0x7FFFFF;
            }
            this.outputBuffer[i * 2] = (byte) (sample >> 8);
            this.outputBuffer[i * 2 + 1] = (byte) (sample >> 16);
        }
        this.dataLine.write(this.outputBuffer, 0, sampleCount << 1);
    }
    */
}


} // namespace rt4
