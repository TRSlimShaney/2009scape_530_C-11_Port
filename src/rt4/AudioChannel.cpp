// rt4/AudioChannel.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/AudioChannel.h"

#include <algorithm>

#include "rt4/ArrayUtils.h"
#include "rt4/AudioThread.h"
#include "rt4/GlobalConfig.h"
#include "rt4/JavaAudioChannel.h"
#include "rt4/MonotonicClock.h"
#include "rt4/PcmStream.h"
#include "rt4/PrivilegedRequest.h"
#include "rt4/SignLink.h"
#include "rt4/SignLinkAudioChannel.h"
#include "rt4/Sound.h"
#include "rt4/ThreadUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- AudioChannel ----------------------------------------------------------

jboolean AudioChannel::stereo;
jint AudioChannel::threadPriority;
jvm::Ref<AudioThread> AudioChannel::thread;
jint AudioChannel::sampleRate;

AudioChannel::AudioChannel() {
    this->time_ = MonotonicClock::currentTimeMillis();  // field initializer
    this->priorityBucketHeads = jvm::JArray<jvm::Ref<PcmStream> >(8);  // field initializer
    this->priorityBucketTails = jvm::JArray<jvm::Ref<PcmStream> >(8);  // field initializer
}

AudioChannel::~AudioChannel() {
}

// client!dc.a (IIIZ)V
void AudioChannel::init(jboolean stereo) {
    AudioChannel::threadPriority = 2;
    AudioChannel::stereo = stereo;
    AudioChannel::sampleRate = GlobalConfig::AUDIO_SAMPLE_RATE;
}

// client!id.a (ILsignlink!ll;Ljava/awt/Component;II)Lclient!vh;
jvm::Ref<AudioChannel> AudioChannel::create(jint bufferSize, jvm::Ref<SignLink> signLink, jvm::Ref<jext::java_awt_Component> component, jint channelId) {
    if (AudioChannel::sampleRate == 0) {
        throw jvm::IllegalStateException();
    }
    try {
        jvm::Ref<AudioChannel> audioChannel = jvm::jnew<JavaAudioChannel>();
        audioChannel->sampleRate2 = bufferSize;
        audioChannel->samples = jvm::JArray<jint>((AudioChannel::stereo ? 2 : 1) * 256);
        audioChannel->init(component);
        audioChannel->bufferCapacity = (bufferSize & -1024) + 1024;
        if (audioChannel->bufferCapacity > 16384) {
            audioChannel->bufferCapacity = 16384;
        }
        audioChannel->open(audioChannel->bufferCapacity);
        if (AudioChannel::threadPriority > 0 && AudioChannel::thread == nullptr) {
            AudioChannel::thread = jvm::jnew<AudioThread>();
            AudioChannel::thread->signLink = signLink;
            signLink->startThread(AudioChannel::threadPriority, AudioChannel::thread);
        }
        if (AudioChannel::thread != nullptr) {
            if (AudioChannel::thread->channels[channelId] != nullptr) {
                throw jvm::IllegalArgumentException();
            }
            AudioChannel::thread->channels[channelId] = audioChannel;
        }
        return audioChannel;
    } catch (const jvm::Throwable& ex1) {
        jvm::printStackTrace(ex1);
        try {
            jvm::Ref<SignLinkAudioChannel> fallbackChannel = jvm::jnew<SignLinkAudioChannel>(signLink, channelId);
            fallbackChannel->samples = jvm::JArray<jint>((AudioChannel::stereo ? 2 : 1) * 256);
            fallbackChannel->sampleRate2 = bufferSize;
            fallbackChannel->init(component);
            fallbackChannel->bufferCapacity = 16384;
            fallbackChannel->open(fallbackChannel->bufferCapacity);
            if (AudioChannel::threadPriority > 0 && AudioChannel::thread == nullptr) {
                AudioChannel::thread = jvm::jnew<AudioThread>();
                AudioChannel::thread->signLink = signLink;
                signLink->startThread(AudioChannel::threadPriority, AudioChannel::thread);
            }
            if (AudioChannel::thread != nullptr) {
                if (AudioChannel::thread->channels[channelId] != nullptr) {
                    throw jvm::IllegalArgumentException();
                }
                AudioChannel::thread->channels[channelId] = fallbackChannel;
            }
            return fallbackChannel;
        } catch (const jvm::Throwable& ex2) {
            jvm::printStackTrace(ex2);
            return jvm::jnew<AudioChannel>();
        }
    }
}

// client!nd.a (ZLclient!qb;)V
void AudioChannel::setInactive(jvm::Ref<PcmStream> stream) {
    if (stream->sound != nullptr) {
        stream->sound->position = 0;
    }
    stream->active = false;
    for (jvm::Ref<PcmStream> subStream = stream->firstSubStream(); subStream != nullptr; subStream = stream->nextSubStream()) {
        AudioChannel::setInactive(subStream);
    }
}

