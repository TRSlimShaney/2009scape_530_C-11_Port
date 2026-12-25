#include "audio/MixerPcmStream.h"

#include "audio/MixerListener.h"
#include "audio/PcmStream.h"
#include "core/LinkedList.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

MixerPcmStream::MixerPcmStream() {
    subStreams = jnew<LinkedList>();
    listeners = jnew<LinkedList>();
}

MixerPcmStream::~MixerPcmStream() = default;

void MixerPcmStream::insertBefore(Ref<Node> node, Ref<Node> before) {
    if (node->previousNode != nullptr) {
        node->unlink();
    }
    node->nextNode = before;
    node->previousNode = jvm::rawPtr(before->previousNode);
    node->previousNode->nextNode = node;
    node->nextNode->previousNode = jvm::rawPtr(node);
}

void MixerPcmStream::removeListener(Ref<MixerListener> listener) {
    listener->unlink();
    listener->onRemoved();
    Ref<Node> first = listeners->sentinel->nextNode;
    if (first == listeners->sentinel) {
        nextListenerTime = -1;
    } else {
        nextListenerTime = (jcast<MixerListener>(first))->delay;
    }
}

void MixerPcmStream::addSubStream(Ref<PcmStream> stream) {
    JSYNCHRONIZED(monitor);
    subStreams->addHead(stream);
}

void MixerPcmStream::read(JArray<int> buf, int offset, int len) {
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
        Ref<MixerListener> listener = jcast<MixerListener>(listeners->head());
        {
            JSYNCHRONIZED(jvm::monitorOf(listener));
            int result = listener->process(Ref<MixerPcmStream>(this));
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
    for (Ref<MixerListener> listener = jcast<MixerListener>(listeners->head()); listener != nullptr; listener = jcast<MixerListener>(listeners->next())) {
        listener->delay -= samplePosition;
    }
    nextListenerTime -= samplePosition;
    samplePosition = 0;
}

Ref<PcmStream> MixerPcmStream::firstSubStream() {
    return jcast<PcmStream>(subStreams->head());
}

void MixerPcmStream::skipSubStreams(int len) {
    for (Ref<PcmStream> stream = jcast<PcmStream>(subStreams->head()); stream != nullptr; stream = jcast<PcmStream>(subStreams->next())) {
        stream->skip(len);
    }
}

void MixerPcmStream::readSubStreams(JArray<int> buf, int offset, int len) {
    for (Ref<PcmStream> stream = jcast<PcmStream>(subStreams->head()); stream != nullptr; stream = jcast<PcmStream>(subStreams->next())) {
        stream->readIfActive(buf, offset, len);
    }
}

void MixerPcmStream::removeSubStream(Ref<PcmStream> stream) {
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
        Ref<MixerListener> listener = jcast<MixerListener>(listeners->head());
        {
            JSYNCHRONIZED(jvm::monitorOf(listener));
            int result = listener->process(Ref<MixerPcmStream>(this));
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

Ref<PcmStream> MixerPcmStream::nextSubStream() {
    return jcast<PcmStream>(subStreams->next());
}

void MixerPcmStream::insertListenerSorted(Ref<Node> cursor, Ref<MixerListener> listener) {
    while (cursor != listeners->sentinel && (jcast<MixerListener>(cursor))->delay <= listener->delay) {
        cursor = cursor->nextNode;
    }
    insertBefore(listener, cursor);
    nextListenerTime = (jcast<MixerListener>(listeners->sentinel->nextNode))->delay;
}

} // namespace rt4
