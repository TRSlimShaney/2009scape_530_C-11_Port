#include "audio/AudioChannel.h"

#include <algorithm>

#include "audio/AudioThread.h"
#include "audio/JavaAudioChannel.h"
#include "audio/PcmStream.h"
#include "audio/SignLinkAudioChannel.h"
#include "audio/Sound.h"
#include "config/GlobalConfig.h"
#include "core/ArrayUtils.h"
#include "core/MonotonicClock.h"
#include "core/ThreadUtils.h"
#include "net/PrivilegedRequest.h"
#include "net/SignLink.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

bool AudioChannel::stereo;
int AudioChannel::threadPriority;
Ref<AudioThread> AudioChannel::thread;
int AudioChannel::sampleRate;

AudioChannel::AudioChannel() {
    time_ = MonotonicClock::currentTimeMillis();
    priorityBucketHeads = JArray<Ref<PcmStream>>(8);
    priorityBucketTails = JArray<Ref<PcmStream>>(8);
}

AudioChannel::~AudioChannel() = default;

void AudioChannel::init(bool stereo) {
    threadPriority = 2;
    AudioChannel::stereo = stereo;
    sampleRate = GlobalConfig::AUDIO_SAMPLE_RATE;
}

Ref<AudioChannel> AudioChannel::create(int bufferSize, Ref<SignLink> signLink, Ref<jext::java_awt_Component> component, int channelId) {
    if (sampleRate == 0) {
        throw jvm::IllegalStateException();
    }
    try {
        Ref<AudioChannel> audioChannel = jnew<JavaAudioChannel>();
        audioChannel->sampleRate2 = bufferSize;
        audioChannel->samples = JArray<int>((stereo ? 2 : 1) * 256);
        audioChannel->init(component);
        audioChannel->bufferCapacity = (bufferSize & -1024) + 1024;
        if (audioChannel->bufferCapacity > 16384) {
            audioChannel->bufferCapacity = 16384;
        }
        audioChannel->open(audioChannel->bufferCapacity);
        if (threadPriority > 0 && AudioChannel::thread == nullptr) {
            thread = jnew<AudioThread>();
            thread->signLink = signLink;
            signLink->startThread(threadPriority, thread);
        }
        if (thread != nullptr) {
            if (thread->channels[channelId] != nullptr) {
                throw jvm::IllegalArgumentException();
            }
            thread->channels[channelId] = audioChannel;
        }
        return audioChannel;
    } catch (const jvm::Throwable& ex1) {
        jvm::printStackTrace(ex1);
        try {
            Ref<SignLinkAudioChannel> fallbackChannel = jnew<SignLinkAudioChannel>(signLink, channelId);
            fallbackChannel->samples = JArray<int>((stereo ? 2 : 1) * 256);
            fallbackChannel->sampleRate2 = bufferSize;
            fallbackChannel->init(component);
            fallbackChannel->bufferCapacity = 16384;
            fallbackChannel->open(fallbackChannel->bufferCapacity);
            if (threadPriority > 0 && AudioChannel::thread == nullptr) {
                thread = jnew<AudioThread>();
                thread->signLink = signLink;
                signLink->startThread(threadPriority, thread);
            }
            if (thread != nullptr) {
                if (thread->channels[channelId] != nullptr) {
                    throw jvm::IllegalArgumentException();
                }
                thread->channels[channelId] = fallbackChannel;
            }
            return fallbackChannel;
        } catch (const jvm::Throwable& ex2) {
            jvm::printStackTrace(ex2);
            return jnew<AudioChannel>();
        }
    }
}

void AudioChannel::setInactive(Ref<PcmStream> stream) {
    if (stream->sound != nullptr) {
        stream->sound->position = 0;
    }
    stream->active = false;
    for (Ref<PcmStream> subStream = stream->firstSubStream(); subStream != nullptr; subStream = stream->nextSubStream()) {
        setInactive(subStream);
    }
}

void AudioChannel::write() {
}

void AudioChannel::open(int capacity) {
}

void AudioChannel::close() {
}