// client!vh.a ()V
void AudioChannel::write() {
}

// client!vh.a (I)V
void AudioChannel::open(jint capacity) {
}

// client!vh.b ()V
void AudioChannel::close() {
}

// client!vh.a ([II)V
void AudioChannel::read(jvm::JArray<jint> buf) {
    jshort bufSize = (jshort)256;
    if (AudioChannel::stereo) {
        bufSize = (jshort)512;
    }
    ArrayUtils::clear(buf, 0, (jint)bufSize);
    this->priorityUpdateCountdown -= 256;
    if (this->stream != nullptr && this->priorityUpdateCountdown <= 0) {
        this->priorityUpdateCountdown += AudioChannel::sampleRate >> 4;
        AudioChannel::setInactive(this->stream);
        this->insertStreamByPriority(this->stream, this->stream->getEffectiveVolume());
        jint activeCount = 0;
        jint bucketMask = 255;
        jint priority = 7;
        while (bucketMask != 0) {
            jint bucketIdx = 0;
            jint positionThreshold = 0;
            if (priority < 0) {
                bucketIdx = priority & 0x3;
                positionThreshold = -(priority >> 2);
            } else {
                bucketIdx = priority;
                positionThreshold = 0;
            }
            for (jint mask = (jvm::iushr(bucketMask, bucketIdx)) & 0x11111111; mask != 0; mask = jvm::iushr(mask, 0x4)) {
                if ((mask & 0x1) != 0) {
                    bucketMask &= ~(jvm::ishl(0x1, bucketIdx));
                    jvm::Ref<PcmStream> prev = nullptr;
                    jvm::Ref<PcmStream> current = this->priorityBucketHeads[bucketIdx];
                    while (true) {
                        while (true) {
                            if (current == nullptr) {
                                goto processStream_break2;
                            }
                            jvm::Ref<Sound> sound = current->sound;
                            if ((sound == nullptr) || (sound->position <= positionThreshold)) {
                                current->active = true;
                                jint channelCount = current->getActiveChannelCount();
                                activeCount += channelCount;
                                if (sound != nullptr) {
                                    sound->position += channelCount;
                                }
                                if (activeCount >= this->maxActiveChannels) {
                                    goto fillChannels_break1;
                                }
                                jvm::Ref<PcmStream> subStream = current->firstSubStream();
                                if (subStream != nullptr) {
                                    jint parentPriority = current->effectivePriority;
                                    while (subStream != nullptr) {
                                        this->insertStreamByPriority(subStream, (parentPriority * subStream->getEffectiveVolume()) >> 8);
                                        subStream = current->nextSubStream();
                                    }
                                }
                                jvm::Ref<PcmStream> next = current->nextPriorityStream;
                                current->nextPriorityStream = nullptr;
                                if (prev == nullptr) {
                                    this->priorityBucketHeads[bucketIdx] = next;
                                } else {
                                    prev->nextPriorityStream = next;
                                }
                                if (next == nullptr) {
                                    this->priorityBucketTails[bucketIdx] = prev;
                                }
                                current = next;
                            } else {
                                bucketMask |= jvm::ishl(0x1, bucketIdx);
                                prev = current;
                                current = current->nextPriorityStream;
                            }
                        }
                    }
                    processStream_break2:;
                }
                bucketIdx += 4;
                positionThreshold++;
            }
            priority--;
        }
        fillChannels_break1:;
        for (priority = 0; priority < 8; priority++) {
            jvm::Ref<PcmStream> head = this->priorityBucketHeads[priority];
            this->priorityBucketHeads[priority] = this->priorityBucketTails[priority] = nullptr;
            while (head != nullptr) {
                jvm::Ref<PcmStream> next = head->nextPriorityStream;
                head->nextPriorityStream = nullptr;
                head = next;
            }
        }
    }
    if (this->priorityUpdateCountdown < 0) {
        this->priorityUpdateCountdown = 0;
    }
    if (this->stream != nullptr) {
        this->stream->read(buf, 0, 256);
    }
    this->time_ = MonotonicClock::currentTimeMillis();
}

