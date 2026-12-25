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

bool AudioChannel::stereo;
int AudioChannel::threadPriority;
jvm::Ref<AudioThread> AudioChannel::thread;
int AudioChannel::sampleRate;

AudioChannel::AudioChannel() {
    time_ = MonotonicClock::currentTimeMillis();
    priorityBucketHeads = jvm::JArray<jvm::Ref<PcmStream> >(8);
    priorityBucketTails = jvm::JArray<jvm::Ref<PcmStream> >(8);
}

AudioChannel::~AudioChannel() {
}

void AudioChannel::init(bool stereo) {
    threadPriority = 2;
    AudioChannel::stereo = stereo;
    sampleRate = GlobalConfig::AUDIO_SAMPLE_RATE;
}

jvm::Ref<AudioChannel> AudioChannel::create(int bufferSize, jvm::Ref<SignLink> signLink, jvm::Ref<jext::java_awt_Component> component, int channelId) {
    if (sampleRate == 0) {
        throw jvm::IllegalStateException();
    }
    try {
        jvm::Ref<AudioChannel> audioChannel = jvm::jnew<JavaAudioChannel>();
        audioChannel->sampleRate2 = bufferSize;
        audioChannel->samples = jvm::JArray<int>((stereo ? 2 : 1) * 256);
        audioChannel->init(component);
        audioChannel->bufferCapacity = (bufferSize & -1024) + 1024;
        if (audioChannel->bufferCapacity > 16384) {
            audioChannel->bufferCapacity = 16384;
        }
        audioChannel->open(audioChannel->bufferCapacity);
        if (threadPriority > 0 && AudioChannel::thread == nullptr) {
            thread = jvm::jnew<AudioThread>();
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
            jvm::Ref<SignLinkAudioChannel> fallbackChannel = jvm::jnew<SignLinkAudioChannel>(signLink, channelId);
            fallbackChannel->samples = jvm::JArray<int>((stereo ? 2 : 1) * 256);
            fallbackChannel->sampleRate2 = bufferSize;
            fallbackChannel->init(component);
            fallbackChannel->bufferCapacity = 16384;
            fallbackChannel->open(fallbackChannel->bufferCapacity);
            if (threadPriority > 0 && AudioChannel::thread == nullptr) {
                thread = jvm::jnew<AudioThread>();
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
            return jvm::jnew<AudioChannel>();
        }
    }
}

void AudioChannel::setInactive(jvm::Ref<PcmStream> stream) {
    if (stream->sound != nullptr) {
        stream->sound->position = 0;
    }
    stream->active = false;
    for (jvm::Ref<PcmStream> subStream = stream->firstSubStream(); subStream != nullptr; subStream = stream->nextSubStream()) {
        setInactive(subStream);
    }
}

void AudioChannel::write() {
}

void AudioChannel::open(int capacity) {
}

void AudioChannel::close() {
}

void AudioChannel::read(jvm::JArray<int> buf) {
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
                    jvm::Ref<PcmStream> prev = nullptr;
                    jvm::Ref<PcmStream> current = priorityBucketHeads[bucketIdx];
                    while (true) {
                        while (true) {
                            if (current == nullptr) {
                                goto processStream_break2;
                            }
                            jvm::Ref<Sound> sound = current->sound;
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
                                jvm::Ref<PcmStream> subStream = current->firstSubStream();
                                if (subStream != nullptr) {
                                    int parentPriority = current->effectivePriority;
                                    while (subStream != nullptr) {
                                        insertStreamByPriority(subStream, (parentPriority * subStream->getEffectiveVolume()) >> 8);
                                        subStream = current->nextSubStream();
                                    }
                                }
                                jvm::Ref<PcmStream> next = current->nextPriorityStream;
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
            jvm::Ref<PcmStream> head = priorityBucketHeads[priority];
            priorityBucketHeads[priority] = priorityBucketTails[priority] = nullptr;
            while (head != nullptr) {
                jvm::Ref<PcmStream> next = head->nextPriorityStream;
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

void AudioChannel::setStream(jvm::Ref<PcmStream> stream) {
    JSYNCHRONIZED(monitor);
    this->stream = stream;
}

void AudioChannel::insertStreamByPriority(jvm::Ref<PcmStream> stream, int priority) {
    int bucket = priority >> 5;
    jvm::Ref<PcmStream> tail = priorityBucketTails[bucket];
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

void AudioChannel::init(jvm::Ref<jext::java_awt_Component> component) {
}

} // namespace rt4