void AudioChannel::read(JArray<int> buf) {
    int16_t bufSize = (int16_t)256;
    if (stereo) {
        bufSize = (int16_t)512;
    }
    ArrayUtils::clear(buf, 0, (int)bufSize);
    priorityUpdateCountdown -= 256;
    if (stream != nullptr && priorityUpdateCountdown <= 0) {
        priorityUpdateCountdown += sampleRate >> 4;
        setInactive(stream);
        insertStreamByPriority(stream, stream->getEffectiveVolume());
        int activeCount = 0;
        int bucketMask = 255;
        int priority = 7;
        while (bucketMask != 0) {
            int bucketIdx = 0;
            int positionThreshold = 0;
            if (priority < 0) {
                bucketIdx = priority & 0x3;
                positionThreshold = -(priority >> 2);
            } else {
                bucketIdx = priority;
                positionThreshold = 0;
            }
            for (int mask = (jvm::iushr(bucketMask, bucketIdx)) & 0x11111111; mask != 0; mask = jvm::iushr(mask, 0x4)) {
                if ((mask & 0x1) != 0) {
                    bucketMask &= ~(jvm::ishl(0x1, bucketIdx));
                    Ref<PcmStream> prev = nullptr;
                    Ref<PcmStream> current = priorityBucketHeads[bucketIdx];
                    while (true) {
                        while (true) {
                            if (current == nullptr) {
                                goto processStream_break2;
                            }
                            Ref<Sound> sound = current->sound;
                            if ((sound == nullptr) || (sound->position <= positionThreshold)) {
                                current->active = true;
                                int channelCount = current->getActiveChannelCount();
                                activeCount += channelCount;
                                if (sound != nullptr) {
                                    sound->position += channelCount;
                                }
                                if (activeCount >= maxActiveChannels) {
                                    goto fillChannels_break1;
                                }
                                Ref<PcmStream> subStream = current->firstSubStream();
                                if (subStream != nullptr) {
                                    int parentPriority = current->effectivePriority;
                                    while (subStream != nullptr) {
                                        insertStreamByPriority(subStream, (parentPriority * subStream->getEffectiveVolume()) >> 8);
                                        subStream = current->nextSubStream();
                                    }
                                }
                                Ref<PcmStream> next = current->nextPriorityStream;
                                current->nextPriorityStream = nullptr;
                                if (prev == nullptr) {
                                    priorityBucketHeads[bucketIdx] = next;
                                } else {
                                    prev->nextPriorityStream = next;
                                }
                                if (next == nullptr) {
                                    priorityBucketTails[bucketIdx] = prev;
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
            Ref<PcmStream> head = priorityBucketHeads[priority];
            priorityBucketHeads[priority] = priorityBucketTails[priority] = nullptr;
            while (head != nullptr) {
                Ref<PcmStream> next = head->nextPriorityStream;
                head->nextPriorityStream = nullptr;
                head = next;
            }
        }
    }
    if (priorityUpdateCountdown < 0) {
        priorityUpdateCountdown = 0;
    }
    if (stream != nullptr) {
        stream->read(buf, 0, 256);
    }
    time_ = MonotonicClock::currentTimeMillis();
}

void AudioChannel::loop() {
    JSYNCHRONIZED(monitor);
    if (samples == nullptr) {
        return;
    }
    int64_t now = MonotonicClock::currentTimeMillis();
    try {
        if (closeUntil != INT64_C(0)) {
            if (now < closeUntil) {
                return;
            }
            open(bufferCapacity);
            skipConsumptionCheck = true;
            closeUntil = INT64_C(0);
        }
        int bufferSize = getBufferSize();
        if (consumedSamples < prevBufferSize - bufferSize) {
            consumedSamples = prevBufferSize - bufferSize;
        }
        int targetBufferSize = sampleRate2 + bufferAdjustment;
        if (targetBufferSize + 256 > 16384) {
            targetBufferSize = 16128;
        }
        if (bufferCapacity < targetBufferSize + 256) {
            bufferCapacity += 1024;
            if (bufferCapacity > 16384) {
                bufferCapacity = 16384;
            }
            flush();
            bufferSize = 0;
            open(bufferCapacity);
            if (bufferCapacity < targetBufferSize + 256) {
                targetBufferSize = bufferCapacity - 256;
                bufferAdjustment = targetBufferSize - sampleRate2;
            }
            skipConsumptionCheck = true;
        }
        while (targetBufferSize > bufferSize) {
            bufferSize += 256;
            read(samples);
            write();
        }
        if (now > calculateConsumptionAt) {
            if (skipConsumptionCheck) {
                skipConsumptionCheck = false;
            } else if (consumedSamples == 0 && prevConsumedSamples == 0) {
                flush();
                closeUntil = now + INT64_C(2000);
                return;
            } else {
                bufferAdjustment = std::min<int>(prevConsumedSamples, consumedSamples);
                prevConsumedSamples = consumedSamples;
            }
            calculateConsumptionAt = now + INT64_C(2000);
            consumedSamples = 0;
        }
        prevBufferSize = bufferSize;
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        flush();
        closeUntil = now + INT64_C(2000);
    }
    try {
        if (now > time_ + INT64_C(500000)) {
            now = time_;
        }
        while (now > time_ + INT64_C(5000)) {
            skip();
            time_ += jvm::idiv(256000, sampleRate);
        }
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        time_ = now;
    }
}

void AudioChannel::setStream(Ref<PcmStream> stream) {
    JSYNCHRONIZED(monitor);
    this->stream = stream;
}

void AudioChannel::insertStreamByPriority(Ref<PcmStream> stream, int priority) {
    int bucket = priority >> 5;
    Ref<PcmStream> tail = priorityBucketTails[bucket];
    if (tail == nullptr) {
        priorityBucketHeads[bucket] = stream;
    } else {
        tail->nextPriorityStream = stream;
    }
    priorityBucketTails[bucket] = stream;
    stream->effectivePriority = priority;
}

int AudioChannel::getBufferSize() {
    return bufferCapacity;
}

void AudioChannel::forceClose() {
    JSYNCHRONIZED(monitor);
    skipConsumptionCheck = true;
    try {
        close();
    } catch (const jvm::Exception& ex) {
        jvm::printStackTrace(ex);
        flush();
        closeUntil = MonotonicClock::currentTimeMillis() + INT64_C(2000);
    }
}

void AudioChannel::pauseConsumptionCheck() {
    skipConsumptionCheck = true;
}

void AudioChannel::flush() {
}

void AudioChannel::skip() {
    priorityUpdateCountdown -= 256;
    if (priorityUpdateCountdown < 0) {
        priorityUpdateCountdown = 0;
    }
    if (stream != nullptr) {
        stream->skip(256);
    }
}

void AudioChannel::quit() {
    JSYNCHRONIZED(monitor);
    if (thread != nullptr) {
        bool allClosed = true;
        for (int i = 0; i < 2; i++) {
            if (static_cast<const jvm::JObject*>(thread->channels[i].get()) == static_cast<const jvm::JObject*>(this)) {
                thread->channels[i] = nullptr;
            }
            if (thread->channels[i] != nullptr) {
                allClosed = false;
            }
        }
        if (allClosed) {
            thread->stop = true;
            while (thread->running) {
                ThreadUtils::sleep(INT64_C(50));
            }
            thread = nullptr;
        }
    }
    flush();
    samples = nullptr;
}

void AudioChannel::init(Ref<jext::java_awt_Component> component) {
}

} // namespace rt4