// client!vh.a (B)V
void AudioChannel::loop() {
    JSYNCHRONIZED(monitor);
    if (this->samples == nullptr) {
        return;
    }
    jlong now = MonotonicClock::currentTimeMillis();
    try {
        if (this->closeUntil != INT64_C(0)) {
            if (now < this->closeUntil) {
                return;
            }
            this->open(this->bufferCapacity);
            this->skipConsumptionCheck = true;
            this->closeUntil = INT64_C(0);
        }
        jint bufferSize = this->getBufferSize();
        if (this->consumedSamples < this->prevBufferSize - bufferSize) {
            this->consumedSamples = this->prevBufferSize - bufferSize;
        }
        jint targetBufferSize = this->sampleRate2 + this->bufferAdjustment;
        if (targetBufferSize + 256 > 16384) {
            targetBufferSize = 16128;
        }
        if (this->bufferCapacity < targetBufferSize + 256) {
            this->bufferCapacity += 1024;
            if (this->bufferCapacity > 16384) {
                this->bufferCapacity = 16384;
            }
            this->flush();
            bufferSize = 0;
            this->open(this->bufferCapacity);
            if (this->bufferCapacity < targetBufferSize + 256) {
                targetBufferSize = this->bufferCapacity - 256;
                this->bufferAdjustment = targetBufferSize - this->sampleRate2;
            }
            this->skipConsumptionCheck = true;
        }
        while (targetBufferSize > bufferSize) {
            bufferSize += 256;
            this->read(this->samples);
            this->write();
        }
        if (now > this->calculateConsumptionAt) {
            if (this->skipConsumptionCheck) {
                this->skipConsumptionCheck = false;
            } else if (this->consumedSamples == 0 && this->prevConsumedSamples == 0) {
                this->flush();
                this->closeUntil = now + INT64_C(2000);
                return;
            } else {
                this->bufferAdjustment = std::min<jint>(this->prevConsumedSamples, this->consumedSamples);
                this->prevConsumedSamples = this->consumedSamples;
            }
            this->calculateConsumptionAt = now + INT64_C(2000);
            this->consumedSamples = 0;
        }
        this->prevBufferSize = bufferSize;
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        this->flush();
        this->closeUntil = now + INT64_C(2000);
    }
    try {
        if (now > this->time_ + INT64_C(500000)) {
            now = this->time_;
        }
        while (now > this->time_ + INT64_C(5000)) {
            this->skip();
            this->time_ += jvm::idiv(256000, AudioChannel::sampleRate);
        }
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        this->time_ = now;
    }
}

// client!vh.a (ILclient!qb;)V
void AudioChannel::setStream(jvm::Ref<PcmStream> stream) {
    JSYNCHRONIZED(monitor);
    this->stream = stream;
}

// client!vh.a (Lclient!qb;IB)V
void AudioChannel::insertStreamByPriority(jvm::Ref<PcmStream> stream, jint priority) {
    jint bucket = priority >> 5;
    jvm::Ref<PcmStream> tail = this->priorityBucketTails[bucket];
    if (tail == nullptr) {
        this->priorityBucketHeads[bucket] = stream;
    } else {
        tail->nextPriorityStream = stream;
    }
    this->priorityBucketTails[bucket] = stream;
    stream->effectivePriority = priority;
}

// client!vh.c ()I
jint AudioChannel::getBufferSize() {
    return this->bufferCapacity;
}

// client!vh.b (B)V
void AudioChannel::forceClose() {
    JSYNCHRONIZED(monitor);
    this->skipConsumptionCheck = true;
    try {
        this->close();
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        this->flush();
        this->closeUntil = MonotonicClock::currentTimeMillis() + INT64_C(2000);
    }
}

// client!vh.b (I)V
void AudioChannel::pauseConsumptionCheck() {
    this->skipConsumptionCheck = true;
}

// client!vh.d ()V
void AudioChannel::flush() {
}

// client!vh.a (II)V
void AudioChannel::skip() {
    this->priorityUpdateCountdown -= 256;
    if (this->priorityUpdateCountdown < 0) {
        this->priorityUpdateCountdown = 0;
    }
    if (this->stream != nullptr) {
        this->stream->skip(256);
    }
}

// client!vh.a (Z)V
void AudioChannel::quit() {
    JSYNCHRONIZED(monitor);
    if (AudioChannel::thread != nullptr) {
        jboolean allClosed = true;
        for (jint i = 0; i < 2; i++) {
            if (static_cast<const jvm::JObject*>(AudioChannel::thread->channels[i].get()) == static_cast<const jvm::JObject*>(this)) {
                AudioChannel::thread->channels[i] = nullptr;
            }
            if (AudioChannel::thread->channels[i] != nullptr) {
                allClosed = false;
            }
        }
        if (allClosed) {
            AudioChannel::thread->stop = true;
            while (AudioChannel::thread->running) {
                ThreadUtils::sleep(INT64_C(50));
            }
            AudioChannel::thread = nullptr;
        }
    }
    this->flush();
    this->samples = nullptr;
}

// client!vh.a (Ljava/awt/Component;)V
void AudioChannel::init(jvm::Ref<jext::java_awt_Component> component) {
}


} // namespace rt4
