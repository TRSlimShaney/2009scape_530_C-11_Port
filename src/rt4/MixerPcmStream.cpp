// rt4/MixerPcmStream.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- MixerPcmStream --------------------------------------------------------

MixerPcmStream::MixerPcmStream() {
    this->subStreams = jvm::jnew<LinkedList>();  // field initializer
    this->listeners = jvm::jnew<LinkedList>();  // field initializer
}

MixerPcmStream::~MixerPcmStream() {
}

// client!ok.a (Lclient!ab;Lclient!ab;I)V
void MixerPcmStream::insertBefore(jvm::Ref<Node> node, jvm::Ref<Node> before) {
    if (node->previousNode != nullptr) {
        node->unlink();
    }
    node->nextNode = before;
    node->previousNode = jvm::rawPtr(before->previousNode);
    node->previousNode->nextNode = node;
    node->nextNode->previousNode = jvm::rawPtr(node);
}

// client!ei.a (Lclient!cc;)V
void MixerPcmStream::removeListener(jvm::Ref<MixerListener> listener) {
    listener->unlink();
    listener->onRemoved();
    jvm::Ref<Node> first = this->listeners->sentinel->nextNode;
    if (first == this->listeners->sentinel) {
        this->nextListenerTime = -1;
    } else {
        this->nextListenerTime = (jvm::jcast<MixerListener>(first))->delay;
    }
}

// client!ei.a (Lclient!qb;)V
void MixerPcmStream::addSubStream(jvm::Ref<PcmStream> stream) {
    JSYNCHRONIZED(monitor);
    this->subStreams->addHead(stream);
}

// client!ei.b ([III)V
void MixerPcmStream::read(jvm::JArray<jint> buf, jint offset, jint len) {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("MixerPcmStream.read(int[], int, int)");
    /* Java:
    {
        do {
            if (this.nextListenerTime < 0) {
                this.readSubStreams(buf, offset, len);
                return;
            }
            if (this.samplePosition + len < this.nextListenerTime) {
                this.samplePosition += len;
                this.readSubStreams(buf, offset, len);
                return;
            }
            int samplesUntilListener = this.nextListenerTime - this.samplePosition;
            this.readSubStreams(buf, offset, samplesUntilListener);
            offset += samplesUntilListener;
            len -= samplesUntilListener;
            this.samplePosition += samplesUntilListener;
            this.advanceListeners();
            MixerListener listener = (MixerListener) this.listeners.head();
            synchronized (listener) {
                int result = listener.process(this);
                if (result < 0) {
                    listener.delay = 0;
                    this.removeListener(listener);
                } else {
                    listener.delay = result;
                    this.insertListenerSorted(listener.nextNode, listener);
                }
            }
        } while (len != 0);
    }
    */
}

// client!ei.e ()V
void MixerPcmStream::advanceListeners() {
    if (this->samplePosition <= 0) {
        return;
    }
    for (jvm::Ref<MixerListener> listener = jvm::jcast<MixerListener>(this->listeners->head()); listener != nullptr; listener = jvm::jcast<MixerListener>(this->listeners->next())) {
        listener->delay -= this->samplePosition;
    }
    this->nextListenerTime -= this->samplePosition;
    this->samplePosition = 0;
}

// client!ei.b ()Lclient!qb;
jvm::Ref<PcmStream> MixerPcmStream::firstSubStream() {
    return jvm::jcast<PcmStream>(this->subStreams->head());
}

// client!ei.d (I)V
void MixerPcmStream::skipSubStreams(jint len) {
    for (jvm::Ref<PcmStream> stream = jvm::jcast<PcmStream>(this->subStreams->head()); stream != nullptr; stream = jvm::jcast<PcmStream>(this->subStreams->next())) {
        stream->skip(len);
    }
}

// client!ei.c ([III)V
void MixerPcmStream::readSubStreams(jvm::JArray<jint> buf, jint offset, jint len) {
    for (jvm::Ref<PcmStream> stream = jvm::jcast<PcmStream>(this->subStreams->head()); stream != nullptr; stream = jvm::jcast<PcmStream>(this->subStreams->next())) {
        stream->readIfActive(buf, offset, len);
    }
}

// client!ei.b (Lclient!qb;)V
void MixerPcmStream::removeSubStream(jvm::Ref<PcmStream> stream) {
    JSYNCHRONIZED(monitor);
    stream->unlink();
}

// client!ei.a ()I
jint MixerPcmStream::getActiveChannelCount() {
    return 0;
}

// client!ei.c (I)V
void MixerPcmStream::skip(jint len) {
    // synchronized: JSYNCHRONIZED(monitor);
    RT4_NOT_PORTED("MixerPcmStream.skip(int)");
    /* Java:
    {
        do {
            if (this.nextListenerTime < 0) {
                this.skipSubStreams(len);
                return;
            }
            if (this.samplePosition + len < this.nextListenerTime) {
                this.samplePosition += len;
                this.skipSubStreams(len);
                return;
            }
            int samplesUntilListener = this.nextListenerTime - this.samplePosition;
            this.skipSubStreams(samplesUntilListener);
            len -= samplesUntilListener;
            this.samplePosition += samplesUntilListener;
            this.advanceListeners();
            MixerListener listener = (MixerListener) this.listeners.head();
            synchronized (listener) {
                int result = listener.process(this);
                if (result < 0) {
                    listener.delay = 0;
                    this.removeListener(listener);
                } else {
                    listener.delay = result;
                    this.insertListenerSorted(listener.nextNode, listener);
                }
            }
        } while (len != 0);
    }
    */
}

// client!ei.d ()Lclient!qb;
jvm::Ref<PcmStream> MixerPcmStream::nextSubStream() {
    return jvm::jcast<PcmStream>(this->subStreams->next());
}

// client!ei.a (Lclient!ab;Lclient!cc;)V
void MixerPcmStream::insertListenerSorted(jvm::Ref<Node> cursor, jvm::Ref<MixerListener> listener) {
    while (cursor != this->listeners->sentinel && (jvm::jcast<MixerListener>(cursor))->delay <= listener->delay) {
        cursor = cursor->nextNode;
    }
    MixerPcmStream::insertBefore(listener, cursor);
    this->nextListenerTime = (jvm::jcast<MixerListener>(this->listeners->sentinel->nextNode))->delay;
}


} // namespace rt4
