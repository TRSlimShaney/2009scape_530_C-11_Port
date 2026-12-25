#include "rt4/MidiDecoder.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int8_t> MidiDecoder::STATUS_LENGTHS;

MidiDecoder::MidiDecoder() {
    buffer = jvm::jnew<Buffer>(jvm::JArray<int8_t>());
}

MidiDecoder::MidiDecoder(jvm::JArray<int8_t> bytes) {
    buffer = jvm::jnew<Buffer>(jvm::JArray<int8_t>());
    init(bytes);
}

MidiDecoder::~MidiDecoder() {
}

int64_t MidiDecoder::getTimeMillis(int time_) {
    return startMillis + (int64_t)time_ * (int64_t)tempo;
}

bool MidiDecoder::hasNextTrack() {
    int tracks = positions.length();
    for (int i = 0; i < tracks; i++) {
        if (positions[i] >= 0) {
            return false;
        }
    }
    return true;
}

void MidiDecoder::setStartMillis(int64_t millis) {
    startMillis = millis;
    int tracks = positions.length();
    for (int i = 0; i < tracks; i++) {
        times[i] = 0;
        statuses[i] = 0;
        buffer->offset = startPositions[i];
        addDeltaTime(i);
        positions[i] = buffer->offset;
    }
}

bool MidiDecoder::isValid() {
    return buffer->data != nullptr;
}

int MidiDecoder::getTrackCount() {
    return positions.length();
}

int MidiDecoder::getNextEvent(int track) {
    return getNextEventInternal(track);
}

void MidiDecoder::loadTrackPosition(int track) {
    buffer->offset = positions[track];
}

void MidiDecoder::addDeltaTime(int track) {
    int deltaTime = buffer->gVarInt();
    times[track] += deltaTime;
}

int MidiDecoder::getNextEvent(int track, int status) {
    if (status != 255) {
        int8_t len = STATUS_LENGTHS[status - 128];
        int event = status;
        if (len >= 1) {
            event = status | (buffer->g1() << 8);
        }
        if (len >= 2) {
            event |= buffer->g1() << 16;
        }
        return event;
    }
    int type = buffer->g1();
    int skipBytes = buffer->gVarInt();
    if (type == 47) {
        buffer->offset += skipBytes;
        return 1;
    } else if (type == 81) {
        int tempo = buffer->g3();
        skipBytes -= 3;
        int time_ = times[track];
        startMillis += (int64_t)time_ * (int64_t)(this->tempo - tempo);
        this->tempo = tempo;
        buffer->offset += skipBytes;
        return 2;
    } else {
        buffer->offset += skipBytes;
        return 3;
    }
}

int MidiDecoder::getNextEventInternal(int track) {
    int8_t statusByte = buffer->data[buffer->offset];
    int status = 0;
    if (statusByte < 0) {
        status = statusByte & 0xFF;
        statuses[track] = status;
        buffer->offset++;
    } else {
        status = statuses[track];
    }
    if (status != 240 && status != 247) {
        return getNextEvent(track, status);
    }
    int len = buffer->gVarInt();
    if (status == 247 && len > 0) {
        int status2 = buffer->data[buffer->offset] & 0xFF;
        if ((status2 >= 241 && status2 <= 243) || (status2 == 246) || (status2 == 248) || (status2 >= 250 && status2 <= 252) || (status2 == 254)) {
            buffer->offset++;
            statuses[track] = status2;
            return getNextEvent(track, status2);
        }
    }
    buffer->offset += len;
    return 0;
}

void MidiDecoder::init(jvm::JArray<int8_t> bytes) {
    buffer->data = bytes;
    buffer->offset = 10;
    int tracks = buffer->g2();
    division = buffer->g2();
    tempo = 500000;
    startPositions = jvm::JArray<int>(tracks);
    int i = 0;
    while (i < tracks) {
        int id = buffer->g4();
        int len = buffer->g4();
        if (id == 1297379947) {
            startPositions[i] = buffer->offset;
            i++;
        }
        buffer->offset += len;
    }
    startMillis = INT64_C(0);
    positions = jvm::JArray<int>(tracks);
    for (i = 0; i < tracks; i++) {
        positions[i] = startPositions[i];
    }
    times = jvm::JArray<int>(tracks);
    statuses = jvm::JArray<int>(tracks);
}

void MidiDecoder::saveTrackPosition(int track) {
    positions[track] = buffer->offset;
}

int MidiDecoder::getNextTrack() {
    int tracks = positions.length();
    int track = -1;
    int minTime = 2147483647;
    for (int i = 0; i < tracks; i++) {
        if (positions[i] >= 0 && times[i] < minTime) {
            track = i;
            minTime = times[i];
        }
    }
    return track;
}

void MidiDecoder::release() {
    buffer->data = nullptr;
    startPositions = nullptr;
    positions = nullptr;
    times = nullptr;
    statuses = nullptr;
}

void MidiDecoder::loadEndOfTrackPosition() {
    buffer->offset = -1;
}

// static initializers, in Java's textual order
void MidiDecoder::clinit() {
    STATUS_LENGTHS = jvm::JArray<int8_t>{(int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2,
        (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2,
        (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2,
        (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2,
        (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2,
        (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)1, (int8_t)1,
        (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1,
        (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1,
        (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)1, (int8_t)2, (int8_t)2, (int8_t)2,
        (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2, (int8_t)2,
        (int8_t)2, (int8_t)2, (int8_t)0, (int8_t)1, (int8_t)2, (int8_t)1, (int8_t)0, (int8_t)0, (int8_t)0, (int8_t)0, (int8_t)0,
        (int8_t)0, (int8_t)0, (int8_t)0, (int8_t)0, (int8_t)0, (int8_t)0, (int8_t)0};
}

} // namespace rt4
