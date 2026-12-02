// rt4/MidiDecoder.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MidiDecoder.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MidiDecoder -----------------------------------------------------------

jvm::JArray<jbyte> MidiDecoder::STATUS_LENGTHS;

// client!ki.<init> ()V
MidiDecoder::MidiDecoder() {
    this->buffer = jvm::jnew<Buffer>(jvm::JArray<jbyte>());  // field initializer
}

// client!ki.<init> ([B)V
MidiDecoder::MidiDecoder(jvm::JArray<jbyte> bytes) {
    this->buffer = jvm::jnew<Buffer>(jvm::JArray<jbyte>());  // field initializer
    this->init(bytes);
}

MidiDecoder::~MidiDecoder() {
}

// client!ki.a (I)J
jlong MidiDecoder::getTimeMillis(jint time_) {
    return this->startMillis + (jlong)time_ * (jlong)this->tempo;
}

// client!ki.b ()Z
jboolean MidiDecoder::hasNextTrack() {
    jint tracks = this->positions.length();
    for (jint i = 0; i < tracks; i++) {
        if (this->positions[i] >= 0) {
            return false;
        }
    }
    return true;
}

// client!ki.a (J)V
void MidiDecoder::setStartMillis(jlong millis) {
    this->startMillis = millis;
    jint tracks = this->positions.length();
    for (jint i = 0; i < tracks; i++) {
        this->times[i] = 0;
        this->statuses[i] = 0;
        this->buffer->offset = this->startPositions[i];
        this->addDeltaTime(i);
        this->positions[i] = this->buffer->offset;
    }
}

// client!ki.c ()Z
jboolean MidiDecoder::isValid() {
    return this->buffer->data != nullptr;
}

// client!ki.d ()I
jint MidiDecoder::getTrackCount() {
    return this->positions.length();
}

// client!ki.b (I)I
jint MidiDecoder::getNextEvent(jint track) {
    return this->getNextEventInternal(track);
}

// client!ki.c (I)V
void MidiDecoder::loadTrackPosition(jint track) {
    this->buffer->offset = this->positions[track];
}

// client!ki.d (I)V
void MidiDecoder::addDeltaTime(jint track) {
    jint deltaTime = this->buffer->gVarInt();
    this->times[track] += deltaTime;
}

// client!ki.a (II)I
jint MidiDecoder::getNextEvent(jint track, jint status) {
    if (status != 255) {
        jbyte len = MidiDecoder::STATUS_LENGTHS[status - 128];
        jint event = status;
        if (len >= 1) {
            event = status | (this->buffer->g1() << 8);
        }
        if (len >= 2) {
            event |= this->buffer->g1() << 16;
        }
        return event;
    }
    jint type = this->buffer->g1();
    jint skipBytes = this->buffer->gVarInt();
    if (type == 47) {
        this->buffer->offset += skipBytes;
        return 1;
    } else if (type == 81) {
        jint tempo = this->buffer->g3();
        skipBytes -= 3;
        jint time_ = this->times[track];
        this->startMillis += (jlong)time_ * (jlong)(this->tempo - tempo);
        this->tempo = tempo;
        this->buffer->offset += skipBytes;
        return 2;
    } else {
        this->buffer->offset += skipBytes;
        return 3;
    }
}

// client!ki.e (I)I
jint MidiDecoder::getNextEventInternal(jint track) {
    jbyte statusByte = this->buffer->data[this->buffer->offset];
    jint status = 0;
    if (statusByte < 0) {
        status = statusByte & 0xFF;
        this->statuses[track] = status;
        this->buffer->offset++;
    } else {
        status = this->statuses[track];
    }
    if (status != 240 && status != 247) {
        return this->getNextEvent(track, status);
    }
    jint len = this->buffer->gVarInt();
    if (status == 247 && len > 0) {
        jint status2 = this->buffer->data[this->buffer->offset] & 0xFF;
        if ((status2 >= 241 && status2 <= 243) || (status2 == 246) || (status2 == 248) || (status2 >= 250 && status2 <= 252) || (status2 == 254)) {
            this->buffer->offset++;
            this->statuses[track] = status2;
            return this->getNextEvent(track, status2);
        }
    }
    this->buffer->offset += len;
    return 0;
}

// client!ki.a ([B)V
void MidiDecoder::init(jvm::JArray<jbyte> bytes) {
    this->buffer->data = bytes;
    this->buffer->offset = 10;
    jint tracks = this->buffer->g2();
    this->division = this->buffer->g2();
    this->tempo = 500000;
    this->startPositions = jvm::JArray<jint>(tracks);
    jint i = 0;
    while (i < tracks) {
        jint id = this->buffer->g4();
        jint len = this->buffer->g4();
        if (id == 1297379947) {
            this->startPositions[i] = this->buffer->offset;
            i++;
        }
        this->buffer->offset += len;
    }
    this->startMillis = INT64_C(0);
    this->positions = jvm::JArray<jint>(tracks);
    for (i = 0; i < tracks; i++) {
        this->positions[i] = this->startPositions[i];
    }
    this->times = jvm::JArray<jint>(tracks);
    this->statuses = jvm::JArray<jint>(tracks);
}

// client!ki.f (I)V
void MidiDecoder::saveTrackPosition(jint track) {
    this->positions[track] = this->buffer->offset;
}

// client!ki.e ()I
jint MidiDecoder::getNextTrack() {
    jint tracks = this->positions.length();
    jint track = -1;
    jint minTime = 2147483647;
    for (jint i = 0; i < tracks; i++) {
        if (this->positions[i] >= 0 && this->times[i] < minTime) {
            track = i;
            minTime = this->times[i];
        }
    }
    return track;
}

// client!ki.f ()V
void MidiDecoder::release() {
    this->buffer->data = nullptr;
    this->startPositions = nullptr;
    this->positions = nullptr;
    this->times = nullptr;
    this->statuses = nullptr;
}

// client!ki.g ()V
void MidiDecoder::loadEndOfTrackPosition() {
    this->buffer->offset = -1;
}

// static initializers, in Java's textual order
void MidiDecoder::clinit() {
    STATUS_LENGTHS = jvm::JArray<jbyte>{(jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2,
        (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2,
        (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2,
        (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2,
        (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2,
        (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)1, (jbyte)1,
        (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1,
        (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1,
        (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)1, (jbyte)2, (jbyte)2, (jbyte)2,
        (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2, (jbyte)2,
        (jbyte)2, (jbyte)2, (jbyte)0, (jbyte)1, (jbyte)2, (jbyte)1, (jbyte)0, (jbyte)0, (jbyte)0, (jbyte)0, (jbyte)0,
        (jbyte)0, (jbyte)0, (jbyte)0, (jbyte)0, (jbyte)0, (jbyte)0, (jbyte)0};
}


} // namespace rt4
