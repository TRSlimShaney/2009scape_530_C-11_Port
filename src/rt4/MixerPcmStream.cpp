#include "rt4/MixerPcmStream.h"

#include "rt4/LinkedList.h"
#include "rt4/MixerListener.h"
#include "rt4/Node.h"
#include "rt4/PcmStream.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

MixerPcmStream::MixerPcmStream() {
    subStreams = jvm::jnew<LinkedList>();
    listeners = jvm::jnew<LinkedList>();
}

MixerPcmStream::~MixerPcmStream() {
}

void MixerPcmStream::insertBefore(jvm::Ref<Node> node, jvm::Ref<Node> before) {
    if (node->previousNode != nullptr) {
        node->unlink();
    }
    node->nextNode = before;
    node->previousNode = jvm::rawPtr(before->previousNode);
    node->previousNode->nextNode = node;
    node->nextNode->previousNode = jvm::rawPtr(node);
}

void MixerPcmStream::removeListener(jvm::Ref<MixerListener> listener) {
    listener->unlink();
    listener->onRemoved();
    jvm::Ref<Node> first = listeners->sentinel->nextNode;
    if (first == listeners->sentinel) {
        nextListenerTime = -1;
    } else {
        nextListenerTime = (jvm::jcast<MixerListener>(first))->delay;
    }
}

void MixerPcmStream::addSubStream(jvm::Ref<PcmStream> stream) {
    JSYNCHRONIZED(monitor);
    subStreams->addHead(stream);
}

void MixerPcmStream::read(jvm::JArray<int> buf, int offset, int len) {
    JSYNCHRONIZED(monitor);
    do {
        if (nextListenerTime < 0) {
            readSubStreams(buf, offset, len);
            return;
        }
        if (samplePosition + len < nextListenerTime) {
            samplePosition += len;
            readSubStreams(buf, offset, len);
            return;
        }
        int samplesUntilListener = nextListenerTime - samplePosition;
        readSubStreams(buf, offset, samplesUntilListener);
        offset += samplesUntilListener;
        len -= samplesUntilListener;
        samplePosition += samplesUntilListener;
        advanceListeners();
        jvm::Ref<MixerListener> listener = jvm::jcast<MixerListener>(listeners->head());
        {
            JSYNCHRONIZED(jvm::monitorOf(listener));
            int result = listener->process(jvm::Ref<MixerPcmStream>(this));
            if (result < 0) {
                listener->delay = 0;
                removeListener(listener);
            } else {
                listener->delay = result;
                insertListenerSorted(listener->nextNode, listener);
            }
        }
    } while (len != 0);
}

void MixerPcmStream::advanceListeners() {
    if (samplePosition <= 0) {
        return;
    }
    for (jvm::Ref<MixerListener> listener = jvm::jcast<MixerListener>(listeners->head()); listener != nullptr; listener = jvm::jcast<MixerListener>(listeners->next())) {
        listener->delay -= samplePosition;
    }
    nextListenerTime -= samplePosition;
    samplePosition = 0;
}

jvm::Ref<PcmStream> MixerPcmStream::firstSubStream() {
    return jvm::jcast<PcmStream>(subStreams->head());
}

void MixerPcmStream::skipSubStreams(int len) {
    for (jvm::Ref<PcmStream> stream = jvm::jcast<PcmStream>(subStreams->head()); stream != nullptr; stream = jvm::jcast<PcmStream>(subStreams->next())) {
        stream->skip(len);
    }
}

void MixerPcmStream::readSubStreams(jvm::JArray<int> buf, int offset, int len) {
    for (jvm::Ref<PcmStream> stream = jvm::jcast<PcmStream>(subStreams->head()); stream != nullptr; stream = jvm::jcast<PcmStream>(subStreams->next())) {
        stream->readIfActive(buf, offset, len);
    }
}

void MixerPcmStream::removeSubStream(jvm::Ref<PcmStream> stream) {
    JSYNCHRONIZED(monitor);
    stream->unlink();
}

int MixerPcmStream::getActiveChannelCount() {
    return 0;
}

void MixerPcmStream::skip(int len) {
    JSYNCHRONIZED(monitor);
    do {
        if (nextListenerTime < 0) {
            skipSubStreams(len);
            return;
        }
        if (samplePosition + len < nextListenerTime) {
            samplePosition += len;
            skipSubStreams(len);
            return;
        }
        int samplesUntilListener = nextListenerTime - samplePosition;
        skipSubStreams(samplesUntilListener);
        len -= samplesUntilListener;
        samplePosition += samplesUntilListener;
        advanceListeners();
        jvm::Ref<MixerListener> listener = jvm::jcast<MixerListener>(listeners->head());
        {
            JSYNCHRONIZED(jvm::monitorOf(listener));
            int result = listener->process(jvm::Ref<MixerPcmStream>(this));
            if (result < 0) {
                listener->delay = 0;
                removeListener(listener);
            } else {
                listener->delay = result;
                insertListenerSorted(listener->nextNode, listener);
            }
        }
    } while (len != 0);
}

jvm::Ref<PcmStream> MixerPcmStream::nextSubStream() {
    return jvm::jcast<PcmStream>(subStreams->next());
}

void MixerPcmStream::insertListenerSorted(jvm::Ref<Node> cursor, jvm::Ref<MixerListener> listener) {
    while (cursor != listeners->sentinel && (jvm::jcast<MixerListener>(cursor))->delay <= listener->delay) {
        cursor = cursor->nextNode;
    }
    insertBefore(listener, cursor);
    nextListenerTime = (jvm::jcast<MixerListener>(listeners->sentinel->nextNode))->delay;
}

} // namespace rt4
